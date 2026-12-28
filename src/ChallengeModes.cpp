/*
 * Copyright (C) 2016+ AzerothCore <www.azerothcore.org>, released under GNU AGPL v3 license: https://github.com/azerothcore/azerothcore-wotlk/blob/master/LICENSE-AGPL3
 */

#include "ChallengeModes.h"
#include "ChallengeRunStorage.h"
#include "ChallengeRewardOperationPlan.h"
#include <bit>
#include <array>
#include "ChallengeTarnishedSoulInspection.h"
#include "ChallengeXPPolicy.h"
#include "ChallengeLevelLifecycleObservation.h"
#include "ChallengeMilestoneRewardPolicy.h"
#include "ChallengeCandidateAchievementCatalogue.h"
#include "ChallengeShrinePrivatePreview.h"
#include "CryptoHash.h"
#include "GossipDef.h"
#include "GameObject.h"
#include "ReputationMgr.h"
#include "ChallengeUnbrokenSoulPolicy.h" // Isolated calculations only; no native effect registration.
#include "Map.h"
#include "InstanceScript.h"
#if defined(NAXX_CHALLENGE_RECOVERY_PREVIEW) && NAXX_CHALLENGE_RECOVERY_PREVIEW == 1
#include "ChallengeHardcoreRecoveryDialog.h"
#include "Creature.h"
#include "ConditionMgr.h"
#include "GossipDef.h"
#include <chrono>
#endif
#include "AchievementMgr.h"
#include "Mail.h"
#include "ObjectMgr.h"
#include "GameTime.h"
#include "World.h"
#include "WorldSession.h"
#if defined(COSMIC_MANAGED_CHALLENGE_REWARD_BATCH_API_VERSION) && COSMIC_MANAGED_CHALLENGE_REWARD_BATCH_API_VERSION == 1
#include "ManagedChallengeRewardRequest.h"
#endif
#if defined(COSMIC_MANAGED_CHALLENGE_SEMI_INTENT_API_VERSION) && COSMIC_MANAGED_CHALLENGE_SEMI_INTENT_API_VERSION == 1 && defined(COSMIC_MANAGED_CHALLENGE_SEMI_EFFECT_API_VERSION) && COSMIC_MANAGED_CHALLENGE_SEMI_EFFECT_API_VERSION == 1
#include "ManagedChallengeSemiPenaltyRequest.h"
#endif
#include "Trainer.h"
#include "ItemTemplate.h"
#include <limits>
#include <algorithm>
#include <atomic>
#include <mutex>
#include <chrono>
#include "DBCStructure.h"

// Playerbots is optional for the module, but the Naxxramas integration
// must reject random-account enrollment even with a real client socket.
#if __has_include("../../mod-playerbots/src/PlayerbotAIConfig.h")
#include "../../mod-playerbots/src/PlayerbotAIConfig.h"
#define NAXX_CHALLENGE_PLAYERBOTS_AVAILABLE 1
#else
#define NAXX_CHALLENGE_PLAYERBOTS_AVAILABLE 0
#endif
#if defined(NAXX_CHALLENGE_REQUIRE_PLAYERBOTS) && !NAXX_CHALLENGE_PLAYERBOTS_AVAILABLE
#error "Required Playerbots enrollment integration is unavailable"
#endif
#include <sstream>

namespace
{

// Dormant adapter for the existing GlobalScript::OnAfterUpdateEncounterState
// callback. No registration, logging, persistence, or player rewards.
// Native update=true is not proof of participation or durable completion.
[[maybe_unused]] std::optional<NaxxChallenge::MilestoneRewards::EncounterCreditObservation>
InspectNativeEncounterCredit(Map* map, EncounterCreditType type, uint32 creditEntry,
    Unit* source, Difficulty creditDifficulty, DungeonEncounterList const* encounters, bool updated)
{
    using namespace NaxxChallenge::MilestoneRewards;
    if (!map || !source || !encounters || !updated || !map->IsRaid() ||
        source->FindMap() != map)
        return std::nullopt;
    auto* script = source->GetInstanceScript();
    if (!script)
        return std::nullopt;
    EncounterCreditObservation observation{
        map->GetId(), static_cast<uint32>(map->GetDifficulty()), static_cast<uint32>(creditDifficulty),
        map->GetInstanceId(), 0, 0, 0, script->GetCompletedEncounterMask(),
        true, true, updated};
    for (auto const* encounter : *encounters)
    {
        if (!encounter || encounter->creditType != type || encounter->creditEntry != creditEntry)
            continue;
        // Multiple matched definitions, even with identical indices, are
        // ambiguous. Never arbitrarily choose one.
        if (++observation.matchingRows > 1 || !encounter->dbcEntry ||
            encounter->dbcEntry->mapId != observation.mapId)
            return std::nullopt;
        observation.encounterId = encounter->dbcEntry->id;
        observation.encounterIndex = encounter->dbcEntry->encounterIndex;
    }
    if (!IsCandidateEncounterCredit(observation))
        return std::nullopt;
    return observation;
}

// Dormant representative scripted encounter adapter. In the pinned core,
// Molten Core stores the current Majordomo GUID at script slot 8 and
// emits creature credit after attempting DONE on the final add defeat.
// This deliberately does NOT equate a surrender with a direct player kill.
[[maybe_unused]] std::optional<NaxxChallenge::MilestoneRewards::EncounterCreditObservation>
InspectNativeMajordomoSurrender(Map* map, EncounterCreditType type, uint32 creditEntry,
    Unit* source, Difficulty creditDifficulty, DungeonEncounterList const* encounters, bool updated)
{
    using namespace NaxxChallenge::MilestoneRewards;
    auto observation = InspectNativeEncounterCredit(map, type, creditEntry,
        source, creditDifficulty, encounters, updated);
    if (!observation || observation->mapId != 409 || !source->ToCreature())
        return std::nullopt;

    constexpr uint32 majordomoScriptSlot = 8;
    auto* script = source->GetInstanceScript();
    if (!script || creditEntry != source->GetEntry() ||
        !IsMajordomoSurrenderCandidate(*observation, source->GetEntry(),
            type == ENCOUNTER_CREDIT_KILL_CREATURE,
            script->GetGuidData(majordomoScriptSlot) == source->GetGUID(),
            script->GetBossState(majordomoScriptSlot) == DONE))
        return std::nullopt;
    return observation;
}

enum class SnapshotSchemaState { Unchecked, Absent, Ready, Unsafe };
SnapshotSchemaState snapshotSchemaState = SnapshotSchemaState::Unchecked;
constexpr char SnapshotMarkerSource[] = "naxx-challenge-enrolled";

bool DevelopmentEnrollmentRequested()
{
    return sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentSnapshotRead", false);
}

bool LegacyEnrollmentAvailable()
{
    return snapshotSchemaState == SnapshotSchemaState::Absent && !DevelopmentEnrollmentRequested();
}

// A separate source survives ordinary compatibility-mirror updates. Presence
// is a fence, not a reward or an authoritative copy of the selection.
// Only one exact marker is valid; malformed or duplicate evidence is unknown.
std::optional<bool> HasSnapshotMarker(uint32 guid)
{
    if (!guid)
        return std::nullopt;
    auto result = CharacterDatabase.Query(
        "SELECT COUNT(*),COALESCE(SUM(BINARY source=BINARY '{}' AND BINARY data=BINARY '1'),0) "
        "FROM character_settings WHERE guid={} AND LOWER(source)='{}'",
        SnapshotMarkerSource, guid, SnapshotMarkerSource);
    if (!result || result->GetRowCount() != 1 || result->GetFieldCount() != 2 ||
        result->Fetch()[0].IsNull() || result->Fetch()[1].IsNull())
        return std::nullopt;
    auto const count = result->Fetch()[0].Get<uint64>();
    auto const exact = result->Fetch()[1].Get<uint64>();
    if (count == 0 && exact == 0)
        return false;
    if (count == 1 && exact == 1)
        return true;
    return std::nullopt;
}
constexpr char SnapshotCacheKey[] = "naxx_challenge_snapshot";

// Exact event retained by the existing cache, not a durable receipt.
// No Player or WorldSession pointer is retained across callbacks.
struct PendingSnapshotHardcoreDeath
{
    enum class Phase { Captured, Pending, Reconciled, Held, Verified };
    uint32 guid, account;
    NaxxChallenge::StoredRun original;
    NaxxChallenge::HardcoreRecovery::DeathEvidence event;
    Phase phase = Phase::Captured;
    uint64 operation = 0;
    std::optional<NaxxChallenge::RewardOperationPlan::Ledger> originalClaims;
};

// An original trigger is only a retained local observation. The native
// commissioned event driver must establish its lifetime and ordering.
struct PendingSnapshotRewardWork
{
    enum class Phase { Captured, Pending, Reconciled, Held, NonItemVerified, NonItemEmpty, MailPending, MailReady, MailComplete, CompletionVerified, CompletionEmpty };
    uint32 guid, account;
    NaxxChallenge::StoredRun original;
    uint8 observedLevel, oldLevel;
    uint64 triggeredAt;
    bool login;
    Phase phase=Phase::Captured;
    uint64 operation=0;
    std::optional<NaxxChallenge::RewardOperationPlan::NonItemBatch> nonItem;
    std::optional<NaxxChallenge::RewardOperationPlan::Completion> completion;
    struct MailClaim
    {
        NaxxChallenge::RewardOperationPlan::Key key;
        uint32 entry,count;
        uint64 earliestClaimAt,latestClaimAt;
    };
    std::optional<MailClaim> mail;
    // Complete ledger after the last verified stage, not a second writer.
    std::optional<NaxxChallenge::RewardOperationPlan::Ledger> verifiedClaims;
};

// Exact creature-death facts, not a durable intent or a native owner token.
struct PendingSnapshotSemiPenalty
{
    struct Worn { uint32 item=0,entry=0,count=0; };
    enum class Phase { Captured, Pending, Held, Verified };
    uint32 guid,account;
    NaxxChallenge::StoredRun original;
    uint64 diedAt;
    uint32 deathLevel,money;
    std::array<Worn,19> worn{};
    Phase phase=Phase::Captured;
    uint64 operation=0;
};

struct ChallengeSnapshotCache final : DataMap::Base
{
    explicit ChallengeSnapshotCache(NaxxChallenge::LoadResult result)
        : loaded(std::move(result)) {}
    NaxxChallenge::LoadResult loaded;
    uint32 claimedTalents = 0;
    bool semiDeathHandled = false;
    std::optional<PendingSnapshotSemiPenalty> semiPenalty;
    std::optional<PendingSnapshotHardcoreDeath> hardcoreDeath;
    std::optional<PendingSnapshotRewardWork> rewardWork;
#if defined(NAXX_CHALLENGE_LEVEL_OBSERVATION) && NAXX_CHALLENGE_LEVEL_OBSERVATION == 1
    // Existing cache lifetime bounds the observation; never persisted.
    mutable NaxxChallenge::LevelLifecycleObservation::Trace levelLifecycleTrace;
#endif
};


ChallengeSnapshotCache const* GetSnapshotCache(Player const* player)
{
    return player ? player->CustomData.Get<ChallengeSnapshotCache>(SnapshotCacheKey) : nullptr;
}

// Ordinary achievements only until chained rewards and realm-first effects
// have been reviewed. Do not bypass the core or progression award hooks.
bool SupportedDevelopmentAchievement(AchievementEntry const* achievement)
{
    return achievement &&
        !NaxxChallenge::CandidateAchievementCatalogue::IsDedicatedCandidateId(achievement->ID) &&
        !(achievement->flags & (ACHIEVEMENT_FLAG_COUNTER | ACHIEVEMENT_FLAG_REALM_FIRST_REACH |
            ACHIEVEMENT_FLAG_REALM_FIRST_KILL)) &&
        !sAchievementMgr->GetAchievementReward(achievement);
}

// One-time review helper only. Never run this scan on a death or level
// callback. Exact loaded DBC, achievement and quest references are only
// part of the exclusive-ownership audit; no runtime title removal here.
[[maybe_unused]] bool InspectLoadedDedicatedHardcoreTitle(uint32 id, uint32 expectedBit,
    NaxxChallenge::RunSnapshot const& snapshot)
{
    using namespace NaxxChallenge::MilestoneRewards;
    auto const* title = sCharTitlesStore.LookupEntry(id);
    if (!title || !id || title->ID != id || title->bit_index != expectedBit ||
        !IsUsableTitleBit(expectedBit, MAX_TITLE_INDEX))
        return false;
    TitleCollisionEvidence evidence{id,expectedBit,title->ID,title->bit_index,MAX_TITLE_INDEX,0,false,false,false};
    for (auto const* row : sCharTitlesStore)
        if (row && row->bit_index == expectedBit)
            ++evidence.matchingLoadedBits;
    for (auto const* achievement : sAchievementStore)
        if (achievement)
            if (auto const* reward = sAchievementMgr->GetAchievementReward(achievement))
                if (reward->titleId[0] == id || reward->titleId[1] == id)
                    evidence.achievementRewardReference = true;
    for (auto const& row : sObjectMgr->GetQuestTemplates())
        if (row.second && row.second->GetCharTitleId() == id)
            evidence.questRewardReference = true;
    for (auto const& entry : snapshot.Entries())
    {
        if (entry.slot == SETTING_HARDCORE)
            continue;
        for (auto const& milestone : entry.parameters.titles)
        {
            auto const* other = sCharTitlesStore.LookupEntry(milestone.second);
            if (milestone.second == id || !other || other->bit_index == expectedBit)
                evidence.otherChallengeReference = true;
        }
    }
    return PassesLoadedTitleCollisionScreen(evidence);
}

using NaxxChallenge::CandidateAchievementCatalogue::HasGenericRewardCollision;

// Only the rules whose runtime paths are implemented for the isolated test.
// This is not a player-facing eligibility rule or a published catalogue.
bool SupportedDevelopmentSnapshot(NaxxChallenge::StoredRun const& run)
{
    using namespace NaxxChallenge;
    constexpr RuleMask supported = Bit(SETTING_HARDCORE) | Bit(SETTING_SEMI_HARDCORE) | Bit(SETTING_SELF_CRAFTED) | Bit(SETTING_ITEM_QUALITY_LEVEL) |
        Bit(SETTING_SLOW_XP_GAIN) | Bit(SETTING_VERY_SLOW_XP_GAIN) | Bit(SETTING_QUEST_XP_ONLY) | Bit(SETTING_IRON_MAN);
    if (run.snapshot.Selected() & ~supported)
        return false;
    if (HasGenericRewardCollision(run.snapshot))
    {
        LOG_ERROR("mod-challenge-modes", "Isolated challenge snapshot uses a provisional dedicated reward ID in generic milestone configuration; hold for review");
        return false;
    }
    bool const ironMan = (run.snapshot.Selected() & Bit(SETTING_IRON_MAN)) != 0;
    // Isolated fixture only: hold overlapping death/equipment selections until approved.
    if (ironMan && (run.snapshot.Selected() & (Bit(SETTING_HARDCORE) | Bit(SETTING_SEMI_HARDCORE) | Bit(SETTING_ITEM_QUALITY_LEVEL))))
        return false;
    uint64 totalTalents = 0;
    for (auto const& entry : run.snapshot.Entries())
    {
        auto const& p = entry.parameters;
        if (p.disableLevel > 255 || (ironMan && !p.talents.empty()))
            return false;
        for (auto const& [level, title] : p.titles)
        {
            auto const* row = sCharTitlesStore.LookupEntry(title);
            if (level < 2 || !row || row->bit_index >= MAX_TITLE_INDEX)
                return false;
        }
        for (auto const& [level, points] : p.talents)
        {
            if (level < 2 || !points || points > 255)
                return false;
            totalTalents += points;
        }
        if (totalTalents > 255)
            return false;
        for (auto const& [level, id] : p.items)
        {
            auto const* proto = sObjectMgr->GetItemTemplate(id);
            if (level < 2 || !proto || !p.itemRewardAmount ||
                p.itemRewardAmount > proto->GetMaxStackSize())
                return false; // Initial fixture supports one stack per milestone.
        }
        for (auto const& [level, id] : p.achievements)
            if (level < 2 || !SupportedDevelopmentAchievement(sAchievementStore.LookupEntry(id)))
                return false;
    }
    return true;
}

bool HasUnsettledSnapshotHardcoreDeath(ChallengeSnapshotCache const& cache)
{
    return cache.hardcoreDeath &&
        cache.hardcoreDeath->phase != PendingSnapshotHardcoreDeath::Phase::Verified;
}

bool HasUnsettledSnapshotSemiPenalty(ChallengeSnapshotCache const& cache)
{
    return cache.semiDeathHandled && (!cache.semiPenalty ||
        cache.semiPenalty->phase!=PendingSnapshotSemiPenalty::Phase::Verified);
}

bool HasUnsettledSnapshotDeath(ChallengeSnapshotCache const& cache)
{
    return HasUnsettledSnapshotHardcoreDeath(cache) || HasUnsettledSnapshotSemiPenalty(cache);
}

NaxxChallenge::RuleParameters const* GetActiveSnapshotParameters(Player const* player, ChallengeModeSettings slot)
{
    auto const* cache = GetSnapshotCache(player);
    if (!cache || !cache->loaded.run)
        return nullptr;
    if (slot == SETTING_HARDCORE && HasUnsettledSnapshotHardcoreDeath(*cache))
        return nullptr; // Stop further Hardcore credit from the captured death.
    auto const& run = *cache->loaded.run;
    auto const state = run.lifecycle.find(slot);
    if (state == run.lifecycle.end() || state->second.status != NaxxChallenge::RuleStatus::Active)
        return nullptr;
    auto const* entry = run.snapshot.Find(slot);
    return entry ? &entry->parameters : nullptr;
}
// Title claims are durable entitlements, not a promise that the client has
// already received a packet. Replaying SetTitle is idempotent and repairs a
// crash after commit but before the normal character save. Talent claims use the same durable entitlement ledger.
// Generic claims now use the typed owner continuation below.
[[maybe_unused]] bool ApplyDevelopmentTitleClaims(Player* player, NaxxChallenge::StoredRun const& run)
{
    using namespace NaxxChallenge;
    if (HasGenericRewardCollision(run.snapshot))
        return false;
    bool hasTitles = false;
    for (auto const& entry : run.snapshot.Entries())
        hasTitles |= !entry.parameters.titles.empty();
    if (!hasTitles)
        return true;

    auto result = CharacterDatabase.Query(
        "SELECT q.rule_id,q.level,m.reward_value FROM (SELECT {} AS guid) requested "
        "LEFT JOIN naxx_challenge_reward_claim q ON q.guid=requested.guid AND q.reward_kind='title' "
        "LEFT JOIN naxx_challenge_milestone m ON m.guid=q.guid AND m.rule_id=q.rule_id "
        "AND m.level=q.level AND m.reward_kind=q.reward_kind", player->GetGUID().GetCounter());
    if (!result)
        return false;
    std::vector<CharTitlesEntry const*> titles;
    do
    {
        auto const* f = result->Fetch();
        if (f[0].IsNull())
            return result->GetRowCount() == 1 && f[1].IsNull() && f[2].IsNull();
        auto const* rule = FindRule(f[0].Get<std::string>());
        auto const* entry = rule ? run.snapshot.Find(rule->slot) : nullptr;
        if (!entry || f[1].IsNull() || f[2].IsNull())
            return false;
        auto const level = f[1].Get<uint8>();
        auto const id = f[2].Get<uint32>();
        auto const found = entry->parameters.titles.find(level);
        auto const* title = sCharTitlesStore.LookupEntry(id);
        if (found == entry->parameters.titles.end() || found->second != id || !title || title->bit_index >= MAX_TITLE_INDEX)
            return false;
        titles.push_back(title);
    } while (result->NextRow());

    for (auto const* title : titles)
        player->SetTitle(title);
    return true;
}

// Claims record earned entitlements. Replay through the normal achievement
// manager after its character data is loaded. A denied award remains pending;
// never force completion or bypass any existing module's restrictions.
[[maybe_unused]] bool ApplyDevelopmentAchievementClaims(Player* player, NaxxChallenge::StoredRun const& run)
{
    using namespace NaxxChallenge;
    if (HasGenericRewardCollision(run.snapshot))
        return false;
    bool hasAchievements = false;
    for (auto const& entry : run.snapshot.Entries())
        hasAchievements |= !entry.parameters.achievements.empty();
    if (!hasAchievements)
        return true;

    auto result = CharacterDatabase.Query(
        "SELECT q.rule_id,q.level,m.reward_value FROM (SELECT {} AS guid) requested "
        "LEFT JOIN naxx_challenge_reward_claim q ON q.guid=requested.guid AND q.reward_kind='achievement' "
        "LEFT JOIN naxx_challenge_milestone m ON m.guid=q.guid AND m.rule_id=q.rule_id "
        "AND m.level=q.level AND m.reward_kind=q.reward_kind", player->GetGUID().GetCounter());
    if (!result)
        return false;
    std::vector<AchievementEntry const*> achievements;
    do
    {
        auto const* f = result->Fetch();
        if (f[0].IsNull())
            return result->GetRowCount() == 1 && f[1].IsNull() && f[2].IsNull();
        auto const* rule = FindRule(f[0].Get<std::string>());
        auto const* entry = rule ? run.snapshot.Find(rule->slot) : nullptr;
        if (!entry || f[1].IsNull() || f[2].IsNull())
            return false;
        auto const level = f[1].Get<uint8>();
        auto const id = f[2].Get<uint32>();
        auto const found = entry->parameters.achievements.find(level);
        auto const* achievement = sAchievementStore.LookupEntry(id);
        if (found == entry->parameters.achievements.end() || found->second != id ||
            !SupportedDevelopmentAchievement(achievement))
            return false;
        achievements.push_back(achievement);
    } while (result->NextRow());

    for (auto const* achievement : achievements)
    {
        if (player->HasAchieved(achievement->ID))
            continue;
        player->CompletedAchievement(achievement);
        if (!player->HasAchieved(achievement->ID))
            LOG_DEBUG("mod-challenge-modes", "Development achievement entitlement {} remains pending for character {}",
                achievement->ID, player->GetGUID().GetCounter());
    }
    return true;
}

// Read the ledger, not the aggregate legacy bonus count. Repeated reads and
// talent recalculations cannot increment the stored bonus counter.
[[maybe_unused]] std::optional<uint32> ReadDevelopmentTalentClaims(Player* player, NaxxChallenge::StoredRun const& run)
{
    using namespace NaxxChallenge;
    bool hasTalents = false;
    for (auto const& entry : run.snapshot.Entries())
        hasTalents |= !entry.parameters.talents.empty();
    if (!hasTalents)
        return 0u;

    auto result = CharacterDatabase.Query(
        "SELECT q.rule_id,q.level,m.reward_value FROM (SELECT {} AS guid) requested "
        "LEFT JOIN naxx_challenge_reward_claim q ON q.guid=requested.guid AND q.reward_kind='talent' "
        "LEFT JOIN naxx_challenge_milestone m ON m.guid=q.guid AND m.rule_id=q.rule_id "
        "AND m.level=q.level AND m.reward_kind=q.reward_kind", player->GetGUID().GetCounter());
    if (!result)
        return std::nullopt;

    uint64 total = 0;
    do
    {
        auto const* f = result->Fetch();
        if (f[0].IsNull())
        {
            if (result->GetRowCount() == 1 && f[1].IsNull() && f[2].IsNull())
                return 0u;
            return std::nullopt;
        }
        auto const* rule = FindRule(f[0].Get<std::string>());
        auto const* entry = rule ? run.snapshot.Find(rule->slot) : nullptr;
        if (!entry || f[1].IsNull() || f[2].IsNull())
            return std::nullopt;
        auto const level = f[1].Get<uint8>();
        auto const value = f[2].Get<uint32>();
        auto const found = entry->parameters.talents.find(level);
        if (found == entry->parameters.talents.end() || found->second != value)
            return std::nullopt;
        total += value;
        if (total > 255)
            return std::nullopt;
    } while (result->NextRow());
    return static_cast<uint32>(total);
}

// Item claims are NOT inserted by the replayable entitlement path. A
// plain unique insert and its newly created mail/item share one transaction.
// Item rewards and completion use retained native owner continuations below.
constexpr char SnapshotDraftKey[] = "naxx_challenge_draft";

struct SnapshotDraft final : DataMap::Base
{
    NaxxChallenge::RuleMask selected = 0;
};

// Compatibility mirror only; durable snapshots are authoritative. A stale
// autosave after enrollment is repaired from the snapshot on next login.
void ApplySnapshotMaintenancePolicy(Player* player, NaxxChallenge::StoredRun const& run)
{
    bool blocked = false;
    for (auto const& [slot, state] : run.lifecycle)
        blocked |= state.status == NaxxChallenge::RuleStatus::Active ||
            (slot == SETTING_HARDCORE && state.status == NaxxChallenge::RuleStatus::Failed);
    player->SetAutomatedMaintenanceBlocked(blocked);
    auto const pricing = run.lifecycle.find(SETTING_COST_OF_LIVING);
    player->SetNativeNpcServicePricingRequired(pricing != run.lifecycle.end() &&
        pricing->second.status == NaxxChallenge::RuleStatus::Active);
}

void MirrorSnapshot(Player* player, NaxxChallenge::StoredRun const& run)
{
    ApplySnapshotMaintenancePolicy(player, run);
    for (auto const& rule : NaxxChallenge::Rules)
    {
        if (!NaxxChallenge::IsLegacyRule(rule.slot))
            continue; // New rules never expand or repurpose the old settings vector.
        auto const state = run.lifecycle.find(rule.slot);
        bool const active = state != run.lifecycle.end() &&
            state->second.status == NaxxChallenge::RuleStatus::Active;
        bool const failedHardcore = rule.slot == SETTING_HARDCORE && state != run.lifecycle.end() &&
            state->second.status == NaxxChallenge::RuleStatus::Failed;
        player->UpdatePlayerSetting("mod-challenge-modes", rule.slot, (active || failedHardcore) ? 1 : 0);
    }
    auto const hardcore = run.lifecycle.find(SETTING_HARDCORE);
    player->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_DEAD,
        hardcore != run.lifecycle.end() && hardcore->second.status == NaxxChallenge::RuleStatus::Failed ? 1 : 0);
}

// A failed Hardcore rule is no longer reward-active but continues to block
// resurrection. Stage 4 will add the explicit, irreversible recovery state.
bool SnapshotHardcoreLocked(Player const* player)
{
    auto const* cache = GetSnapshotCache(player);
    if (!cache || !cache->loaded.run)
        return false;
    auto const it = cache->loaded.run->lifecycle.find(SETTING_HARDCORE);
    return it != cache->loaded.run->lifecycle.end() &&
        it->second.status != NaxxChallenge::RuleStatus::Completed;
}

// The native death hook captures facts only. It is not assumed to run in
// the world-manager owner callback or to have durable writer authority.
enum class DeathCapture { NotApplicable, Captured, AlreadyCaptured, Refused };

DeathCapture CaptureSnapshotHardcoreDeath(Player* player, ChallengeSnapshotCache& cache)
{
    using namespace NaxxChallenge;
    if (!player || !cache.loaded.run) return DeathCapture::Refused;
    auto const& run=*cache.loaded.run;
    auto const it=run.lifecycle.find(SETTING_HARDCORE);
    if(cache.hardcoreDeath) return DeathCapture::AlreadyCaptured;
    if(it==run.lifecycle.end() || it->second.status!=RuleStatus::Active)
        return DeathCapture::NotApplicable;
    auto const* session=player->GetSession();
    auto const guid=player->GetGUID().GetCounter();
    auto const level=player->GetLevel();
    auto const now=GameTime::GetGameTime().count();
    if(!session || session->GetPlayer()!=player || !guid || !session->GetAccountId() ||
        player->IsAlive() || !level || level>255 || now<=0 ||
        static_cast<uint64>(now)<run.activatedAt || !run.snapshot.Find(SETTING_HARDCORE) ||
        it->second!=StoredRuleState{RuleStatus::Active,0,std::nullopt} ||
        run.recoveryState!=HardcoreRecovery::State::NotFailed || run.recoveryReceipt)
        return DeathCapture::Refused;
    cache.hardcoreDeath.emplace(PendingSnapshotHardcoreDeath{
        guid,session->GetAccountId(),run,{static_cast<std::uint8_t>(level),static_cast<uint64>(now)},
        PendingSnapshotHardcoreDeath::Phase::Captured,0,std::nullopt});
    return DeathCapture::Captured;
}

// Whole generic claim image, including item claims. Dedicated reward history,
// stable schema and original event ordering require independent core proof.
[[maybe_unused]] std::optional<NaxxChallenge::RewardOperationPlan::Ledger>
ReadOriginalGenericClaims(uint32 guid,NaxxChallenge::StoredRun const& original,uint64 latestAt)
{
    namespace RP=NaxxChallenge::RewardOperationPlan;
    using namespace NaxxChallenge;
    auto result=CharacterDatabase.Query(
        "SELECT q.guid,q.rule_id,q.level,q.reward_kind,q.claimed_at,m.reward_value "
        "FROM (SELECT {} AS guid) requested LEFT JOIN naxx_challenge_reward_claim q ON q.guid=requested.guid "
        "LEFT JOIN naxx_challenge_milestone m ON m.guid=q.guid AND m.rule_id=q.rule_id "
        "AND m.level=q.level AND m.reward_kind=q.reward_kind",guid);
    if(!result || result->GetFieldCount()!=6) return std::nullopt;
    RP::Ledger ledger;
    do
    {
        auto const* f=result->Fetch();
        if(f[0].IsNull())
        {
            if(result->GetRowCount()!=1 || !f[1].IsNull() || !f[2].IsNull() ||
                !f[3].IsNull() || !f[4].IsNull() || !f[5].IsNull()) return std::nullopt;
            return ledger;
        }
        if(f[0].Get<uint32>()!=guid || f[1].IsNull() || f[2].IsNull() ||
            f[3].IsNull() || f[4].IsNull() || f[5].IsNull()) return std::nullopt;
        auto const* rule=FindRule(f[1].Get<std::string>());
        auto const* entry=rule ? original.snapshot.Find(rule->slot):nullptr;
        if(!entry) return std::nullopt;
        auto const level=f[2].Get<uint8>();
        auto const kindName=f[3].Get<std::string>();
        std::optional<RP::Kind> kind;
        if(kindName=="title") kind=RP::Kind::Title;
        else if(kindName=="talent") kind=RP::Kind::Talent;
        else if(kindName=="item") kind=RP::Kind::Item;
        else if(kindName=="achievement") kind=RP::Kind::Achievement;
        if(!kind || level<2) return std::nullopt;
        auto const* rewards=RP::Rewards(entry->parameters,*kind);
        auto const found=rewards->find(level);
        auto const value=f[5].Get<uint32>();
        auto const time=f[4].Get<uint64>();
        auto const life=original.lifecycle.find(rule->slot);
        if(life==original.lifecycle.end() ||
            (life->second.status!=RuleStatus::Active && time>life->second.endedAt) ||
            found==rewards->end() || !value || value!=found->second ||
            time<original.activatedAt || time>latestAt ||
            (entry->parameters.disableLevel && level>entry->parameters.disableLevel) ||
            !ledger.emplace(RP::Key{rule->slot,level,*kind},RP::Claim{value,time}).second)
            return std::nullopt;
    } while(result->NextRow());
    return ledger;
}

#if defined(COSMIC_MANAGED_CHALLENGE_HARDCORE_DEATH_API_VERSION) && COSMIC_MANAGED_CHALLENGE_HARDCORE_DEATH_API_VERSION == 1
// Review candidate only: no caller registered. Only the commissioned
// original world-owner driver may call this, never a timer or login replay.
[[maybe_unused]] void AdvanceSnapshotHardcoreDeathOnOwner(Player* player)
{
    using namespace NaxxChallenge;
    using Phase=PendingSnapshotHardcoreDeath::Phase;
    using Result=WorldSession::ManagedChallengeDeathResult;
    using Submission=WorldSession::ManagedChallengeMailSubmission;
    auto* cache=player ? player->CustomData.Get<ChallengeSnapshotCache>(SnapshotCacheKey):nullptr;
    auto* session=player ? player->GetSession():nullptr;
    if(!cache || !cache->loaded.run || !cache->hardcoreDeath || !session ||
        !session->IsAltProgressionOwnerCallback(player) || session->GetPlayer()!=player)
        return;
    auto& pending=*cache->hardcoreDeath;
    if(pending.phase==Phase::Held || pending.phase==Phase::Verified) return;
    auto hold=[&] { pending.phase=Phase::Held; };
    if(player->GetGUID().GetCounter()!=pending.guid || session->GetAccountId()!=pending.account ||
        player->IsAlive() || player->GetLevel()!=pending.event.level)
    {
        hold();
        return;
    }
    if(pending.phase==Phase::Captured)
    {
        auto const* entry=pending.original.snapshot.Find(SETTING_HARDCORE);
        auto const original=LoadRun(pending.guid);
        auto claims=ReadOriginalGenericClaims(pending.guid,pending.original,pending.event.diedAt);
        if(!entry || HasGenericRewardCollision(pending.original.snapshot) ||
            !RewardOperationPlan::SameRun(pending.original,cache->loaded) ||
            !RewardOperationPlan::SameRun(pending.original,original) || !claims ||
            !session->IsAltProgressionOwnerCallback(player))
        {
            hold();
            return;
        }
        pending.originalClaims=std::move(claims);
        WorldSession::ManagedChallengeHardcoreDeathRequest request;
        request.activated=pending.original.activatedAt;
        request.diedAt=pending.event.diedAt;
        request.schema=pending.original.snapshot.SchemaVersion();
        request.handler=entry->handlerVersion;
        request.xpBits=std::bit_cast<uint32>(entry->parameters.xpMultiplier);
        request.disableLevel=entry->parameters.disableLevel;
        request.itemRewardAmount=entry->parameters.itemRewardAmount;
        request.deathLevel=pending.event.level;
        pending.phase=Phase::Held;
        auto const submitted=session->RequestManagedChallengeHardcoreDeath(request);
        pending.operation=submitted.operation;
        if(submitted.state==Submission::Pending && submitted.operation)
            pending.phase=Phase::Pending;
        return;
    }
    auto const result=session->InspectManagedChallengeHardcoreDeath(pending.operation);
    if(result==Result::Pending) return;
    if(result!=Result::NeedsReconciliation)
    {
        hold(); // Unknown/held is not a receipt. Do not resubmit.
        return;
    }
    if(pending.phase==Phase::Pending)
    {
        auto durable=LoadRun(pending.guid);
        auto claims=ReadOriginalGenericClaims(pending.guid,pending.original,pending.event.diedAt);
        if(!pending.originalClaims || !claims || *claims!=*pending.originalClaims ||
            !RewardOperationPlan::SameRun(pending.original,cache->loaded) ||
            !MatchesHardcoreDeathTransition(pending.original,pending.event,durable) ||
            !session->IsAltProgressionOwnerCallback(player))
        {
            hold();
            return;
        }
        cache->loaded=std::move(durable);
        // Only the original Hardcore mirror slots change, exactly once.
        player->UpdatePlayerSetting("mod-challenge-modes",SETTING_HARDCORE,1);
        player->UpdatePlayerSetting("mod-challenge-modes",HARDCORE_DEAD,1);
        ApplySnapshotMaintenancePolicy(player,*cache->loaded.run);
        pending.phase=Phase::Reconciled;
    }
    if(pending.phase!=Phase::Reconciled ||
        !MatchesHardcoreDeathTransition(pending.original,pending.event,cache->loaded))
    {
        hold();
        return;
    }
    auto const confirmed=session->ConfirmManagedChallengeHardcoreDeath(pending.operation);
    if(confirmed==Result::Verified) pending.phase=Phase::Verified;
    else if(confirmed!=Result::Pending && confirmed!=Result::NeedsReconciliation) hold();
}
#endif

// Capture the original login/level trigger without assuming a map callback
// has world-owner authority. A conflicting trigger is held, never substituted.
bool CaptureSnapshotRewardWork(Player* player,ChallengeSnapshotCache& cache,uint8 oldLevel,bool login)
{
    if(!player || !cache.loaded.run || HasUnsettledSnapshotDeath(cache)) return false;
    auto const* session=player->GetSession();
    auto const now=GameTime::GetGameTime().count();
    if(!session || session->GetPlayer()!=player || !player->GetGUID().IsPlayer() ||
        !player->GetGUID().GetCounter() || !session->GetAccountId() || !player->GetLevel() ||
        now<=0 || static_cast<uint64>(now)<cache.loaded.run->activatedAt) return false;
    if(cache.rewardWork)
    {
        auto& work=*cache.rewardWork;
        if(work.guid==player->GetGUID().GetCounter() && work.account==session->GetAccountId() &&
            work.observedLevel==player->GetLevel() && work.oldLevel==oldLevel && work.login==login)
            return true; // Multiple rule callbacks may observe the same trigger.
        work.phase=PendingSnapshotRewardWork::Phase::Held;
        return false;
    }
    cache.rewardWork.emplace(PendingSnapshotRewardWork{player->GetGUID().GetCounter(),session->GetAccountId(),
        *cache.loaded.run,player->GetLevel(),oldLevel,static_cast<uint64>(now),login,
        PendingSnapshotRewardWork::Phase::Captured,0,std::nullopt,std::nullopt,std::nullopt,std::nullopt});
    return true;
}

#if defined(COSMIC_MANAGED_CHALLENGE_REWARD_BATCH_API_VERSION) && COSMIC_MANAGED_CHALLENGE_REWARD_BATCH_API_VERSION == 1
namespace RewardCore=Acore::CharacterWriteOrdering;
namespace RP=NaxxChallenge::RewardOperationPlan;

// Actual v1 value ABI. Include EVERY frozen rule/milestone, not just missing
// claims. Independent core proof covers pricing/recovery/dedicated evidence.
std::optional<RewardCore::ChallengeRewardRequest> BuildNativeRewardRequest(
    NaxxChallenge::StoredRun const& run,RP::Ledger const& ledger,uint8 observed,uint8 durable,
    uint64 requestedAt,RewardCore::ChallengeRewardBatchKind kind)
{
    using namespace NaxxChallenge;
    if(!RP::ValidInput(run,ledger,observed,durable,requestedAt)) return std::nullopt;
    RewardCore::ChallengeRewardRequest request;
    request.kind=kind;
    request.activated=run.activatedAt;
    request.requestedAt=requestedAt;
    request.schema=run.snapshot.SchemaVersion();
    request.observedLevel=observed;
    request.durableLevel=durable;
    for(auto const& entry:run.snapshot.Entries())
    {
        auto const* def=FindRule(entry.slot);
        if(!def || entry.handlerVersion!=1) return std::nullopt;
        auto const& state=run.lifecycle.at(entry.slot);
        RewardCore::ChallengeRuleLife life;
        switch(state.status)
        {
            case RuleStatus::Active: life=RewardCore::ChallengeRuleLife::Active; break;
            case RuleStatus::Failed: life=RewardCore::ChallengeRuleLife::Failed; break;
            case RuleStatus::Completed: life=RewardCore::ChallengeRuleLife::Completed; break;
            default: return std::nullopt;
        }
        request.rules.push_back({std::string(def->id),entry.handlerVersion,
            std::bit_cast<uint32>(entry.parameters.xpMultiplier),entry.parameters.disableLevel,
            entry.parameters.itemRewardAmount,life,state.endedAt});
        for(auto k:RP::Kinds)
            for(auto const& [level,value]:*RP::Rewards(entry.parameters,k))
            {
                if(request.milestones.size()>=1024) return std::nullopt;
                RewardCore::ChallengeMilestoneKind nativeKind;
                switch(k)
                {
                    case RP::Kind::Title: nativeKind=RewardCore::ChallengeMilestoneKind::Title; break;
                    case RP::Kind::Talent: nativeKind=RewardCore::ChallengeMilestoneKind::Talent; break;
                    case RP::Kind::Item: nativeKind=RewardCore::ChallengeMilestoneKind::Item; break;
                    case RP::Kind::Achievement: nativeKind=RewardCore::ChallengeMilestoneKind::Achievement; break;
                    default: return std::nullopt;
                }
                auto const claim=ledger.find(RP::Key{entry.slot,level,k});
                request.milestones.push_back({std::string(def->id),level,nativeKind,value,
                    claim==ledger.end()?0:claim->second.claimedAt});
            }
    }
    std::sort(request.rules.begin(),request.rules.end(),[](auto const& a,auto const& b){return a.id<b.id;});
    std::sort(request.milestones.begin(),request.milestones.end(),[](auto const& a,auto const& b){
        return std::tie(a.rule,a.level,a.kind)<std::tie(b.rule,b.level,b.kind);
    });
    return request;
}

bool MatchesRewardWorkOwner(Player* player,PendingSnapshotRewardWork const& work)
{
    auto* session=player?player->GetSession():nullptr;
    return session && session->GetPlayer()==player && session->IsAltProgressionOwnerCallback(player) &&
        player->GetGUID().GetCounter()==work.guid && session->GetAccountId()==work.account &&
        player->GetLevel()==work.observedLevel;
}

// Unregistered owner-driver entry. No new work while the original request is
// held. Completion may only be requested after the nonitem stage is terminal;
// the future driver must complete mail and independently prove all coverage.
[[maybe_unused]] void BeginSnapshotRewardBatchOnOwner(Player* player,RewardCore::ChallengeRewardBatchKind kind)
{
    using namespace NaxxChallenge;
    using Phase=PendingSnapshotRewardWork::Phase;
    using Submission=WorldSession::ManagedChallengeMailSubmission;
    auto* cache=player?player->CustomData.Get<ChallengeSnapshotCache>(SnapshotCacheKey):nullptr;
    if(!cache || !cache->rewardWork || !cache->loaded.run || HasUnsettledSnapshotDeath(*cache)) return;
    auto& work=*cache->rewardWork;
    if(!MatchesRewardWorkOwner(player,work)) return;
    bool const completion=kind==RewardCore::ChallengeRewardBatchKind::Completion;
    if((!completion && (kind!=RewardCore::ChallengeRewardBatchKind::NonItem || work.phase!=Phase::Captured)) ||
        (completion && work.phase!=Phase::MailComplete)) return;
    auto hold=[&]{work.phase=Phase::Held;};
    auto const now=GameTime::GetGameTime().count();
    if(now<=0 || static_cast<uint64>(now)<work.triggeredAt ||
        !RP::SameRun(work.original,cache->loaded) ||
        !RP::SameRun(work.original,LoadRun(work.guid))) {hold();return;}
    auto persisted=CharacterDatabase.Query("SELECT level FROM characters WHERE guid={} AND account={}",work.guid,work.account);
    if(!persisted || persisted->GetRowCount()!=1 || persisted->GetFieldCount()!=1 ||
        persisted->Fetch()[0].IsNull()) {hold();return;}
    auto const level=persisted->Fetch()[0].Get<uint32>();
    auto claims=ReadOriginalGenericClaims(work.guid,work.original,static_cast<uint64>(now));
    if(!level || level>255 || !claims || !MatchesRewardWorkOwner(player,work)) {hold();return;}
    auto const durable=static_cast<uint8>(level);
    if(completion)
    {
        if(!work.verifiedClaims || *claims!=*work.verifiedClaims) {hold();return;}
        auto plan=RP::BuildCompletion(work.original,*claims,work.observedLevel,durable,now,false);
        if(!plan) {hold();return;}
        if(plan->waitingClaims) return; // Driver has not completed all required mail/claims.
        if(!plan->due) {work.phase=Phase::CompletionEmpty;return;}
        work.completion=std::move(plan);
        work.nonItem.reset();
    }
    else
    {
        auto plan=RP::BuildNonItemBatch(work.original,*claims,work.observedLevel,durable,now);
        if(!plan) {hold();return;}
        if(plan->insert.empty()) {work.verifiedClaims=plan->before;work.phase=Phase::NonItemEmpty;return;}
        work.nonItem=std::move(plan);
    }
    auto request=BuildNativeRewardRequest(work.original,*claims,work.observedLevel,durable,now,kind);
    if(!request) {hold();return;}
    work.phase=Phase::Held; // Even a refusal cannot silently replay this trigger.
    auto const submitted=player->GetSession()->RequestManagedChallengeRewardBatch(*request);
    work.operation=submitted.operation;
    if(submitted.state==Submission::Pending && submitted.operation) work.phase=Phase::Pending;
}

// No SQL/hook work after the one-shot reconciliation. A repeated Confirm
// must only use the original retained local evidence, never stale the gate.
[[maybe_unused]] void AdvanceSnapshotRewardBatchOnOwner(Player* player)
{
    using namespace NaxxChallenge;
    using Phase=PendingSnapshotRewardWork::Phase;
    using Result=WorldSession::ManagedChallengeRewardBatchResult;
    auto* cache=player?player->CustomData.Get<ChallengeSnapshotCache>(SnapshotCacheKey):nullptr;
    if(!cache || !cache->rewardWork || !cache->loaded.run || HasUnsettledSnapshotDeath(*cache)) return;
    auto& work=*cache->rewardWork;
    if(!MatchesRewardWorkOwner(player,work) || (work.phase!=Phase::Pending && work.phase!=Phase::Reconciled)) return;
    auto* session=player->GetSession();
    auto hold=[&]{work.phase=Phase::Held;};
    if(!work.operation || work.nonItem.has_value()==work.completion.has_value()) {hold();return;}
    auto const result=session->InspectManagedChallengeRewardBatch(work.operation);
    if(result==Result::Pending) return;
    if(result!=Result::NeedsReconciliation) {hold();return;}
    if(work.phase==Phase::Pending)
    {
        auto durable=LoadRun(work.guid);
        auto const requestedAt=work.completion?work.completion->endedAt:work.nonItem->requestedAt;
        auto claims=ReadOriginalGenericClaims(work.guid,work.original,requestedAt);
        if(!claims || !RP::SameRun(work.original,cache->loaded) ||
            !MatchesRewardWorkOwner(player,work)) {hold();return;}
        if(work.completion)
        {
            if(!RP::MatchesCompletionPostimage(*work.completion,durable,*claims)) {hold();return;}
            cache->loaded=std::move(durable);
            MirrorSnapshot(player,*cache->loaded.run);
        }
        else
        {
            if(!RP::MatchesNonItemPostimage(*work.nonItem,durable,*claims)) {hold();return;}
            // Only used by later stages after the original batch is Verified.
            work.verifiedClaims=*claims;
            auto points=ReadDevelopmentTalentClaims(player,*cache->loaded.run);
            if(!points || !ApplyDevelopmentTitleClaims(player,*cache->loaded.run) ||
                !ApplyDevelopmentAchievementClaims(player,*cache->loaded.run)) {hold();return;}
            if(cache->claimedTalents!=*points)
            {
                cache->claimedTalents=*points;
                player->InitTalentForLevel();
            }
        }
        // These existing native effects need independently commissioned hook,
        // cache and persistence coverage before this driver may be registered.
        work.phase=Phase::Reconciled;
    }
    if(!MatchesRewardWorkOwner(player,work)) {hold();return;}
    if(work.completion ?
        !MatchesCompletionTransition(work.original,work.completion->due,work.completion->endedAt,cache->loaded) :
        !RP::SameRun(work.original,cache->loaded)) {hold();return;}
    auto const confirmed=session->ConfirmManagedChallengeRewardBatch(work.operation);
    if(confirmed==Result::Verified) work.phase=work.completion?Phase::CompletionVerified:Phase::NonItemVerified;
    else if(confirmed!=Result::Pending && confirmed!=Result::NeedsReconciliation) hold();
}
#endif

#if defined(COSMIC_MANAGED_CHALLENGE_MAIL_CREATION_API_VERSION) && COSMIC_MANAGED_CHALLENGE_MAIL_CREATION_API_VERSION == 1 && defined(COSMIC_MANAGED_CHALLENGE_REWARD_BATCH_API_VERSION) && COSMIC_MANAGED_CHALLENGE_REWARD_BATCH_API_VERSION == 1
// Review only: called by the future commissioned post-mail-load owner
// driver, not the map/level/login hooks or an arbitrary timer.
// A verified native mail result is one-shot; no reissue on any refusal.
[[maybe_unused]] void AdvanceSnapshotItemClaimsOnOwner(Player* player)
{
    using namespace NaxxChallenge;
    using Phase=PendingSnapshotRewardWork::Phase;
    using Result=WorldSession::ManagedChallengeMailResult;
    using Submission=WorldSession::ManagedChallengeMailSubmission;
    auto* cache=player?player->CustomData.Get<ChallengeSnapshotCache>(SnapshotCacheKey):nullptr;
    if(!cache || !cache->rewardWork || !cache->loaded.run || HasUnsettledSnapshotDeath(*cache)) return;
    auto& work=*cache->rewardWork;
    if(!MatchesRewardWorkOwner(player,work)) return;
    if(work.phase!=Phase::NonItemVerified && work.phase!=Phase::NonItemEmpty &&
        work.phase!=Phase::MailReady && work.phase!=Phase::MailPending) return;
    auto* session=player->GetSession();
    auto hold=[&]{work.phase=Phase::Held;};
    if(!work.verifiedClaims) {hold();return;}

    if(work.phase==Phase::MailPending)
    {
        if(!work.mail || !work.operation) {hold();return;}
        auto const result=session->TakeManagedChallengeMailResult(work.operation);
        if(result==Result::Pending) return;
        if(result!=Result::Verified) {hold();return;}
        // The native result attests the exact original item/mail/link and
        // claim receipt. Check the entire domain separately; a failure here
        // requires intervention, not another request or inferred rollback.
        work.phase=Phase::Held;
        auto const now=GameTime::GetGameTime().count();
        if(now<=0 || !MatchesRewardWorkOwner(player,work) ||
            !RP::SameRun(work.original,cache->loaded) ||
            !RP::SameRun(work.original,LoadRun(work.guid))) return;
        auto claims=ReadOriginalGenericClaims(work.guid,work.original,static_cast<uint64>(now));
        if(!claims || !MatchesRewardWorkOwner(player,work)) return;
        auto const inserted=claims->find(work.mail->key);
        if(inserted==claims->end() || inserted->second.value!=work.mail->entry ||
            inserted->second.claimedAt<work.mail->earliestClaimAt ||
            inserted->second.claimedAt>work.mail->latestClaimAt) return;
        auto expected=*work.verifiedClaims;
        if(!expected.emplace(work.mail->key,inserted->second).second || expected!=*claims) return;
        work.verifiedClaims=std::move(expected);
        // Only a verified result and full matching domain allow the next
        // distinct original milestone. Never create the same item again.
        work.mail.reset();
        work.operation=0;
        work.phase=Phase::MailReady;
        return;
    }

    if(work.mail) {hold();return;}
    auto const now=GameTime::GetGameTime().count();
    if(now<=0 || static_cast<uint64>(now)<work.triggeredAt ||
        !RP::SameRun(work.original,cache->loaded) ||
        !RP::SameRun(work.original,LoadRun(work.guid))) {hold();return;}
    auto persisted=CharacterDatabase.Query("SELECT level FROM characters WHERE guid={} AND account={}",work.guid,work.account);
    if(!persisted || persisted->GetRowCount()!=1 || persisted->GetFieldCount()!=1 ||
        persisted->Fetch()[0].IsNull()) {hold();return;}
    auto const level=persisted->Fetch()[0].Get<uint32>();
    auto claims=ReadOriginalGenericClaims(work.guid,work.original,static_cast<uint64>(now));
    if(!level || level>255 || !claims || *claims!=*work.verifiedClaims ||
        !RP::ValidInput(work.original,*claims,work.observedLevel,static_cast<uint8>(level),now) ||
        !MatchesRewardWorkOwner(player,work)) {hold();return;}

    // Preserve the original snapshot's rule order and milestone map order.
    for(auto const& entry:work.original.snapshot.Entries())
    {
        if(work.original.lifecycle.at(entry.slot).status!=RuleStatus::Active) continue;
        for(auto const& [milestone,id]:entry.parameters.items)
        {
            RP::Key key{entry.slot,milestone,RP::Kind::Item};
            if(milestone>work.observedLevel || milestone>level ||
                (entry.parameters.disableLevel && milestone>entry.parameters.disableLevel) ||
                claims->contains(key)) continue;
            auto const* rule=FindRule(entry.slot);
            auto const* proto=sObjectMgr->GetItemTemplate(id);
            auto const count=entry.parameters.itemRewardAmount;
            if(!rule || !proto || !count || count>proto->GetMaxStackSize() ||
                !MatchesRewardWorkOwner(player,work)) {hold();return;}
            WorldSession::ManagedChallengeMailRequest request;
            request.activated=work.original.activatedAt;
            request.schema=work.original.snapshot.SchemaVersion();
            request.handler=entry.handlerVersion;
            request.xpBits=std::bit_cast<uint32>(entry.parameters.xpMultiplier);
            request.disableLevel=entry.parameters.disableLevel;
            request.level=milestone;
            request.rule=std::string(rule->id);
            request.entry=id;
            request.count=count;
            // Core assigns the exact original claim time synchronously
            // within this call. Retain its possible time interval; the
            // native positive receipt (not the interval) proves identity.
            auto const before=GameTime::GetGameTime().count();
            if(before<=0 || before<now) {hold();return;}
            work.mail.emplace(PendingSnapshotRewardWork::MailClaim{
                key,id,count,static_cast<uint64>(before),0});
            work.phase=Phase::Held;
            auto const submitted=session->RequestManagedChallengeRewardMail(std::move(request));
            work.operation=submitted.operation;
            auto const after=GameTime::GetGameTime().count();
            if(after<before || !MatchesRewardWorkOwner(player,work)) return;
            work.mail->latestClaimAt=static_cast<uint64>(after);
            if(submitted.state==Submission::Pending && submitted.operation)
                work.phase=Phase::MailPending;
            return; // At most ONE original item creation per continuation.
        }
    }
    work.phase=Phase::MailComplete;
}
#endif

// Legacy incomplete debt cannot be replayed against a later inventory or
// money image. Read-only admission check, not terminal receipt verification.
bool NoUnresolvedSemiPenaltyRows(Player* player)
{
    auto const guid=player->GetGUID().GetCounter();
    auto result=CharacterDatabase.Query(
        "SELECT (SELECT COUNT(*) FROM naxx_challenge_semi_pending WHERE guid={}),"
        "(SELECT COUNT(*) FROM naxx_challenge_semi_pending_item WHERE guid={})",guid,guid);
    return result && result->GetRowCount()==1 && result->GetFieldCount()==2 &&
        !result->Fetch()[0].IsNull() && !result->Fetch()[1].IsNull() &&
        result->Fetch()[0].Get<uint64>()==0 && result->Fetch()[1].Get<uint64>()==0;
}

// Called ONLY from the existing creature-kill hook, after the native death
// state is established. Preserve all 19 slots, including empty ones.
bool CaptureSnapshotSemiPenalty(Player* player,ChallengeSnapshotCache& cache)
{
    using namespace NaxxChallenge;
    static_assert(EQUIPMENT_SLOT_END==19);
    if(cache.semiDeathHandled) return cache.semiPenalty.has_value();
    cache.semiDeathHandled=true; // Fail closed even if capture cannot finish.
    if(!player || !cache.loaded.run) return false;
    auto const& run=*cache.loaded.run;
    auto const life=run.lifecycle.find(SETTING_SEMI_HARDCORE);
    auto const* session=player->GetSession();
    auto const now=GameTime::GetGameTime().count();
    if(!session || session->GetPlayer()!=player || !player->GetGUID().IsPlayer() ||
        !player->GetGUID().GetCounter() || !session->GetAccountId() ||
        player->IsAlive() || !player->GetLevel() || now<=0 ||
        static_cast<uint64>(now)<run.activatedAt || !run.snapshot.Find(SETTING_SEMI_HARDCORE) ||
        run.snapshot.Find(SETTING_HARDCORE) || life==run.lifecycle.end() ||
        life->second!=StoredRuleState{RuleStatus::Active,0,std::nullopt})
        return false;
    PendingSnapshotSemiPenalty pending{player->GetGUID().GetCounter(),session->GetAccountId(),
        run,static_cast<uint64>(now),player->GetLevel(),player->GetMoney(),{},
        PendingSnapshotSemiPenalty::Phase::Captured,0};
    for(uint8 slot=0;slot<EQUIPMENT_SLOT_END;++slot)
    {
        auto const* item=player->GetItemByPos(INVENTORY_SLOT_BAG_0,slot);
        if(!item) continue;
        if(!item->IsEquipped() || item->GetOwnerGUID()!=player->GetGUID() ||
            item->GetBagSlot()!=INVENTORY_SLOT_BAG_0 || item->GetSlot()!=slot ||
            !item->GetGUID().GetCounter() || !item->GetEntry() || !item->GetCount())
            return false;
        auto const guid=item->GetGUID().GetCounter();
        for(uint8 previous=0;previous<slot;++previous)
            if(pending.worn[previous].item==guid) return false;
        pending.worn[slot]={guid,item->GetEntry(),item->GetCount()};
    }
    cache.semiPenalty.emplace(std::move(pending));
    return true;
}

#if defined(COSMIC_MANAGED_CHALLENGE_SEMI_INTENT_API_VERSION) && COSMIC_MANAGED_CHALLENGE_SEMI_INTENT_API_VERSION == 1 && defined(COSMIC_MANAGED_CHALLENGE_SEMI_EFFECT_API_VERSION) && COSMIC_MANAGED_CHALLENGE_SEMI_EFFECT_API_VERSION == 1
// Review only: native original event delivery and producer coverage must
// commission this owner continuation. Never register a timer or login replay.
[[maybe_unused]] void AdvanceSnapshotSemiPenaltyOnOwner(Player* player)
{
    using namespace NaxxChallenge;
    using Phase=PendingSnapshotSemiPenalty::Phase;
    using Submission=WorldSession::ManagedChallengeMailSubmission;
    using Result=WorldSession::ManagedChallengeSemiPenaltyResult;
    auto* cache=player?player->CustomData.Get<ChallengeSnapshotCache>(SnapshotCacheKey):nullptr;
    auto* session=player?player->GetSession():nullptr;
    if(!cache || !cache->semiPenalty || !cache->loaded.run || !session ||
        !session->IsAltProgressionOwnerCallback(player) || session->GetPlayer()!=player)
        return;
    auto& pending=*cache->semiPenalty;
    if(pending.phase==Phase::Held || pending.phase==Phase::Verified) return;
    auto hold=[&]{pending.phase=Phase::Held;};
    if(player->GetGUID().GetCounter()!=pending.guid || session->GetAccountId()!=pending.account ||
        player->IsAlive() || player->GetLevel()!=pending.deathLevel ||
        !RewardOperationPlan::SameRun(pending.original,cache->loaded))
    {hold();return;}
    if(pending.phase==Phase::Captured)
    {
        auto const* entry=pending.original.snapshot.Find(SETTING_SEMI_HARDCORE);
        if(!entry || !RewardOperationPlan::SameRun(pending.original,LoadRun(pending.guid)) ||
            player->GetMoney()!=pending.money || !session->IsAltProgressionOwnerCallback(player))
        {hold();return;}
        Acore::CharacterWriteOrdering::ChallengeSemiPenaltyRequest request;
        request.activated=pending.original.activatedAt;
        request.diedAt=pending.diedAt;
        request.schema=pending.original.snapshot.SchemaVersion();
        request.handler=entry->handlerVersion;
        request.xpBits=std::bit_cast<uint32>(entry->parameters.xpMultiplier);
        request.disableLevel=entry->parameters.disableLevel;
        request.itemRewardAmount=entry->parameters.itemRewardAmount;
        request.deathLevel=pending.deathLevel;
        request.money=pending.money;
        for(uint8 slot=0;slot<EQUIPMENT_SLOT_END;++slot)
        {
            auto const& original=pending.worn[slot];
            auto const* item=player->GetItemByPos(INVENTORY_SLOT_BAG_0,slot);
            if(original.item ?
                (!item || item->GetGUID().GetCounter()!=original.item ||
                    item->GetOwnerGUID()!=player->GetGUID() || item->GetEntry()!=original.entry ||
                    item->GetCount()!=original.count) : item!=nullptr)
            {hold();return;}
            request.worn[slot]={original.item,original.entry,original.count};
        }
        pending.phase=Phase::Held;
        auto const submitted=session->RequestManagedChallengeSemiIntent(request);
        pending.operation=submitted.operation;
        if(submitted.state==Submission::Pending && submitted.operation) pending.phase=Phase::Pending;
        return;
    }
    // Native driver alone stages and applies the inventory/gold effect on
    // the original ticket. No SQL, item destruction, gold mutation or
    // new operation here, including while its fresh release proof runs.
    auto const result=session->AdvanceManagedChallengeSemiPenalty(pending.operation);
    if(result==Result::Verified) pending.phase=Phase::Verified;
    else if(result!=Result::Pending) hold();
}
#endif

// No migration or overwrite of historical enabled/malformed/extended rows
// in the isolated enrollment path.
bool EmptyLegacySelection(Player* player)
{
    for (unsigned i = 0; i <= HARDCORE_DEAD; ++i)
        if (player->PeekPlayerSetting("mod-challenge-modes", i).value)
            return false;
    auto result = CharacterDatabase.Query(
        "SELECT s.guid,s.data FROM (SELECT {} AS guid) requested "
        "LEFT JOIN character_settings s ON s.guid=requested.guid "
        "AND s.source='mod-challenge-modes'", player->GetGUID().GetCounter());
    if (!result || result->GetRowCount() != 1)
        return false;
    auto const* f = result->Fetch();
    if (f[0].IsNull())
        return true;
    if (f[1].IsNull())
        return false;
    std::istringstream raw(f[1].Get<std::string>());
    std::string token;
    unsigned count = 0;
    while (raw >> token)
        if (token != "0" || ++count > HARDCORE_DEAD + 1)
            return false;
    return count != 0;
}

// Match character-creation authority, not an independent expansion unlock.
bool ChallengeEntryLevel(Player const* player)
{
    return player && player->GetLevel() ==
        (player->getClass() == CLASS_DEATH_KNIGHT ? 55 : 1);
}

bool ChallengeEntryAccountAllowed(Player* player)
{
    if (!player || !player->GetSession() || player->GetSession()->IsSocketClosed())
        return false; // No headless bot enrolment.
#if NAXX_CHALLENGE_PLAYERBOTS_AVAILABLE
    if (sPlayerbotAIConfig.IsInRandomAccountList(player->GetSession()->GetAccountId()))
        return false;
#endif
    auto const* race = sChrRacesStore.LookupEntry(player->getRace());
    auto const* cls = sChrClassesStore.LookupEntry(player->getClass());
    return race && cls && race->expansion <= player->GetSession()->Expansion() &&
        cls->expansion <= player->GetSession()->Expansion() &&
        sScriptMgr->CanAccountCreateCharacter(player->GetSession()->GetAccountId(),
            player->getRace(), player->getClass());
}

bool CanUseDevelopmentEnrollment(Player* player)
{
    // Staff-only isolated fixture; no headless bots or public activation.
    return snapshotSchemaState == SnapshotSchemaState::Ready && DevelopmentEnrollmentRequested() &&
        player && !GetSnapshotCache(player) &&
        sChallengeModes->enabled() && sWorld->getBoolConfig(CONFIG_PLAYER_SETTINGS_ENABLED) &&
        player->GetSession() && player->GetSession()->GetSecurity() >= SEC_GAMEMASTER &&
        !player->GetSession()->IsSocketClosed() && !player->GetSession()->IsLoggingOut() &&
        player->IsInWorld() && player->IsAlive() && !player->IsInCombat() &&
        !player->HasAtLoginFlag(AT_LOGIN_RENAME) && !player->HasAtLoginFlag(AT_LOGIN_CUSTOMIZE) &&
        !player->HasAtLoginFlag(AT_LOGIN_CHANGE_RACE) && !player->HasAtLoginFlag(AT_LOGIN_CHANGE_FACTION) &&
        !player->HasPendingTeleport() && ChallengeEntryLevel(player) &&
        ChallengeEntryAccountAllowed(player);
}

std::optional<NaxxChallenge::RunSnapshot> CaptureDevelopmentSelection(NaxxChallenge::RuleMask selected)
{
    auto snapshot = sChallengeModes->captureRunSnapshot(selected);
    if (!snapshot)
        return std::nullopt;
    NaxxChallenge::StoredRun fixture{*snapshot, 0, {}};
    if (!SupportedDevelopmentSnapshot(fixture))
        return std::nullopt;
    return snapshot;
}

// Stage 6 read-only staff fixture, never a publication or enrollment source.
// Separate from CaptureDevelopmentSelection: pricing is intentionally
// unavailable to the existing enrollment path.
std::optional<NaxxChallenge::RunSnapshot> CapturePrivateShrineSelection(
    NaxxChallenge::Builder::Selection const& choice,NaxxChallenge::Builder::Catalogue const& catalogue)
{
    using namespace NaxxChallenge;
    if(Builder::Inspect(choice,catalogue)!=Builder::Status::Candidate) return std::nullopt;
    auto const economy=Bit(SETTING_COST_OF_LIVING);
    if(!(choice.selected & economy)) return CaptureDevelopmentSelection(choice.selected);
    if(!sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentShrinePresetPreview",false))
        return std::nullopt;
    auto const remaining=choice.selected & ~economy;
    return ShrineSelection::WithPrivatePricing(choice,catalogue,
        remaining?CaptureDevelopmentSelection(remaining):std::nullopt);
}
std::optional<NaxxChallenge::ShrineSelection::PrivateCatalogueImage> BuildPrivateShrineCatalogueImage()
{
    using namespace NaxxChallenge;
    RuleMask enabled=0;
    for(auto const& rule:Rules)
        if(IsLegacyRule(rule.slot) && sChallengeModes->challengeEnabled(rule.slot))
            enabled|=Bit(rule.slot);
    bool const preset=sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentShrinePresetPreview",false);
    if(preset) enabled|=Bit(SETTING_COST_OF_LIVING);
    auto catalogue=ShrineSelection::PrivateCatalogue(
        sConfigMgr->GetOption<uint32>("ChallengeModes.DevelopmentShrineVersion",0),enabled,
        sConfigMgr->GetOption<std::string>("ChallengeModes.DevelopmentShrineMasks",""),preset,
        sConfigMgr->GetOption<std::string>("ChallengeModes.DevelopmentShrineRateOptions",""));
    if (!catalogue) return std::nullopt;
    // Capture once, then resolve preview/confirmation from the exact
    // observed image, not another independent read of reward settings.
    ShrineSelection::PrivateCatalogueImage image{*catalogue,{}};
    for(std::size_t i=0;i<catalogue->reviewedSelections.size();++i)
        if(catalogue->reviewedSelections[i])
        {
            Builder::Selection choice{catalogue->version,static_cast<RuleMask>(i),{}};
            if(choice.selected & Bit(SETTING_COST_OF_LIVING))
                choice.pricing=CostOfLiving::ApprovedPreset.quarters;
            auto snapshot=CapturePrivateShrineSelection(choice,*catalogue);
            if(!snapshot) return std::nullopt;
            image.templates.push_back(std::move(*snapshot));
        }
    if(!image.Valid()) return std::nullopt;
    return image;
}

std::optional<NaxxChallenge::ShrineSelection::PrivateCatalogueImage> CapturePrivateShrineCatalogue()
{
    using namespace NaxxChallenge;
    if (!sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentShrinePreview", false))
        return std::nullopt;
    auto candidate=BuildPrivateShrineCatalogueImage();
    if(!candidate) return std::nullopt;
    auto const& image=*candidate;
    // The persisted checkpoint is supplied independently by an operator.
    // Never write or self-approve the current image. Missing or mismatching
    // evidence refuses the private preview even on the first call after restart.
    auto const bytes=ShrineSelection::PrivateImageBytes(image);
    if(!bytes) return std::nullopt;
    auto const observed=ShrineSelection::PrivateDigestHex(Acore::Crypto::SHA256::GetDigestOf(*bytes));
    auto const checkpointVersion=sConfigMgr->GetOption<uint32>("ChallengeModes.DevelopmentShrineCheckpointVersion",0);
    auto const checkpointDigest=sConfigMgr->GetOption<std::string>("ChallengeModes.DevelopmentShrineCheckpointSHA256","");
    if(!ShrineSelection::MatchesPrivateCheckpoint(checkpointVersion,checkpointDigest,image,observed))
        return std::nullopt;
    // Additional process-local monotonic protection. Disabling the fixture
    // does not reset it. The mutex does not protect external config reloads.
    static std::mutex historyMutex;
    static ShrineSelection::PrivateHistoryGuard history;
    std::lock_guard<std::mutex> lock(historyMutex);
    if(!ShrineSelection::AcceptedPrivateHistory(history.Observe(image)))
        return std::nullopt;
    return candidate;
}

// Startup only, isolated operator-controlled log export, no character data.
// Deliberately does not pass through checkpoint acceptance or history update.
void ExportPrivateShrineCatalogueForReview()
{
    using namespace NaxxChallenge;
    if(!sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentShrineExport",false))
        return;
    if(sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentShrinePreview",false) ||
        !DevelopmentEnrollmentRequested() || snapshotSchemaState!=SnapshotSchemaState::Ready ||
        !sChallengeModes->enabled() || !sWorld->getBoolConfig(CONFIG_PLAYER_SETTINGS_ENABLED))
    {
        LOG_ERROR("mod-challenge-modes","Private Shrine catalogue export refused: isolated startup with preview disabled required");
        return;
    }
    auto image=BuildPrivateShrineCatalogueImage();
    if(image)
        if(auto bytes=ShrineSelection::PrivateImageBytes(*image))
            if(bytes->size()<=ShrineSelection::PrivateExportLimit)
            {
                auto digest=ShrineSelection::PrivateDigestHex(Acore::Crypto::SHA256::GetDigestOf(*bytes));
                if(auto lines=ShrineSelection::PrivateExportLines(image->catalogue.version,*bytes,digest))
                {
                    for(auto const& line:*lines)
                        LOG_INFO("mod-challenge-modes","{}",line);
                    return;
                }
            }
    LOG_ERROR("mod-challenge-modes","Private Shrine catalogue export refused: invalid or oversized review image");
}

// One private review per Player lifetime. Session pointer and map are
// checked independently of the value-only menu identity. No writer epoch.
constexpr char PrivateShrineKey[]="naxx_challenge_private_shrine";
struct PrivateShrineCache final : DataMap::Base
{
    NaxxChallenge::ShrineSelection::Session review;
    std::uint64_t request=0;
    NaxxChallenge::ShrineSelection::Context context{};
    WorldSession const* session=nullptr;
    uint32 map=0,instance=0;
    std::chrono::steady_clock::time_point expires{};
    void Clear() { review.Clear(); request=0; context={}; session=nullptr; }
};
void ClearPrivateShrine(Player* player)
{
    if(auto* cache=player?player->CustomData.Get<PrivateShrineCache>(PrivateShrineKey):nullptr)
        cache->Clear();
}
uint32 NextPrivateShrineMenu()
{
    // Never recycle a private menu ID during this process, including relog.
    static std::atomic<uint32> sequence{0};
    auto old=sequence.load();
    while(old<NaxxChallenge::ShrineSelection::PrivateMenuSequenceMax)
        if(sequence.compare_exchange_weak(old,old+1))
            return NaxxChallenge::ShrineSelection::PrivateMenuId(old+1);
    return 0;
}
bool CanReviewPrivateShrine(Player* player,GameObject* go)
{
    return player && go && go->IsInWorld() && player->PlayerTalkClass &&
        CanUseDevelopmentEnrollment(player) && !LegacyEnrollmentAvailable() &&
        player->IsWithinDistInMap(go,INTERACTION_DISTANCE) &&
        player->PlayerTalkClass->GetGossipMenu().GetSenderGUID()==go->GetGUID() &&
        sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentShrinePreview",false);
}

// Read-only reuse of the existing isolated manual enrollment checks.
// No admission or durable authority; the eventual writer must revalidate
// under exclusive ownership. No equipment/talent/group changes here.
NaxxChallenge::ShrineSelection::EntryCheck CheckIsolatedEntryState(
    Player* player,NaxxChallenge::RuleMask selected)
{
    using namespace NaxxChallenge;
    using namespace ShrineSelection;
    if(!player) return EntryCheck::PriorStateUnclear;
    if(auto group=CheckEntryGroup(selected,player->GetGroup()!=nullptr,
        !player->GetTalentMap().empty());group!=EntryCheck::Pass)
        return group;
    for(uint8 slot=0;slot<EQUIPMENT_SLOT_END;++slot)
    {
        Item const* item=player->GetItemByPos(INVENTORY_SLOT_BAG_0,slot);
        if(!item) continue;
        auto const* proto=item->GetTemplate();
        auto check=CheckEntryItem(selected,true,proto!=nullptr,
            proto && proto->HasSignature(),item->GetGuidValue(ITEM_FIELD_CREATOR)==player->GetGUID(),
            proto && proto->Quality<=ITEM_QUALITY_NORMAL);
        if(check!=EntryCheck::Pass) return check;
    }
    auto const guid=player->GetGUID().GetCounter();
    auto const marker=HasSnapshotMarker(guid);
    // Preserve the original short circuit; do not interpret a failed read
    // or an existing run/marker as fresh enrollment eligibility.
    return CheckEntryHistory(marker,marker && !*marker &&
        LoadRun(guid).state==LoadState::Absent &&
        ReadPaymentFence(guid)==PaymentFenceState::Clear);
}

char const* PrivateEntryRefusal(NaxxChallenge::ShrineSelection::EntryCheck check)
{
    using NaxxChallenge::ShrineSelection::EntryCheck;
    switch(check)
    {
        case EntryCheck::GroupOrTalents: return "Private Shrine review refused: Iron Man requires no group or allocated talents.";
        case EntryCheck::UnknownItem: return "Private Shrine review refused: equipped item data unavailable.";
        case EntryCheck::NotSelfCrafted: return "Private Shrine review refused: equipped item does not meet the self-crafted rule.";
        case EntryCheck::Quality: return "Private Shrine review refused: equipped item exceeds the allowed quality.";
        case EntryCheck::PriorStateUnclear: return "Private Shrine review refused: previous challenge or payment state is not verified clear.";
        case EntryCheck::Pass: break;
    }
    return "Private Shrine review refused.";
}

class ChallengePrivateShrineConfirmationScript final : public PlayerScript
{
public:
    ChallengePrivateShrineConfirmationScript() : PlayerScript("ChallengePrivateShrineConfirmationScript",
        {PLAYERHOOK_CAN_CONTINUE_GOSSIP_SELECTION}) {}
    bool OnPlayerCanContinueGossipSelection(Player* player,ObjectGuid const& sender,uint32 menuId,
        uint32 option,bool extra) override
    {
        using namespace NaxxChallenge;
        using namespace ShrineSelection;
        auto* cache=player?player->CustomData.Get<PrivateShrineCache>(PrivateShrineKey):nullptr;
        // Reserved stale options never fall through on a character that
        // has used this private fixture. Unrelated menu namespaces untouched.
        if(!cache || !IsPrivateSelection(menuId,option)) return true;
        if(!cache->request || cache->context.menu!=menuId) return false;
        auto const context=cache->context;
        auto const request=cache->request;
        auto* talk=player->PlayerTalkClass;
        bool const currentMenu=talk && talk->GetGossipMenu().GetMenuId()==menuId &&
            talk->GetGossipMenu().GetSenderGUID()==sender;
        auto const* item=currentMenu?talk->GetGossipMenu().GetItem(option):nullptr;
        auto* go=player->IsInWorld() && sender.IsGameObject()?player->GetMap()->GetGameObject(sender):nullptr;
        bool const valid=option==PrivateConfirmOption && !extra && item && !item->IsCoded && !item->BoxMoney &&
            cache->session==player->GetSession() && cache->map==player->GetMapId() &&
            cache->instance==player->GetInstanceId() && sender.GetRawValue()==context.npc &&
            player->GetGUID().GetCounter()==context.guid && player->GetSession() &&
            player->GetSession()->GetAccountId()==context.account &&
            std::chrono::steady_clock::now()<cache->expires && CanReviewPrivateShrine(player,go);
        std::optional<RunSnapshot> confirmed;
        if(valid && EmptyLegacySelection(player) && CanReviewPrivateShrine(player,go))
        {
            auto const* preview=cache->review.Preview(request,context);
            auto catalogue=CapturePrivateShrineCatalogue();
            if(preview && catalogue)
            {
                auto decoded=Builder::Code::Decode(preview->canonicalCode,catalogue->catalogue);
                if(decoded.selection)
                    if(auto snapshot=catalogue->Resolve(*decoded.selection))
                        if(CheckIsolatedEntryState(player,snapshot->Selected())==EntryCheck::Pass &&
                            CanReviewPrivateShrine(player,go))
                            confirmed=cache->review.Confirm(request,context,catalogue->catalogue,*snapshot);
            }
        }
        cache->Clear();
        if(currentMenu)
        {
            talk->SendCloseGossip();
            talk->ClearMenus();
        }
        if(confirmed)
            ChatHandler(player->GetSession()).SendSysMessage("Private Shrine preview confirmed. No challenge was activated or saved.");
        else if(currentMenu)
            ChatHandler(player->GetSession()).SendSysMessage("Private Shrine preview closed. No challenge was activated.");
        return false;
    }
};

void ConfirmDevelopmentEnrollment(Player* player, NaxxChallenge::RuleMask /*selected*/)
{
    // Temporary convergence hold. The original isolated implementation
    // is preserved at b4a008995418c9d6ba437699b74c05f3e2020aef.
    // Replace this refusal only with actual protected enrollment and
    // acknowledged owner-bound reconciliation. Never enable the old
    // independent transaction merely because the native APIs compile.
    if (player && player->GetSession())
        ChatHandler(player->GetSession()).SendSysMessage("Protected challenge enrollment is unavailable during shared-core integration.");
}

}

ChallengeModes* ChallengeModes::instance()
{
    static ChallengeModes instance;
    return &instance;
}

bool ChallengeModes::challengeEnabledForPlayer(ChallengeModeSettings setting, Player* player) const
{
    if (GetSnapshotCache(player))
        return GetActiveSnapshotParameters(player, setting) != nullptr;

    if (!player || !enabled() || !challengeEnabled(setting))
    {
        return false;
    }
    return player->PeekPlayerSetting("mod-challenge-modes", setting).value;
}

bool ChallengeModes::challengeEnabled(ChallengeModeSettings setting) const
{
    auto const* rule = NaxxChallenge::FindRule(setting);
    if (!rule || !NaxxChallenge::IsLegacyRule(setting))
        return false; // Cost of Living enrollment remains disabled until all pricing paths are wired.

    // Retain the original configuration fields and keys.
    static constexpr std::array<bool ChallengeModes::*, NaxxChallenge::LegacyRuleCount> enabledFields{{
        &ChallengeModes::hardcoreEnable, &ChallengeModes::semiHardcoreEnable,
        &ChallengeModes::selfCraftedEnable, &ChallengeModes::itemQualityLevelEnable,
        &ChallengeModes::slowXpGainEnable, &ChallengeModes::verySlowXpGainEnable,
        &ChallengeModes::questXpOnlyEnable, &ChallengeModes::ironManEnable
    }};
    return this->*enabledFields[static_cast<std::size_t>(rule->slot)];
}

uint32 ChallengeModes::getDisableLevel(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return hardcoreDisableLevel;
        case SETTING_SEMI_HARDCORE:
            return semiHardcoreDisableLevel;
        case SETTING_SELF_CRAFTED:
            return selfCraftedDisableLevel;
        case SETTING_ITEM_QUALITY_LEVEL:
            return itemQualityLevelDisableLevel;
        case SETTING_SLOW_XP_GAIN:
            return slowXpGainDisableLevel;
        case SETTING_VERY_SLOW_XP_GAIN:
            return verySlowXpGainDisableLevel;
        case SETTING_QUEST_XP_ONLY:
            return questXpOnlyDisableLevel;
        case SETTING_IRON_MAN:
            return ironManDisableLevel;
        case SETTING_COST_OF_LIVING: // Snapshot-only pricing; no legacy configuration.
        case HARDCORE_DEAD:
            break;
    }
    return 0;
}

float ChallengeModes::getXpBonusForChallenge(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return hardcoreXpBonus;
        case SETTING_SEMI_HARDCORE:
            return semiHardcoreXpBonus;
        case SETTING_SELF_CRAFTED:
            return selfCraftedXpBonus;
        case SETTING_ITEM_QUALITY_LEVEL:
            return itemQualityLevelXpBonus;
        case SETTING_SLOW_XP_GAIN:
            return slowXpGainBonus;
        case SETTING_VERY_SLOW_XP_GAIN:
            return verySlowXpGainBonus;
        case SETTING_QUEST_XP_ONLY:
            return questXpOnlyXpBonus;
        case SETTING_IRON_MAN:
            return ironManXpBonus;
        case SETTING_COST_OF_LIVING: // Snapshot-only pricing; no legacy configuration.
        case HARDCORE_DEAD:
            break;
    }
    return 1;
}

const std::unordered_map<uint8, uint32> *ChallengeModes::getTitleMapForChallenge(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return &hardcoreTitleRewards;
        case SETTING_SEMI_HARDCORE:
            return &semiHardcoreTitleRewards;
        case SETTING_SELF_CRAFTED:
            return &selfCraftedTitleRewards;
        case SETTING_ITEM_QUALITY_LEVEL:
            return &itemQualityLevelTitleRewards;
        case SETTING_SLOW_XP_GAIN:
            return &slowXpGainTitleRewards;
        case SETTING_VERY_SLOW_XP_GAIN:
            return &verySlowXpGainTitleRewards;
        case SETTING_QUEST_XP_ONLY:
            return &questXpOnlyTitleRewards;
        case SETTING_IRON_MAN:
            return &ironManTitleRewards;
        case SETTING_COST_OF_LIVING: // Snapshot-only pricing; no legacy configuration.
        case HARDCORE_DEAD:
            break;
    }
    return {};
}

const std::unordered_map<uint8, uint32> *ChallengeModes::getTalentMapForChallenge(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return &hardcoreTalentRewards;
        case SETTING_SEMI_HARDCORE:
            return &semiHardcoreTalentRewards;
        case SETTING_SELF_CRAFTED:
            return &selfCraftedTalentRewards;
        case SETTING_ITEM_QUALITY_LEVEL:
            return &itemQualityLevelTalentRewards;
        case SETTING_SLOW_XP_GAIN:
            return &slowXpGainTalentRewards;
        case SETTING_VERY_SLOW_XP_GAIN:
            return &verySlowXpGainTalentRewards;
        case SETTING_QUEST_XP_ONLY:
            return &questXpOnlyTalentRewards;
        case SETTING_IRON_MAN:
            return &ironManTalentRewards;
        case SETTING_COST_OF_LIVING: // Snapshot-only pricing; no legacy configuration.
        case HARDCORE_DEAD:
            break;
    }
    return {};
}

const std::unordered_map<uint8, uint32> *ChallengeModes::getItemMapForChallenge(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return &hardcoreItemRewards;
        case SETTING_SEMI_HARDCORE:
            return &semiHardcoreItemRewards;
        case SETTING_SELF_CRAFTED:
            return &selfCraftedItemRewards;
        case SETTING_ITEM_QUALITY_LEVEL:
            return &itemQualityLevelItemRewards;
        case SETTING_SLOW_XP_GAIN:
            return &slowXpGainItemRewards;
        case SETTING_VERY_SLOW_XP_GAIN:
            return &verySlowXpGainItemRewards;
        case SETTING_QUEST_XP_ONLY:
            return &questXpOnlyItemRewards;
        case SETTING_IRON_MAN:
            return &ironManItemRewards;
        case SETTING_COST_OF_LIVING: // Snapshot-only pricing; no legacy configuration.
        case HARDCORE_DEAD:
            break;
    }
    return {};
}

uint32 ChallengeModes::getItemRewardAmount(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return hardcoreItemRewardAmount;
        case SETTING_SEMI_HARDCORE:
            return semiHardcoreItemRewardAmount;
        case SETTING_SELF_CRAFTED:
            return selfCraftedItemRewardAmount;
        case SETTING_ITEM_QUALITY_LEVEL:
            return itemQualityLevelItemRewardAmount;
        case SETTING_SLOW_XP_GAIN:
            return slowXpGainItemRewardAmount;
        case SETTING_VERY_SLOW_XP_GAIN:
            return verySlowXpGainItemRewardAmount;
        case SETTING_QUEST_XP_ONLY:
            return questXpOnlyItemRewardAmount;
        case SETTING_IRON_MAN:
            return ironManItemRewardAmount;
        case SETTING_COST_OF_LIVING: // Snapshot-only pricing; no legacy configuration.
        case HARDCORE_DEAD:
            break;
    }
    return 0;
}

const std::unordered_map<uint8, uint32> *ChallengeModes::getAchievementMapForChallenge(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return &hardcoreAchievementReward;
        case SETTING_SEMI_HARDCORE:
            return &semiHardcoreAchievementReward;
        case SETTING_SELF_CRAFTED:
            return &selfCraftedAchievementReward;
        case SETTING_ITEM_QUALITY_LEVEL:
            return &itemQualityLevelAchievementReward;
        case SETTING_SLOW_XP_GAIN:
            return &slowXpGainAchievementReward;
        case SETTING_VERY_SLOW_XP_GAIN:
            return &verySlowXpGainAchievementReward;
        case SETTING_QUEST_XP_ONLY:
            return &questXpOnlyAchievementReward;
        case SETTING_IRON_MAN:
            return &ironManAchievementReward;
        case SETTING_COST_OF_LIVING: // Snapshot-only pricing; no legacy configuration.
        case HARDCORE_DEAD:
            break;
    }
    return {};
}

std::optional<NaxxChallenge::RunSnapshot> ChallengeModes::captureRunSnapshot(NaxxChallenge::RuleMask selected) const
{
    using namespace NaxxChallenge;
    if (!enabled() || !selected || (selected & ~RuleMask{255}))
        return std::nullopt;

    std::vector<RuleSnapshot> entries;
    for (auto const& rule : Rules)
    {
        if (!(selected & Bit(rule.slot)))
            continue;
        if (!challengeEnabled(rule.slot))
            return std::nullopt;

        RuleParameters parameters;
        parameters.xpMultiplier = getXpBonusForChallenge(rule.slot);
        parameters.disableLevel = getDisableLevel(rule.slot);
        parameters.itemRewardAmount = getItemRewardAmount(rule.slot);
        auto copy = [](auto const* source, MilestoneMap& target)
        {
            if (source)
                target.insert(source->begin(), source->end());
        };
        copy(getTitleMapForChallenge(rule.slot), parameters.titles);
        copy(getTalentMapForChallenge(rule.slot), parameters.talents);
        copy(getItemMapForChallenge(rule.slot), parameters.items);
        copy(getAchievementMapForChallenge(rule.slot), parameters.achievements);
        entries.push_back({rule.slot, rule.handlerVersion, std::move(parameters)});
    }
    return RunSnapshot::Create(std::move(entries));
}

// Development-only limited snapshot enforcement. Do not enable on a live realm:
// enrollment, lifecycle and rewards are not wired yet.
// Check presence before touching supplemental tables (missing-table errors in
// the pinned core are fatal). This switch is latched at world startup.
namespace
{
class ChallengeSnapshotLoginScript final : public PlayerScript
{
public:
    ChallengeSnapshotLoginScript() : PlayerScript("ChallengeSnapshotLoginScript") {}

    bool OnPlayerCanLoadPersistentState(Player* player, uint32 savedHealth, uint32 savedFlags) override
    {
        auto const guid = player->GetGUID().GetCounter();
        auto marker = HasSnapshotMarker(guid);
        // Partial/unknown schema is unsafe even for unmarked characters.
        if (!marker || snapshotSchemaState == SnapshotSchemaState::Unsafe ||
            snapshotSchemaState == SnapshotSchemaState::Unchecked ||
            (snapshotSchemaState == SnapshotSchemaState::Absent && *marker))
        {
            LOG_ERROR("mod-challenge-modes", "Challenge persistence unavailable for character {}", guid);
            return false;
        }
        if (snapshotSchemaState == SnapshotSchemaState::Absent)
            return true;

        // Read and validate before any automatic map/login resurrection.
        auto result = NaxxChallenge::LoadRun(guid);
        if (result.state == NaxxChallenge::LoadState::Absent && !*marker)
        {
            // An absent run does not make an outstanding local payment
            // safe to ignore. This read is a refusal gate, not ownership.
            if (NaxxChallenge::ReadPaymentFence(guid) == NaxxChallenge::PaymentFenceState::Clear)
                return true;
            LOG_ERROR("mod-challenge-modes", "Challenge payment state requires protected reconciliation for {}", guid);
            return false;
        }
        if (result.state != NaxxChallenge::LoadState::Loaded || !result.run ||
            !SupportedDevelopmentSnapshot(*result.run))
        {
            LOG_ERROR("mod-challenge-modes", "Development snapshot cannot be enforced for character {}", guid);
            return false;
        }

        auto const hc = result.run->lifecycle.find(SETTING_HARDCORE);
        if (hc != result.run->lifecycle.end())
        {
            bool const savedDead = !savedHealth || (savedFlags & PLAYER_FLAGS_GHOST);
            if ((hc->second.status == NaxxChallenge::RuleStatus::Active && savedDead) ||
                (hc->second.status == NaxxChallenge::RuleStatus::Failed && !savedDead))
            {
                LOG_ERROR("mod-challenge-modes", "Hardcore saved death-state mismatch for {}; manual reconciliation required", guid);
                return false; // Never infer a missing death level or fabricate a corpse.
            }
        }

        // No marker creation during load. A protected migration/enrollment
        // must establish the exact durable marker before admission.
        if (!*marker)
        {
            LOG_ERROR("mod-challenge-modes", "Challenge snapshot marker requires protected reconciliation for {}", guid);
            return false;
        }

        // The native predicate observes the exact consumed managed holder
        // during LoadFromDB; an ordinary or direct login cannot supply it.
        // It is not permission to execute later reward/mirror callbacks.
        auto const* session = player->GetSession();
        if (!session || !session->HasManagedPersistentAdmissionOwner(player))
        {
            LOG_ERROR("mod-challenge-modes", "Challenge snapshot requires protected owner admission for {}", guid);
            return false;
        }

        // Even a matched native owner does not yet attest producer coverage,
        // stable schema or protected reward reconciliation. Keep this temporary
        // development hold until those boundaries exist. No cache hydration,
        // automatic resurrection, marker or reward write is authorized here.
        LOG_ERROR("mod-challenge-modes", "Challenge snapshot requires protected reconciliation before admission for {}", guid);
        return false;
    }

    void OnPlayerLoadFromDB(Player* player) override
    {
        // The early read-only admission hook currently holds enrolled runs
        // until native owner integration is available. If an unexpected cache
        // reaches this callback, fail closed, rather than issuing the former
        // direct entitlement/completion writes on an unverified owner.
        // Existing reconciliation helpers are retained for protected routing.
        auto const* cache = GetSnapshotCache(player);
        if (cache && cache->loaded.run)
            player->RejectLoadFromDB();
    }

    bool OnPlayerFinalTrainerPrice(Player const* player, Creature const* trainer, uint32 trainerType,
        uint32 spellId, int32& cost) override
    {
        using namespace NaxxChallenge::CostOfLiving;
        auto const* params = GetActiveSnapshotParameters(player, SETTING_COST_OF_LIVING);
        if (!params)
            return true; // Ordinary and existing Stage 2 participants are unchanged.
        if (!params->costOfLiving || cost < 0)
            return false;
        if (!cost)
            return true;
        // Existing approved fixed-price Tauren cultural rite, not generic
        // class/riding training. Preserve the Naxxramas Core offer contract.
        if (spellId == 90068 && trainer && trainer->GetEntry() == 3690)
            return true;

        TrainerKind kind = TrainerKind::Unknown;
        switch (static_cast<Trainer::Type>(trainerType))
        {
            case Trainer::Type::Class: kind = TrainerKind::Class; break;
            case Trainer::Type::Mount: kind = TrainerKind::Mount; break;
            case Trainer::Type::Tradeskill: kind = TrainerKind::Tradeskill; break;
            case Trainer::Type::Pet: kind = TrainerKind::Pet; break;
        }

        // Only a reviewed exact NPC + spell match can override automatic
        // category selection. It cannot bypass the existing offer/learn gates.
        // Pet trainers and the fixed rite remain outside override authority.
        if (trainer && kind != TrainerKind::Pet && kind != TrainerKind::Unknown)
            if (auto const category = params->costOfLiving->FindOverride(OfferKind::Trainer, trainer->GetEntry(), spellId))
            {
                if (!sSpellMgr->GetSpellInfo(spellId))
                    return false;
                auto const price = EffectiveCopper(&*params->costOfLiving, *category, static_cast<uint32>(cost),
                    std::min<uint32>(MAX_MONEY_AMOUNT, std::numeric_limits<int32>::max()));
                if (!price)
                    return false;
                cost = static_cast<int32>(*price);
                return true;
            }

        bool riding = false;
        bool profession = false;
        // Inspect the actual taught spell and learn-spell wrappers. Bound
        // recursion; reject missing/cyclic/unsupported wrapper graphs.
        std::vector<uint32> path;
        auto inspect = [&](auto&& self, uint32 id) -> bool
        {
            if (path.size() >= 4 || std::find(path.begin(), path.end(), id) != path.end())
                return false;
            auto const* spell = sSpellMgr->GetSpellInfo(id);
            if (!spell)
                return false;
            path.push_back(id);
            auto const bounds = sSpellMgr->GetSkillLineAbilityMapBounds(id);
            for (auto it = bounds.first; it != bounds.second; ++it)
                if (it->second && IsProfessionSkill(it->second->SkillLine))
                    profession = true;
            for (auto const& effect : spell->GetEffects())
            {
                if (effect.IsEffect(SPELL_EFFECT_SKILL))
                {
                    riding |= effect.MiscValue == SKILL_RIDING;
                    profession |= IsProfessionSkill(static_cast<uint32>(effect.MiscValue));
                }
                else if (effect.IsEffect(SPELL_EFFECT_LEARN_SPELL) &&
                    !self(self, effect.TriggerSpell))
                    return false;
            }
            path.pop_back();
            return true;
        };
        if (!inspect(inspect, spellId))
            return false;
        auto const category = ClassifyTrainer(kind, riding, profession);
        if (!category.valid)
            return false;
        if (!category.category)
            return true;
        auto const price = EffectiveCopper(&*params->costOfLiving, *category.category,
            static_cast<uint32>(cost), std::min<uint32>(MAX_MONEY_AMOUNT, std::numeric_limits<int32>::max()));
        if (!price)
            return false;
        cost = static_cast<int32>(*price);
        return true;
    }

    bool OnPlayerFinalVendorPrice(Player const* player, Creature const* vendor,
        ItemTemplate const* item, uint32 /*extendedCost*/, uint32& bundlePrice, bool& useBundlePrice) override
    {
        using namespace NaxxChallenge::CostOfLiving;
        auto const* params = GetActiveSnapshotParameters(player, SETTING_COST_OF_LIVING);
        if (!params)
            return true;
        if (!params->costOfLiving || !item)
            return false;
        if (!bundlePrice)
            return true; // No copper charge; preserve other currencies.
        // Approved: adjust only the positive copper component. The core
        // retains all extended-currency requirements and deductions.

        if (vendor)
            if (auto const category = params->costOfLiving->FindOverride(OfferKind::Vendor, vendor->GetEntry(), item->ItemId))
            {
                auto const price = EffectiveCopper(&*params->costOfLiving, *category, bundlePrice,
                    std::min<uint32>(MAX_MONEY_AMOUNT, std::numeric_limits<int32>::max()));
                if (!price)
                    return false;
                bundlePrice = *price;
                useBundlePrice = true;
                return true;
            }

        bool const mountTag = item->Class == ITEM_CLASS_MISC && item->SubClass == ITEM_SUBCLASS_JUNK_MOUNT;
        bool verifiedMount = false;
        bool unresolved = false;
        std::vector<uint32> path;
        auto inspect = [&](auto&& self, uint32 id, bool taught) -> bool
        {
            if (path.size() >= 4 || std::find(path.begin(), path.end(), id) != path.end())
                return false;
            auto const* spell = sSpellMgr->GetSpellInfo(id);
            if (!spell)
                return false;
            path.push_back(id);
            // Direct-use mount effects only count for a mount-tagged item;
            // an unrelated temporary mount effect is not a learned mount.
            if ((taught || mountTag) && spell->HasAura(SPELL_AURA_MOUNTED))
                verifiedMount = true;
            for (auto const& effect : spell->GetEffects())
                if (effect.IsEffect(SPELL_EFFECT_LEARN_SPELL) && !self(self, effect.TriggerSpell, true))
                    return false;
            path.pop_back();
            return true;
        };
        // Match ObjectMgr's special item-learning format: spell slot 0
        // is the generic learner; slot 1 supplies the actual taught spell.
        // The generic spell itself has no item-specific mount evidence.
        bool const genericLearner = item->Spells[0].SpellId == 483 || item->Spells[0].SpellId == 55884;
        if (genericLearner)
        {
            auto const& taught = item->Spells[1];
            unresolved = item->Spells[0].SpellTrigger != ITEM_SPELLTRIGGER_ON_USE ||
                taught.SpellTrigger != ITEM_SPELLTRIGGER_LEARN_SPELL_ID || taught.SpellId <= 0 ||
                taught.SpellId == 483 || taught.SpellId == 55884 ||
                !inspect(inspect, static_cast<uint32>(taught.SpellId), true);
            for (std::size_t i = 2; i < MAX_ITEM_PROTO_SPELLS; ++i)
                unresolved |= item->Spells[i].SpellId != 0;
        }
        else
        {
            for (auto const& spell : item->Spells)
            {
                bool const used = spell.SpellTrigger == ITEM_SPELLTRIGGER_ON_USE ||
                    spell.SpellTrigger == ITEM_SPELLTRIGGER_ON_NO_DELAY_USE;
                if (spell.SpellTrigger == ITEM_SPELLTRIGGER_LEARN_SPELL_ID)
                {
                    unresolved = true;
                    break;
                }
                if (!used || !spell.SpellId || spell.SpellId == -1)
                    continue; // Core permits the ordinary -1 placeholder.
                if (spell.SpellId < 0 || !inspect(inspect, static_cast<uint32>(spell.SpellId), false))
                {
                    unresolved = true;
                    break;
                }
            }
        }
        auto const category = ClassifyVendor(mountTag, verifiedMount, unresolved);
        if (!category)
            return false;
        auto const price = EffectiveCopper(&*params->costOfLiving, *category, bundlePrice,
            std::min<uint32>(MAX_MONEY_AMOUNT, std::numeric_limits<int32>::max()));
        if (!price)
            return false;
        bundlePrice = *price;
        useBundlePrice = true; // Approved quote-times-quantity; no enrollment yet.
        return true;
    }

    bool OnPlayerFinalTaxiFares(Player const* player, Creature const* flightmaster,
        std::vector<uint32>& legCosts, bool& useQuotedFares) override
    {
        using namespace NaxxChallenge::CostOfLiving;
        auto const* params = GetActiveSnapshotParameters(player, SETTING_COST_OF_LIVING);
        if (!params)
            return true;
        if (!flightmaster || !params->costOfLiving)
            return false;
        auto quote = QuoteFlightRoute(*params->costOfLiving, legCosts,
            std::min<uint32>(MAX_MONEY_AMOUNT, std::numeric_limits<int32>::max()));
        if (!quote)
            return false;
        legCosts = std::move(*quote);
        useQuotedFares = true;
        return true;
    }

    bool OnPlayerCanUseRepairFunding(Player const* player, bool guildBank) override
    {
        using namespace NaxxChallenge::CostOfLiving;
        auto const* params = GetActiveSnapshotParameters(player, SETTING_COST_OF_LIVING);
        if (!params)
            return true;
        return params->costOfLiving && RepairFundingAllowed(&*params->costOfLiving, guildBank);
    }

    bool OnPlayerFinalRepairPrice(Player const* player, Item const* item, bool guildBank, uint32& copper) override
    {
        using namespace NaxxChallenge::UnbrokenSoul;
        auto const* params = GetActiveSnapshotParameters(player, SETTING_COST_OF_LIVING);
        constexpr uint32 cap = std::min<uint32>(MAX_MONEY_AMOUNT, std::numeric_limits<int32>::max());
        auto const nativeCopper = copper;
        if (params)
        {
            if (!item || !params->costOfLiving)
                return false;
            // Neutral tier is exactly the existing Cost of Living quote.
            // There is deliberately no earned-tier selection at this boundary.
            auto const quote = QuoteRepair(Tier::None, &*params->costOfLiving, guildBank, copper, cap);
            if (!quote)
                return false;
            copper = *quote;
        }
#if defined(NAXX_CHALLENGE_LEVEL_OBSERVATION) && NAXX_CHALLENGE_LEVEL_OBSERVATION == 1
        // Explicit disposable staff-only shadow comparison. No price mutation
        // from hypothetical tiers, no ledger queries, no synthetic entitlement.
        if (player && item && DevelopmentEnrollmentRequested() &&
            snapshotSchemaState == SnapshotSchemaState::Ready &&
            sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentBoonRepairDiagnostic", false) &&
            player->GetSession() && player->GetSession()->GetSecurity() >= SEC_GAMEMASTER &&
            !player->GetSession()->IsSocketClosed() && !player->GetSession()->IsLoggingOut() &&
            player->IsInWorld())
        {
            bool allowed = true;
#if NAXX_CHALLENGE_PLAYERBOTS_AVAILABLE
            allowed = !sPlayerbotAIConfig.IsInRandomAccountList(player->GetSession()->GetAccountId());
#endif
            auto const* cache = GetSnapshotCache(player);
            if (allowed && cache && cache->loaded.run &&
                cache->loaded.run->lifecycle.contains(SETTING_HARDCORE))
            {
                auto const quotes = InspectRepairQuotes(params ? &*params->costOfLiving : nullptr,
                    guildBank,nativeCopper,copper,cap);
                if (quotes)
                    LOG_INFO("mod-challenge-modes", "Isolated boon repair shadow: base={} current={} tier60={} tier70={} tier80={} (not charged)",
                        nativeCopper,copper,(*quotes)[0],(*quotes)[1],(*quotes)[2]);
                else
                    LOG_INFO("mod-challenge-modes", "Isolated boon repair shadow: baseline refused (not charged)");
            }
        }
#else
        (void)nativeCopper;
#endif
        return true;
    }

    void OnPlayerAfterXPModifier(Player* player, std::string const& modifier,
        uint32 before, uint32& amount) override
    {
        auto const* cache = GetSnapshotCache(player);
        if (!cache || !cache->loaded.run || modifier != "IndividualXP")
            return;
        NaxxChallenge::RuleMask active = 0;
        for (auto const& [slot, lifecycle] : cache->loaded.run->lifecycle)
            if (lifecycle.status == NaxxChallenge::RuleStatus::Active)
                active |= NaxxChallenge::Bit(slot);
        amount = NaxxChallenge::GuardPersonalXP(active, modifier, before, amount);
    }

    void OnPlayerFinalXP(Player* player, uint32 /*baseAmount*/, uint32& amount, Unit* /*victim*/, uint8 xpSource) override
    {
        auto const* cache = GetSnapshotCache(player);
        if (!cache || !cache->loaded.run || !amount)
            return;
        auto const& run = *cache->loaded.run;
        NaxxChallenge::RuleMask active = 0;
        for (auto const& [slot, lifecycle] : run.lifecycle)
            if (lifecycle.status == NaxxChallenge::RuleStatus::Active)
                active |= NaxxChallenge::Bit(slot);
        bool const quest = xpSource == XPSOURCE_QUEST || xpSource == XPSOURCE_QUEST_DF;
        if ((active & NaxxChallenge::Bit(SETTING_QUEST_XP_ONLY)) && !quest && xpSource == XPSOURCE_KILL)
        {
            // Existing KillRewarder sees zero below, so award the pet once.
            // If IP already zeroed XP and handled pet XP, this hook is not called.
            if (Pet* pet = player->GetPet())
                pet->GivePetXP(player->GetGroup() ? amount / 2 : amount);
        }
        amount = NaxxChallenge::FinalChallengeXP(run.snapshot, active, amount, quest);
    }

    void OnPlayerCalculateTalentsPoints(Player const* player, uint32& points) override
    {
        if (auto const* cache = GetSnapshotCache(player))
            points += cache->claimedTalents;
    }

    void OnPlayerLogin(Player* player) override
    {
        // Legacy settings load after the snapshot load hook. Repair only the
        // enrolled character's compatibility mirror once that cache is ready.
        auto* cache = player->CustomData.Get<ChallengeSnapshotCache>(SnapshotCacheKey);
        if (cache && cache->loaded.run)
        {
            if (cache->loaded.run->snapshot.Find(SETTING_SEMI_HARDCORE) &&
                !NoUnresolvedSemiPenaltyRows(player))
            {
                player->GetSession()->KickPlayer("Semi-Hardcore penalty requires reconciliation");
                return;
            }
            // Retain the login reward trigger; actual owner driver must
            // sequence claims, mail and completion, not bool success here.
            if (!CaptureSnapshotRewardWork(player,*cache,0,true))
                player->GetSession()->KickPlayer("Challenge reward work requires reconciliation");
        }
    }
};
}

class ChallengeModes_WorldScript : public WorldScript
{
public:
    ChallengeModes_WorldScript()
        : WorldScript("ChallengeModes_WorldScript")
    {}

    void OnBeforeConfigLoad(bool /*reload*/) override
    {
        LoadConfig();
    }

    void OnStartup() override
    {
#if defined(NAXX_CHALLENGE_RECOVERY_PREVIEW) && NAXX_CHALLENGE_RECOVERY_PREVIEW == 1
        // Read-only inspection after the native spell stores and script bindings
        // have loaded. Explicit opt-in; not a grant, authorization or startup gate.
        bool const inspectTarnished = sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentTarnishedSoulDiagnostic", false);
        bool const inspectUnbroken = sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentUnbrokenSoulDiagnostic", false);
        for (uint32 id : {90070u,90071u,90072u,90073u})
        {
            bool const tarnished = id == 90070;
            if (tarnished ? !inspectTarnished : !inspectUnbroken)
                continue;
            uint32 const icon = tarnished ? 3139u : 3273u + (id - 90071u);
            auto const* spell = sSpellMgr->GetSpellInfo(id);
            if (!spell)
                LOG_INFO("mod-challenge-modes", "Isolated Soul SpellInfo: candidate {} missing (not granted)", id);
            else
            {
                bool const shape = NaxxChallenge::HardcoreRecovery::HasExpectedSoulShape(id, tarnished);
                bool const exactFlags = spell->Attributes == (tarnished ? 0x84000000u : 0x80000000u) &&
                    spell->AttributesEx3 == 0x00100000u && !spell->AttributesEx &&
                    !spell->AttributesEx2 && !spell->AttributesEx4 &&
                    !spell->AttributesEx5 && !spell->AttributesEx6 && !spell->AttributesEx7;
                bool const dependencies = spell->CastTimeEntry && spell->CastTimeEntry->ID == 1 &&
                    spell->CastTimeEntry->CastTime == 0 &&
                    spell->RangeEntry && spell->RangeEntry->ID == 1 && !spell->RangeEntry->Flags &&
                    spell->RangeEntry->RangeMin[0] == 0.0f && spell->RangeEntry->RangeMin[1] == 0.0f &&
                    spell->RangeEntry->RangeMax[0] == 0.0f && spell->RangeEntry->RangeMax[1] == 0.0f &&
                    spell->DurationEntry && spell->DurationEntry->ID == 21 &&
                    spell->SpellIconID == icon && !spell->ActiveIconID;
                bool const costAndVisual = spell->StackAmount == 1 &&
                    !spell->RecoveryTime && !spell->CategoryRecoveryTime &&
                    !spell->StartRecoveryCategory && !spell->StartRecoveryTime &&
                    spell->EquippedItemClass == -1 && spell->SchoolMask == 1 &&
                    !spell->SpellVisual[0] && !spell->SpellVisual[1] &&
                    std::all_of(spell->Reagent.begin(), spell->Reagent.end(), [](auto v) { return v == 0; }) &&
                    std::all_of(spell->ReagentCount.begin(), spell->ReagentCount.end(), [](auto v) { return v == 0; }) &&
                    std::all_of(spell->Totem.begin(), spell->Totem.end(), [](auto v) { return v == 0; }) &&
                    std::all_of(spell->TotemCategory.begin(), spell->TotemCategory.end(), [](auto v) { return v == 0; });
                auto const scripts = sObjectMgr->GetSpellScriptsBounds(id);
                bool const noScripts = scripts.first == scripts.second;
                LOG_INFO("mod-challenge-modes",
                    "Isolated Soul SpellInfo: id={} shape={} exactFlags={} dependencies={} costAndVisual={} noScripts={} (read-only, not granted)",
                    id, shape, exactFlags, dependencies, costAndVisual, noScripts);
            }
        }
#endif
        // Inspect even with challenge enrollment disabled; existing runs
        // must never fall back to mutable legacy settings after restart.
        auto result = CharacterDatabase.Query(
            "SELECT COUNT(*),SUM(engine='InnoDB') FROM information_schema.tables WHERE table_schema=DATABASE() "
            "AND table_name IN ('naxx_challenge_run','naxx_challenge_rule',"
            "'naxx_challenge_milestone','naxx_challenge_reward_claim','naxx_challenge_hardcore_death',"
            "'naxx_challenge_semi_pending','naxx_challenge_semi_pending_item','naxx_challenge_cost_profile','naxx_challenge_cost_override','naxx_challenge_payment_attempt','naxx_challenge_hardcore_recovery')");
        snapshotSchemaState = SnapshotSchemaState::Unsafe;
        if (result)
        {
            auto const count = result->Fetch()[0].Get<uint64>();
            if (!count)
                snapshotSchemaState = SnapshotSchemaState::Absent;
            else if (count == 11 && !result->Fetch()[1].IsNull() &&
                result->Fetch()[1].Get<uint64>() == 11)
                snapshotSchemaState = SnapshotSchemaState::Ready;
        }
        if (snapshotSchemaState == SnapshotSchemaState::Ready)
        {
            // Avoid fatal unknown-column queries on partially migrated tables.
            auto columns = CharacterDatabase.Query(
                "SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND ("
                "(table_name='naxx_challenge_run' AND column_name IN ('guid','schema_version','activated_at')) OR "
                "(table_name='naxx_challenge_rule' AND column_name IN ('guid','rule_id','handler_version','xp_multiplier_bits','disable_level','item_reward_amount','status','ended_at')) OR "
                "(table_name='naxx_challenge_milestone' AND column_name IN ('guid','rule_id','level','reward_kind','reward_value')) OR "
                "(table_name='naxx_challenge_reward_claim' AND column_name IN ('guid','rule_id','level','reward_kind','claimed_at')) OR "
                "(table_name='naxx_challenge_hardcore_death' AND column_name IN ('guid','rule_id','death_level','died_at')) OR "
                "(table_name='naxx_challenge_semi_pending' AND column_name IN ('guid','rule_id','died_at')) OR "
                "(table_name='naxx_challenge_semi_pending_item' AND column_name IN ('guid','item_guid')) OR "
                "(table_name='naxx_challenge_cost_profile' AND column_name IN ('guid','rule_id','riding_quarters','mount_quarters','class_quarters','profession_quarters','vendor_quarters','flight_quarters','repair_quarters')) OR "
                "(table_name='naxx_challenge_cost_override' AND column_name IN ('guid','revision','entry_count','offer_kind','npc_entry','offer_id','category','reason')) OR "
                "(table_name='naxx_challenge_payment_attempt' AND column_name IN ('attempt_id','guid','service_kind','npc_guid','offer_id','quantity','copper','balance_before','prepared_at','resolution','resolved_at','reviewer_guid','review_note','open_guid')) OR "
                "(table_name='naxx_challenge_hardcore_recovery' AND column_name IN ('guid','death_level','died_at','accepted_at','phase','delivered_at')))");
            if (!columns || columns->Fetch()[0].Get<uint64>() != 67)
                snapshotSchemaState = SnapshotSchemaState::Unsafe;
        }
        if (snapshotSchemaState == SnapshotSchemaState::Unsafe)
            LOG_ERROR("mod-challenge-modes", "Partial or unsafe challenge schema: character admission blocked pending repair");
        else if (snapshotSchemaState == SnapshotSchemaState::Ready)
            LOG_INFO("server.worldserver", "Naxxramas Challenge Modes persistent schema ready");
        ExportPrivateShrineCatalogueForReview();
    }

private:
    static void LoadStringToMap(std::unordered_map<uint8, uint32> &mapToLoad, const std::string &configString)
    {
        std::string delimitedValue;
        std::stringstream configIdStream;

        configIdStream.str(configString);
        // Process each config ID in the string, delimited by the comma - "," and then space " "
        while (std::getline(configIdStream, delimitedValue, ','))
        {
            std::string pairOne, pairTwo;
            std::stringstream configPairStream(delimitedValue);
            configPairStream>>pairOne>>pairTwo;
            auto configLevel = atoi(pairOne.c_str());
            auto rewardValue = atoi(pairTwo.c_str());
            mapToLoad[configLevel] = rewardValue;
        }
    }

    static void LoadConfig()
    {
        sChallengeModes->challengesEnabled = sConfigMgr->GetOption<bool>("ChallengeModes.Enable", false);
        if (sChallengeModes->enabled())
        {
            for (auto& [confName, rewardMap] : sChallengeModes->rewardConfigMap)
            {
                rewardMap->clear();
                LoadStringToMap(*rewardMap, sConfigMgr->GetOption<std::string>(confName, ""));
            }

            sChallengeModes->hardcoreEnable          = sConfigMgr->GetOption<bool>("Hardcore.Enable", true);
            sChallengeModes->semiHardcoreEnable      = sConfigMgr->GetOption<bool>("SemiHardcore.Enable", true);
            sChallengeModes->selfCraftedEnable       = sConfigMgr->GetOption<bool>("SelfCrafted.Enable", true);
            sChallengeModes->itemQualityLevelEnable  = sConfigMgr->GetOption<bool>("ItemQualityLevel.Enable", true);
            sChallengeModes->slowXpGainEnable        = sConfigMgr->GetOption<bool>("SlowXpGain.Enable", true);
            sChallengeModes->verySlowXpGainEnable    = sConfigMgr->GetOption<bool>("VerySlowXpGain.Enable", true);
            sChallengeModes->questXpOnlyEnable       = sConfigMgr->GetOption<bool>("QuestXpOnly.Enable", true);
            sChallengeModes->ironManEnable           = sConfigMgr->GetOption<bool>("IronMan.Enable", true);

            sChallengeModes->hardcoreDisableLevel          = sConfigMgr->GetOption<uint32>("Hardcore.DisableLevel", 0);
            sChallengeModes->semiHardcoreDisableLevel      = sConfigMgr->GetOption<uint32>("SemiHardcore.DisableLevel", 0);
            sChallengeModes->selfCraftedDisableLevel       = sConfigMgr->GetOption<uint32>("SelfCrafted.DisableLevel", 0);
            sChallengeModes->itemQualityLevelDisableLevel  = sConfigMgr->GetOption<uint32>("ItemQualityLevel.DisableLevel", 0);
            sChallengeModes->slowXpGainDisableLevel        = sConfigMgr->GetOption<uint32>("SlowXpGain.DisableLevel", 0);
            sChallengeModes->verySlowXpGainDisableLevel    = sConfigMgr->GetOption<uint32>("VerySlowXpGain.DisableLevel", 0);
            sChallengeModes->questXpOnlyDisableLevel       = sConfigMgr->GetOption<uint32>("QuestXpOnly.DisableLevel", 0);
            sChallengeModes->ironManDisableLevel           = sConfigMgr->GetOption<uint32>("IronMan.DisableLevel", 0);

            sChallengeModes->hardcoreXpBonus         = sConfigMgr->GetOption<float>("Hardcore.XPMultiplier", 1.0f);
            sChallengeModes->semiHardcoreXpBonus     = sConfigMgr->GetOption<float>("SemiHardcore.XPMultiplier", 1.0f);
            sChallengeModes->selfCraftedXpBonus      = sConfigMgr->GetOption<float>("SelfCrafted.XPMultiplier", 1.0f);
            sChallengeModes->itemQualityLevelXpBonus = sConfigMgr->GetOption<float>("ItemQualityLevel.XPMultiplier", 1.0f);
            sChallengeModes->questXpOnlyXpBonus      = sConfigMgr->GetOption<float>("QuestXpOnly.XPMultiplier", 1.0f);
            sChallengeModes->slowXpGainBonus         = sConfigMgr->GetOption<float>("SlowXpGain.XPMultiplier", 0.50f);
            sChallengeModes->verySlowXpGainBonus     = sConfigMgr->GetOption<float>("VerySlowXpGain.XPMultiplier", 0.25f);
            sChallengeModes->ironManXpBonus          = sConfigMgr->GetOption<float>("IronMan.XPMultiplier", 1.0f);

            sChallengeModes->hardcoreItemRewardAmount         = sConfigMgr->GetOption<uint32>("Hardcore.ItemRewardAmount", 1);
            sChallengeModes->semiHardcoreItemRewardAmount     = sConfigMgr->GetOption<uint32>("SemiHardcore.ItemRewardAmount", 1);
            sChallengeModes->selfCraftedItemRewardAmount      = sConfigMgr->GetOption<uint32>("SelfCrafted.ItemRewardAmount", 1);
            sChallengeModes->itemQualityLevelItemRewardAmount = sConfigMgr->GetOption<uint32>("ItemQualityLevel.ItemRewardAmount", 1);
            sChallengeModes->slowXpGainItemRewardAmount       = sConfigMgr->GetOption<uint32>("SlowXpGain.ItemRewardAmount", 1);
            sChallengeModes->verySlowXpGainItemRewardAmount   = sConfigMgr->GetOption<uint32>("VerySlowXpGain.ItemRewardAmount", 1);
            sChallengeModes->questXpOnlyItemRewardAmount      = sConfigMgr->GetOption<uint32>("QuestXpOnly.ItemRewardAmount", 1);
            sChallengeModes->ironManItemRewardAmount          = sConfigMgr->GetOption<uint32>("IronMan.ItemRewardAmount", 1);

            LoadStringToMap(sChallengeModes->hardcoreAchievementReward, sConfigMgr->GetOption<std::string>("Hardcore.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->semiHardcoreAchievementReward, sConfigMgr->GetOption<std::string>("SemiHardcore.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->selfCraftedAchievementReward, sConfigMgr->GetOption<std::string>("SelfCrafted.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->itemQualityLevelAchievementReward, sConfigMgr->GetOption<std::string>("ItemQualityLevel.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->slowXpGainAchievementReward, sConfigMgr->GetOption<std::string>("SlowXpGain.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->verySlowXpGainAchievementReward, sConfigMgr->GetOption<std::string>("VerySlowXpGain.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->questXpOnlyAchievementReward, sConfigMgr->GetOption<std::string>("QuestXpOnly.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->ironManAchievementReward, sConfigMgr->GetOption<std::string>("IronMan.AchievementReward", ""));

            // Check the actual effective maps after all existing parsing,
            // including reload. Legacy rewards remain untouched. A match is
            // a release blocker for dedicated ownership, not a grant veto.
            for (auto const& [key, rewards] : sChallengeModes->rewardConfigMap)
                for (auto const& [level, id] : *rewards)
                    if (NaxxChallenge::CandidateAchievementCatalogue::ConfiguredDedicatedCollision(key,id))
                        LOG_ERROR("mod-challenge-modes", "Dedicated reward candidate collision in legacy config {}: level={} id={}; review before allocating dedicated rewards; legacy mapping unchanged",
                            key, uint32(level), id);
        }
    }
};

class ChallengeMode : public PlayerScript
{
public:
    explicit ChallengeMode(const char *scriptName,
                           ChallengeModeSettings settingName)
            : PlayerScript(scriptName), settingName(settingName)
    { }

    static bool mapContainsKey(const std::unordered_map<uint8, uint32>* mapToCheck, uint8 key)
    {
        return (mapToCheck->find(key) != mapToCheck->end());
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* /*victim*/, uint8 /*xpSource*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(settingName, player))
        {
            return;
        }
        if (GetSnapshotCache(player))
            return; // All snapshot XP is composed once in the final hook.
        amount *= sChallengeModes->getXpBonusForChallenge(settingName);
    }

void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
{
    // Never grant legacy live-config rewards to an enrolled snapshot.
    if (auto* cache = player->CustomData.Get<ChallengeSnapshotCache>(SnapshotCacheKey))
    {
        if (HasUnsettledSnapshotDeath(*cache))
            return; // Retain mandatory death before reward reconciliation.
        auto const* p = GetActiveSnapshotParameters(player, settingName);
        if (p && ((!p->titles.empty() && p->titles.begin()->first <= player->GetLevel()) ||
            (!p->talents.empty() && p->talents.begin()->first <= player->GetLevel()) ||
            (!p->achievements.empty() && p->achievements.begin()->first <= player->GetLevel()) ||
            (!p->items.empty() && p->items.begin()->first <= player->GetLevel()) ||
            (p->disableLevel && player->GetLevel() >= p->disableLevel)))
        {
            // Multiple per-rule callbacks may observe one event. No
            // synchronous grant, item delivery or completion while pending.
            if (!CaptureSnapshotRewardWork(player,*cache,oldlevel,false))
                player->GetSession()->KickPlayer("Challenge reward work requires reconciliation");
        }
        return;
    }
    if (!sChallengeModes->challengeEnabledForPlayer(settingName, player))
    {
        return;
    }

    const std::unordered_map<uint8, uint32>* titleRewardMap = sChallengeModes->getTitleMapForChallenge(settingName);
    const std::unordered_map<uint8, uint32>* talentRewardMap = sChallengeModes->getTalentMapForChallenge(settingName);
    const std::unordered_map<uint8, uint32>* itemRewardMap = sChallengeModes->getItemMapForChallenge(settingName);
    const std::unordered_map<uint8, uint32>* achievementRewardMap = sChallengeModes->getAchievementMapForChallenge(settingName);
    uint8 level = player->GetLevel();

    if (mapContainsKey(titleRewardMap, level))
    {
        CharTitlesEntry const* titleInfo = sCharTitlesStore.LookupEntry(titleRewardMap->at(level));
        if (!titleInfo)
        {
            LOG_ERROR("mod-challenge-modes", "Invalid title ID {}!", titleRewardMap->at(level));
            return;
        }
        ChatHandler handler(player->GetSession());
        std::string tNameLink = handler.GetNameLink(player);
        std::string titleNameStr = Acore::StringFormat(player->getGender() == GENDER_MALE ? titleInfo->nameMale[handler.GetSessionDbcLocale()] : titleInfo->nameFemale[handler.GetSessionDbcLocale()], player->GetName());
        player->SetTitle(titleInfo);
    }

    if (mapContainsKey(talentRewardMap, level))
    {
        player->RewardExtraBonusTalentPoints(talentRewardMap->at(level));
    }

    if (mapContainsKey(achievementRewardMap, level))
    {
        AchievementEntry const* achievementInfo = sAchievementStore.LookupEntry(achievementRewardMap->at(level));
        if (!achievementInfo)
        {
            LOG_ERROR("mod-challenge-modes", "Invalid Achievement ID {}!", achievementRewardMap->at(level));
            return;
        }

        ChatHandler handler(player->GetSession());
        std::string tNameLink = handler.GetNameLink(player);
        player->CompletedAchievement(achievementInfo);
    }

    if (mapContainsKey(itemRewardMap, level))
    {
        uint32 itemEntry = itemRewardMap->at(level);
        uint32 itemAmount = sChallengeModes->getItemRewardAmount(settingName); // Fetch item amount from config
        player->SendItemRetrievalMail({ { itemEntry, itemAmount } });
    }

    if (sChallengeModes->getDisableLevel(settingName) && sChallengeModes->getDisableLevel(settingName) <= level)
    {
        player->UpdatePlayerSetting("mod-challenge-modes", settingName, 0);
    }
}

private:
    ChallengeModeSettings settingName;
};

class ChallengeMode_Hardcore : public ChallengeMode
{
public:
    ChallengeMode_Hardcore() : ChallengeMode("ChallengeMode_Hardcore", SETTING_HARDCORE) {}

    void OnPlayerJustDied(Player* player) override
    {
        auto* cache = player->CustomData.Get<ChallengeSnapshotCache>(SnapshotCacheKey);
        if (!cache || !cache->loaded.run)
            return;
        auto const captured=CaptureSnapshotHardcoreDeath(player,*cache);
        if(captured==DeathCapture::Refused)
        {
            LOG_ERROR("mod-challenge-modes", "Hardcore death capture requires intervention for character {}", player->GetGUID().GetCounter());
            if(player->GetSession())
                player->GetSession()->KickPlayer("Hardcore death requires durable-state reconciliation");
        }
        // Capture is not durable completion. Existing enrolled-character
        // admission/enrollment holds remain until the native driver exists.
    }

    bool OnPlayerCanResurrect(Player* player) override
    {
        auto const* cache=GetSnapshotCache(player);
        return !SnapshotHardcoreLocked(player) && !(cache && HasUnsettledSnapshotSemiPenalty(*cache));
    }


    void OnPlayerLogin(Player* player) override
    {
        if (auto const* cache = GetSnapshotCache(player))
        {
            auto const it = cache->loaded.run->lifecycle.find(SETTING_HARDCORE);
            // A saved-alive character after a committed failure must not play.
            // Do not invent a corpse or allow recovery during Stage 2.
            if (it != cache->loaded.run->lifecycle.end() &&
                it->second.status == NaxxChallenge::RuleStatus::Failed && player->IsAlive())
                player->GetSession()->KickPlayer("Hardcore death recorded; character requires reconciliation");
            return;
        }
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_HARDCORE, player) || !sChallengeModes->challengeEnabledForPlayer(HARDCORE_DEAD, player))
        {
            return;
        }
        player->KillPlayer();
        player->GetSession()->KickPlayer(std::string("极限模式角色已死亡"));
    }

    void OnPlayerReleasedGhost(Player* player) override
    {
        if (GetSnapshotCache(player))
            return; // Authoritative death event owns snapshot lifecycle.
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_HARDCORE, player))
        {
            return;
        }
        player->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_DEAD, 1);
        player->GetSession()->KickPlayer(std::string("极限模式角色已死亡"));
    }

    void OnPlayerPVPKill(Player* /*killer*/, Player* killed) override
    {
        if (GetSnapshotCache(killed))
            return; // Authoritative death event owns snapshot lifecycle.
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_HARDCORE, killed))
        {
            return;
        }
        killed->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_DEAD, 1);
    }

    void OnPlayerKilledByCreature(Creature* /*killer*/, Player* killed) override
    {
        if (GetSnapshotCache(killed))
            return; // Authoritative death event owns snapshot lifecycle.
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_HARDCORE, killed))
        {
            return;
        }
        killed->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_DEAD, 1);
    }

    void OnPlayerResurrect(Player* player, float /*restore_percent*/, bool& /*applySickness*/) override
    {
        if (GetSnapshotCache(player))
            return; // Authoritative death event owns snapshot lifecycle.
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_HARDCORE, player))
        {
            return;
        }
        // A better implementation is to not allow the resurrect but this will need a new hook added first
        player->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_DEAD, 1);
        player->KillPlayer();
        player->GetSession()->KickPlayer(std::string("极限模式角色已死亡"));
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }
};

class ChallengeMode_SemiHardcore : public ChallengeMode
{
public:
    ChallengeMode_SemiHardcore() : ChallengeMode("ChallengeMode_SemiHardcore", SETTING_SEMI_HARDCORE) {}

    void OnPlayerKilledByCreature(Creature* /*killer*/, Player* player) override
    {
        if (auto* cache = player->CustomData.Get<ChallengeSnapshotCache>(SnapshotCacheKey))
        {
            if (!GetActiveSnapshotParameters(player, SETTING_SEMI_HARDCORE) || cache->semiDeathHandled)
                return;
            if (!CaptureSnapshotSemiPenalty(player,*cache))
            {
                LOG_ERROR("mod-challenge-modes", "Semi-Hardcore penalty requires reconciliation for {}", player->GetGUID().GetCounter());
                player->GetSession()->KickPlayer("Semi-Hardcore penalty requires reconciliation");
            }
            return;
        }
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_SEMI_HARDCORE, player))
        {
            return;
        }
        for (uint8 i = 0; i < EQUIPMENT_SLOT_END; ++i)
        {
            if (Item* pItem = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
            {
                if (pItem->GetTemplate() && !pItem->IsEquipped())
                    continue;
                uint8 slot = pItem->GetSlot();
                ChatHandler(player->GetSession()).PSendSysMessage("|cffDA70D6%s |cffffffff|Hitem:%d:0:0:0:0:0:0:0:0|h[%s]|h|r", "你已失去你的", pItem->GetEntry(), pItem->GetTemplate()->Name1.c_str());
                player->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
            }
        }
        player->SetMoney(0);
    }

    void OnPlayerResurrect(Player* player, float /*restore_percent*/, bool& /*applySickness*/) override
    {
        if (auto* cache = player->CustomData.Get<ChallengeSnapshotCache>(SnapshotCacheKey))
        {
            // A second death may be captured after verified settlement and
            // actual resurrection. Never clear unresolved original evidence.
            if(!HasUnsettledSnapshotSemiPenalty(*cache))
            {
                cache->semiPenalty.reset();
                cache->semiDeathHandled=false;
            }
        }
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }
};

class ChallengeMode_SelfCrafted : public ChallengeMode
{
public:
    ChallengeMode_SelfCrafted() : ChallengeMode("ChallengeMode_SelfCrafted", SETTING_SELF_CRAFTED) {}

    bool OnPlayerCanEquipItem(Player* player, uint8 /*slot*/, uint16& /*dest*/, Item* pItem, bool /*swap*/, bool /*not_loading*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_SELF_CRAFTED, player))
        {
            return true;
        }
        if (!pItem->GetTemplate()->HasSignature())
        {
            return false;
        }
        return pItem->GetGuidValue(ITEM_FIELD_CREATOR) == player->GetGUID();
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }
};

class ChallengeMode_ItemQualityLevel : public ChallengeMode
{
public:
    ChallengeMode_ItemQualityLevel() : ChallengeMode("ChallengeMode_ItemQualityLevel", SETTING_ITEM_QUALITY_LEVEL) {}

    bool OnPlayerCanEquipItem(Player* player, uint8 /*slot*/, uint16& /*dest*/, Item* pItem, bool /*swap*/, bool /*not_loading*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_ITEM_QUALITY_LEVEL, player))
        {
            return true;
        }
        return pItem->GetTemplate()->Quality <= ITEM_QUALITY_NORMAL;
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }
};

class ChallengeMode_SlowXpGain : public ChallengeMode
{
public:
    ChallengeMode_SlowXpGain() : ChallengeMode("ChallengeMode_SlowXpGain", SETTING_SLOW_XP_GAIN) {}

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }
};

class ChallengeMode_VerySlowXpGain : public ChallengeMode
{
public:
    ChallengeMode_VerySlowXpGain() : ChallengeMode("ChallengeMode_VerySlowXpGain", SETTING_VERY_SLOW_XP_GAIN) {}

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }
};

class ChallengeMode_QuestXpOnly : public ChallengeMode
{
public:
    ChallengeMode_QuestXpOnly() : ChallengeMode("ChallengeMode_QuestXpOnly", SETTING_QUEST_XP_ONLY) {}

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        if (GetSnapshotCache(player))
            return; // Final hook handles source filtering and pet XP.
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_QUEST_XP_ONLY, player))
        {
            return;
        }
        if (xpSource != XPSOURCE_QUEST && xpSource != XPSOURCE_QUEST_DF)
        {
            // Still award XP to pets - they won't be able to pass the player's level
            Pet* pet = player->GetPet();
            if (pet && xpSource == XPSOURCE_KILL)
                pet->GivePetXP(player->GetGroup() ? amount / 2 : amount);
            amount = 0;
        }
        else
        {
            ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
        }
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }
};

class ChallengeMode_IronMan : public ChallengeMode
{
public:
    ChallengeMode_IronMan() : ChallengeMode("ChallengeMode_IronMan", SETTING_IRON_MAN) {}

    bool OnPlayerCanResurrect(Player* player) override
    {
        return !GetActiveSnapshotParameters(player, SETTING_IRON_MAN);
    }

    bool OnPlayerCanLearnTalent(Player* player, TalentEntry const* /*talent*/, uint32 /*rank*/) override
    {
        return !GetActiveSnapshotParameters(player, SETTING_IRON_MAN);
    }

    void OnPlayerCalculateTalentsPoints(Player const* player, uint32& points) override
    {
        if (GetActiveSnapshotParameters(player, SETTING_IRON_MAN))
            points = 0;
    }


    void OnPlayerResurrect(Player* player, float /*restore_percent*/, bool& /*applySickness*/) override
    {
        if (GetSnapshotCache(player))
            return; // Snapshot runs use the pre-resurrection veto.
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return;
        }
        // A better implementation is to not allow the resurrect but this will need a new hook added first
        player->KillPlayer();
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return;
        }
        player->SetFreeTalentPoints(0); // Remove all talent points
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }

    void OnPlayerTalentsReset(Player* player, bool /*noCost*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return;
        }
        player->SetFreeTalentPoints(0); // Remove all talent points
    }

    bool OnPlayerCanEquipItem(Player* player, uint8 /*slot*/, uint16& /*dest*/, Item* pItem, bool /*swap*/, bool /*not_loading*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return true;
        }
        return pItem->GetTemplate()->Quality <= ITEM_QUALITY_NORMAL;
    }

    bool OnPlayerCanApplyEnchantment(Player* player, Item* /*item*/, EnchantmentSlot /*slot*/, bool apply, bool /*apply_dur*/, bool /*ignore_condition*/) override
    {
        if (GetSnapshotCache(player) && !apply)
            return true; // Removing an existing effect must remain possible.
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return true;
        }
        // Are there any exceptions in WotLK? If so need to be added here
        return false;
    }

    void OnPlayerLearnSpell(Player* player, uint32 spellID) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return;
        }
        // These professions are class skills so they are always acceptable
        switch (spellID)
        {
            case RUNEFORGING:
            case POISONS:
            case BEAST_TRAINING:
                return;
            default:
                break;
        }
        // Do not allow learning any trade skills
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellID);
        if (!spellInfo)
            return;
        bool shouldForget = false;
        for (uint8 i = 0; i < 3; i++)
        {
            if (spellInfo->Effects[i].Effect == SPELL_EFFECT_TRADE_SKILL)
            {
                shouldForget = true;
            }
        }
        if (shouldForget)
        {
            player->removeSpell(spellID, SPEC_MASK_ALL, false);
        }
    }

    bool OnPlayerCanUseItem(Player* player, ItemTemplate const* proto, InventoryResult& /*result*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return true;
        }
        // Do not allow using elixir, potion, or flask
        if (proto->Class == ITEM_CLASS_CONSUMABLE &&
                (proto->SubClass == ITEM_SUBCLASS_POTION ||
                proto->SubClass == ITEM_SUBCLASS_ELIXIR ||
                proto->SubClass == ITEM_SUBCLASS_FLASK))
        {
            return false;
        }
        // Do not allow food that gives food buffs
        if (proto->Class == ITEM_CLASS_CONSUMABLE && proto->SubClass == ITEM_SUBCLASS_FOOD)
        {
            for (const auto & Spell : proto->Spells)
            {
                SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(Spell.SpellId);
                if (!spellInfo)
                    continue;

                for (uint8 i = 0; i < 3; i++)
                {
                    if (spellInfo->Effects[i].ApplyAuraName == SPELL_AURA_PERIODIC_TRIGGER_SPELL)
                    {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    bool OnPlayerCanGroupInvite(Player* player, std::string& /*membername*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return true;
        }
        return false;
    }

    bool OnPlayerCanGroupAccept(Player* player, Group* /*group*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return true;
        }
        return false;
    }

};

class gobject_challenge_modes : public GameObjectScript
{
private:
    static bool playerSettingEnabled(Player* player, uint8 settingIndex)
    {
        return player && player->PeekPlayerSetting("mod-challenge-modes", settingIndex).value;
    }

public:
    gobject_challenge_modes() : GameObjectScript("gobject_challenge_modes") { }

    struct gobject_challenge_modesAI: GameObjectAI
    {
        explicit gobject_challenge_modesAI(GameObject* object) : GameObjectAI(object) { };

        bool CanBeSeen(Player const* player) override
        {
            return ChallengeEntryLevel(player) && !GetSnapshotCache(player) &&
                sChallengeModes->enabled() &&
                (LegacyEnrollmentAvailable() ||
                    (snapshotSchemaState == SnapshotSchemaState::Ready &&
                        DevelopmentEnrollmentRequested()));
        }
    };

    // Legacy selection path only. Presets, confirmation, IP eligibility and
    // immutable enrolment snapshots are separate development requirements.
    static NaxxChallenge::RuleMask ActiveLegacyRules(Player* player)
    {
        NaxxChallenge::RuleMask active = 0;
        for (auto const& rule : NaxxChallenge::Rules)
            if (NaxxChallenge::IsLegacyRule(rule.slot) && playerSettingEnabled(player, rule.slot))
                active |= NaxxChallenge::Bit(rule.slot);
        return active;
    }

    static bool LegacySelectionLevel(Player const* player)
    {
        return ChallengeEntryLevel(player);
    }

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        ClearPrivateShrine(player);
        if (!LegacyEnrollmentAvailable())
        {
            if (!CanUseDevelopmentEnrollment(player) || !EmptyLegacySelection(player))
                return false;
            ClearGossipMenuFor(player);
            auto* draft = player->CustomData.GetDefault<SnapshotDraft>(SnapshotDraftKey);
            for (auto const& rule : NaxxChallenge::Rules)
            {
                auto const bit = NaxxChallenge::Bit(rule.slot);
                auto const candidate = draft->selected ^ bit;
                if ((draft->selected & bit) || CaptureDevelopmentSelection(candidate))
                    AddGossipItemFor(player, GOSSIP_ICON_CHAT,
                        std::string((draft->selected & bit) ? "Remove " : "Add ") + std::string(rule.id),
                        0, rule.slot);
            }
            // Manual selections remain drafts. Do not advertise activation
            // until the protected enrollment adapter is implemented.
            if (CapturePrivateShrineCatalogue())
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Preview website selection code (staff test only)", 0, 101,
                    "Paste the private NXC1 selection code. No challenge will be activated.", 0, true);
            SendGossipMenuFor(player, 12669, go->GetGUID());
            return true;
        }

        static constexpr std::array<char const*, NaxxChallenge::LegacyRuleCount> labels{{
            "启用极限模式", "启用半极限模式", "启用自制装备模式", "启用低品质装备模式",
            "启用慢速经验模式", "启用极慢经验模式", "启用任务经验专属模式", "启用铁人模式"
        }};
        if (GetSnapshotCache(player) || !sChallengeModes->enabled() || !LegacySelectionLevel(player) ||
            !ChallengeEntryAccountAllowed(player))
            return false;

        auto const active = ActiveLegacyRules(player);
        for (auto const& rule : NaxxChallenge::Rules)
            if (NaxxChallenge::IsLegacyRule(rule.slot) && sChallengeModes->challengeEnabled(rule.slot) &&
                NaxxChallenge::CanAdd(active, rule.slot) == NaxxChallenge::AddResult::Allowed)
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, labels[static_cast<std::size_t>(rule.slot)], 0, rule.slot);

        SendGossipMenuFor(player, 12669, go->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, GameObject* go, uint32 sender, uint32 action) override
    {
        if (!player)
            return false;
        ClearPrivateShrine(player);
        if (!LegacyEnrollmentAvailable())
        {
            auto* draft = player->CustomData.Get<SnapshotDraft>(SnapshotDraftKey);
            if (!CanUseDevelopmentEnrollment(player) || !draft || sender != 0)
            {
                CloseGossipMenuFor(player);
                return true;
            }
            if (action == 100)
            {
                auto const selected = draft->selected;
                CloseGossipMenuFor(player);
                ConfirmDevelopmentEnrollment(player, selected);
                return true;
            }
            if (action < NaxxChallenge::LegacyRuleCount)
            {
                auto const bit = NaxxChallenge::Bit(static_cast<ChallengeModeSettings>(action));
                auto const candidate = draft->selected ^ bit;
                if ((draft->selected & bit) || CaptureDevelopmentSelection(candidate))
                    draft->selected = candidate;
                return OnGossipHello(player, go);
            }
            CloseGossipMenuFor(player);
            return true;
        }
        if (GetSnapshotCache(player) || !sChallengeModes->enabled() || !LegacySelectionLevel(player) ||
            !ChallengeEntryAccountAllowed(player) || sender != 0 || action >= NaxxChallenge::LegacyRuleCount)
        {
            CloseGossipMenuFor(player);
            return true;
        }

        auto const slot = static_cast<ChallengeModeSettings>(action);
        if (sChallengeModes->challengeEnabled(slot) &&
            NaxxChallenge::CanAdd(ActiveLegacyRules(player), slot) == NaxxChallenge::AddResult::Allowed)
        {
            player->UpdatePlayerSetting("mod-challenge-modes", slot, 1);
            ChatHandler(player->GetSession()).PSendSysMessage("挑战模式已启用。");
        }
        CloseGossipMenuFor(player);
        return true;
    }

    bool OnGossipSelectCode(Player* player, GameObject* go, uint32 sender, uint32 action, char const* code) override
    {
        if (sender != 0 || action != 101)
            return false;
        if (!player) return true;
        using namespace NaxxChallenge;
        using namespace ShrineSelection;
        ClearPrivateShrine(player);
        if (!CanReviewPrivateShrine(player,go) || !EmptyLegacySelection(player) || !CanReviewPrivateShrine(player,go))
        {
            CloseGossipMenuFor(player);
            return true;
        }
        std::size_t length=0;
        if (code)
            while (length<=Builder::Code::MaxLength && code[length]) ++length;
        auto catalogue=CapturePrivateShrineCatalogue();
        if (code && length && length<=Builder::Code::MaxLength && catalogue)
        {
            auto decoded=Builder::Code::Decode(std::string_view(code,length),catalogue->catalogue);
            if (decoded.selection)
                if (auto snapshot=catalogue->Resolve(*decoded.selection))
                    if (auto lines=PrivatePreview(*decoded.selection,*snapshot))
                    {
                        auto const check=CheckIsolatedEntryState(player,snapshot->Selected());
                        if(check!=EntryCheck::Pass)
                        {
                            CloseGossipMenuFor(player);
                            ChatHandler(player->GetSession()).SendSysMessage(PrivateEntryRefusal(check));
                            return true;
                        }
                        if(!CanReviewPrivateShrine(player,go))
                        {
                            CloseGossipMenuFor(player);
                            return true;
                        }
                        auto const menuId=NextPrivateShrineMenu();
                        auto* cache=player->CustomData.GetDefault<PrivateShrineCache>(PrivateShrineKey);
                        // The process-unique menu value is a private context
                        // discriminator, NOT a durable attachment/writer epoch.
                        Context context{player->GetGUID().GetCounter(),player->GetSession()->GetAccountId(),
                            menuId,go->GetGUID().GetRawValue(),menuId};
                        auto staged=cache->review.Stage(std::string_view(code,length),context,catalogue->catalogue,*snapshot);
                        if(staged.status==Status::Preview)
                        {
                            cache->request=staged.request;
                            cache->context=context;
                            cache->session=player->GetSession();
                            cache->map=player->GetMapId();cache->instance=player->GetInstanceId();
                            cache->expires=std::chrono::steady_clock::now()+std::chrono::seconds(30);
                            for(auto const& line:*lines)
                                ChatHandler(player->GetSession()).SendSysMessage(line);
                            ChatHandler(player->GetSession()).SendSysMessage("Current isolated entry checks passed; protected enrollment is still unavailable.");
                            auto* talk=player->PlayerTalkClass;
                            talk->ClearMenus();
                            auto& menu=talk->GetGossipMenu();
                            menu.SetMenuId(menuId);
                            menu.AddMenuItem(static_cast<int32>(PrivateConfirmOption),GOSSIP_ICON_CHAT,
                                "Confirm review only - no challenge activated",0,0,"",0,false);
                            menu.AddMenuItem(static_cast<int32>(PrivateCancelOption),GOSSIP_ICON_CHAT,
                                "Cancel review",0,0,"",0,false);
                            talk->SendGossipMenu(12669,go->GetGUID());
                            return true;
                        }
                    }
        }
        CloseGossipMenuFor(player);
        ChatHandler(player->GetSession()).SendSysMessage("Private Shrine preview refused. Check the code and current test catalogue.");
        return true;
    }

    GameObjectAI* GetAI(GameObject* object) const override
    {
        return new gobject_challenge_modesAI(object);
    }
};

#if defined(NAXX_CHALLENGE_RECOVERY_PREVIEW) && NAXX_CHALLENGE_RECOVERY_PREVIEW == 1
namespace
{
using namespace NaxxChallenge;
using namespace NaxxChallenge::HardcoreRecovery;
constexpr char RecoveryPreviewKey[] = "naxx_challenge_recovery_preview";

struct RecoveryPreviewContext
{
    ObjectGuid npc;
    WorldSession const* session;
    uint32 map, instance;
    uint64 activatedAt;
    DeathEvidence death;
    NaxxChallenge::StoredRun originalRun;
    std::chrono::steady_clock::time_point expires;
};

struct RecoveryPreviewCache final : DataMap::Base
{
    PreviewDialog dialog;
    std::optional<RecoveryPreviewContext> context;
};

bool CanPreviewRecovery(Player* player, Creature* healer)
{
    // Compile-only opt-in + existing staff fixture guard. No public or
    // headless bot enrollment/recovery; no ordinary runtime activation.
    if (!player || !healer || snapshotSchemaState != SnapshotSchemaState::Ready ||
        !DevelopmentEnrollmentRequested() || !player->GetSession() ||
        player->GetSession()->GetSecurity() < SEC_GAMEMASTER ||
        player->GetSession()->IsLoggingOut() || !ChallengeEntryAccountAllowed(player) ||
        !player->IsInWorld() || player->IsAlive() || !player->HasPlayerFlag(PLAYER_FLAGS_GHOST) ||
        player->HasPendingTeleport() || player->IsInCombat() || healer->IsSpiritGuide() ||
        player->GetNPCIfCanInteractWith(healer->GetGUID(), UNIT_NPC_FLAG_SPIRITHEALER) != healer)
        return false;
    auto conditions = sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_GOSSIP_HELLO, healer->GetEntry());
    return sConditionMgr->IsObjectMeetToConditions(player, healer, conditions);
}

std::optional<DeathEvidence> ReadPreviewDeath(Player* player, uint64& activatedAt)
{
    auto const* cache = GetSnapshotCache(player);
    if (!cache || !cache->loaded.run || !MayOffer(cache->loaded.run->recoveryState))
        return {};
    auto const& run = *cache->loaded.run;
    auto hc = run.lifecycle.find(SETTING_HARDCORE);
    if (hc == run.lifecycle.end() || !hc->second.deathLevel)
        return {};
    // Read-only preflight: an absent enrollment marker or unresolved service
    // payment must not be treated as an eligible recovery preview. This is
    // NOT the shared writer fence or an authorization to execute recovery.
    auto const guid = player->GetGUID().GetCounter();
    auto const marker = HasSnapshotMarker(guid);
    if (!marker || !*marker || ReadPaymentFence(guid) != PaymentFenceState::Clear)
        return {};
    // Match durable state and the exact loaded run; do not mutate the cache
    // or infer facts from the ghost's current level.
    auto durable = LoadRun(guid);
    if (durable.state != LoadState::Loaded || !durable.run ||
        !SupportedDevelopmentSnapshot(*durable.run) ||
        !SameRecoveryOfferRun(run,*durable.run))
        return {};
    auto current = durable.run->lifecycle.find(SETTING_HARDCORE);
    if (current == durable.run->lifecycle.end() ||
        current->second.deathLevel != hc->second.deathLevel ||
        current->second.endedAt != hc->second.endedAt)
        return {};
    activatedAt = run.activatedAt;
    return DeathEvidence{*hc->second.deathLevel,hc->second.endedAt};
}

void ShowRecoveryPreview(Player* player, RecoveryPreviewCache const& preview)
{
    player->PlayerTalkClass->ClearMenus();
    auto& menu = player->PlayerTalkClass->GetGossipMenu();
    menu.SetMenuId(preview.dialog.MenuId());
    bool const final = preview.dialog.Stage() == DialogStage::Final;
    menu.AddMenuItem(static_cast<int32>(ProceedOption), GOSSIP_ICON_CHAT,
        final ? "Confirm PREVIEW ONLY: normal Spirit Healer sickness and durability loss; permanent cosmetic Tarnished Soul. No resurrection now."
              : "Review PREVIEW ONLY: leave Hardcore permanently; other compatible challenges remain.",
        0, 0, "", 0, false);
    menu.AddMenuItem(static_cast<int32>(CancelOption), GOSSIP_ICON_CHAT,
        "Cancel - remain a ghost", 0, 0, "", 0, false);
    player->PlayerTalkClass->SendGossipMenu(DEFAULT_GOSSIP_MESSAGE, preview.context->npc);
}

class ChallengeRecoveryPreviewScript final : public PlayerScript
{
public:
    ChallengeRecoveryPreviewScript() : PlayerScript("ChallengeRecoveryPreviewScript",
        {PLAYERHOOK_CAN_CONTINUE_SPIRIT_HEALER_INTERACTION, PLAYERHOOK_CAN_CONTINUE_GOSSIP_SELECTION}) {}

    bool OnPlayerCanContinueSpiritHealerInteraction(Player* player, Creature* healer) override
    {
        // Any new healer request supersedes the previous offer, even if
        // this request is refused. A stale final menu cannot be reused.
        if (auto* prior = player ? player->CustomData.Get<RecoveryPreviewCache>(RecoveryPreviewKey) : nullptr)
        {
            prior->dialog.Close();
            prior->context.reset();
        }
        if (!CanPreviewRecovery(player, healer) || !player->PlayerTalkClass)
            return true;
        uint64 activatedAt = 0;
        auto death = ReadPreviewDeath(player, activatedAt);
        auto const* runCache=GetSnapshotCache(player);
        if (!death || !runCache || !runCache->loaded.run)
            return true; // Existing Hardcore resurrection veto still applies.
        auto* preview = player->CustomData.GetDefault<RecoveryPreviewCache>(RecoveryPreviewKey);
        if (!preview->dialog.Open())
        {
            preview->context.reset();
            return true;
        }
        preview->context = RecoveryPreviewContext{healer->GetGUID(),player->GetSession(),
            player->GetMapId(),player->GetInstanceId(),activatedAt,*death,*runCache->loaded.run,
            std::chrono::steady_clock::now()+std::chrono::seconds(30)};
        ShowRecoveryPreview(player,*preview);
        return false;
    }

    bool OnPlayerCanContinueGossipSelection(Player* player, ObjectGuid const& sender, uint32 menuId,
        uint32 option, bool extra) override
    {
        auto* preview = player->CustomData.Get<RecoveryPreviewCache>(RecoveryPreviewKey);
        if (!preview)
            return true;
        // Stale reserved selections cannot fall through to ordinary AI or
        // consume a new dialog. Other menu namespaces are left alone.
        if (menuId != preview->dialog.MenuId() || !menuId)
            return !IsReservedSelection(menuId,option);
        bool valid = false;
        auto* talk = player->PlayerTalkClass;
        if (talk && preview->context)
        {
            auto const& context = *preview->context;
            auto const& menu = talk->GetGossipMenu();
            auto const* item = menu.GetItem(option);
            auto* healer = player->GetNPCIfCanInteractWith(sender,UNIT_NPC_FLAG_SPIRITHEALER);
            uint64 activatedAt = 0;
            valid = menu.GetMenuId() == menuId && menu.GetSenderGUID() == sender &&
                sender == context.npc && context.session == player->GetSession() &&
                context.map == player->GetMapId() && context.instance == player->GetInstanceId() &&
                std::chrono::steady_clock::now() < context.expires &&
                item && !item->IsCoded && !item->BoxMoney && CanPreviewRecovery(player,healer);
            if (valid && option == ProceedOption && !extra)
            {
                auto death = ReadPreviewDeath(player,activatedAt);
                auto const* runCache=GetSnapshotCache(player);
                valid = death && *death == context.death && activatedAt == context.activatedAt &&
                    runCache && runCache->loaded.run &&
                    NaxxChallenge::SameRecoveryOfferRun(context.originalRun,*runCache->loaded.run);
            }
        }
        auto const result = preview->dialog.Select(menuId,option,valid,extra);
        if (result == DialogResult::ShowFinal)
        {
            ShowRecoveryPreview(player,*preview);
            return false;
        }
        preview->context.reset();
        // Never close an unrelated menu just because an old packet arrived.
        if (talk && talk->GetGossipMenu().GetMenuId() == menuId &&
            talk->GetGossipMenu().GetSenderGUID() == sender)
        {
            talk->SendCloseGossip();
            talk->ClearMenus();
        }
        if (result == DialogResult::ConfirmedPreview)
            ChatHandler(player->GetSession()).SendSysMessage("Hardcore recovery preview confirmed. No recovery was performed; you remain a ghost.");
        return false;
    }
};
}
#endif

#if defined(NAXX_CHALLENGE_LEVEL_OBSERVATION) && NAXX_CHALLENGE_LEVEL_OBSERVATION == 1
namespace
{
// Staff-only disposable trace. No receipt, entitlement, reward or DB write.
// The source is an explicitly passed native call-site label, not a security
// boundary against arbitrary modules. Do not enable on the public server.
class ChallengeEarnedXPObservationScript final : public PlayerScript
{
public:
    ChallengeEarnedXPObservationScript() : PlayerScript("ChallengeEarnedXPObservationScript",
        {PLAYERHOOK_OBSERVED_XP_LEVEL_STEP, PLAYERHOOK_OBSERVED_DURABILITY_LOSS,
            PLAYERHOOK_OBSERVED_PRIMARY_REPUTATION, PLAYERHOOK_OBSERVED_XP_LEVEL_ATTEMPT}) {}

    void OnPlayerObservedPrimaryReputation(Player const* player, ReputationRewardContext const& context,
        uint32 faction, bool incremental, float amount) override
    {
        if (!player || !DevelopmentEnrollmentRequested() ||
            snapshotSchemaState != SnapshotSchemaState::Ready ||
            !sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentBoonReputationDiagnostic", false) ||
            !player->GetSession() || player->GetSession()->GetSecurity() < SEC_GAMEMASTER ||
            player->GetSession()->IsSocketClosed() || player->GetSession()->IsLoggingOut() ||
            !player->IsInWorld())
            return;
#if NAXX_CHALLENGE_PLAYERBOTS_AVAILABLE
        if (sPlayerbotAIConfig.IsInRandomAccountList(player->GetSession()->GetAccountId()))
            return;
#endif
        auto const* cache = GetSnapshotCache(player);
        if (!cache || !cache->loaded.run ||
            !cache->loaded.run->lifecycle.contains(SETTING_HARDCORE))
            return;
        namespace B = NaxxChallenge::UnbrokenSoul;
        auto source = B::ReputationSource::Unknown;
        // Explicit source mapping; no guessing from faction or amount.
        if (context.SourceId)
        {
            if (context.Kind == ReputationRewardKind::Quest) source = B::ReputationSource::Quest;
            else if (context.Kind == ReputationRewardKind::Creature) source = B::ReputationSource::Creature;
            else if (context.Kind == ReputationRewardKind::Spell) source = B::ReputationSource::Spell;
        }
        if (context.Kind == ReputationRewardKind::Administrative)
            source = B::ReputationSource::Administrative;
        auto const quotes = B::InspectReputationGain({source,true,incremental,true,false},amount);
        if (quotes)
            LOG_INFO("mod-challenge-modes", "Isolated boon reputation shadow: faction={} source={} incremental={} evaluated={} tier60={} tier70={} tier80={} (not applied)",
                faction,static_cast<uint32>(source),incremental,amount,(*quotes)[0],(*quotes)[1],(*quotes)[2]);
        else
            LOG_INFO("mod-challenge-modes", "Isolated boon reputation shadow: invalid evaluated amount (not applied)");
    }

    void OnPlayerObservedDurabilityLoss(Player const* player, uint8 source,
        double percent, bool inventory) override
    {
        if (!player || !DevelopmentEnrollmentRequested() ||
            snapshotSchemaState != SnapshotSchemaState::Ready ||
            !sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentBoonDurabilityDiagnostic", false) ||
            !player->GetSession() || player->GetSession()->GetSecurity() < SEC_GAMEMASTER ||
            player->GetSession()->IsSocketClosed() || player->GetSession()->IsLoggingOut() ||
            !player->IsInWorld())
            return;
#if NAXX_CHALLENGE_PLAYERBOTS_AVAILABLE
        if (sPlayerbotAIConfig.IsInRandomAccountList(player->GetSession()->GetAccountId()))
            return;
#endif
        auto const* cache = GetSnapshotCache(player);
        if (!cache || !cache->loaded.run ||
            !cache->loaded.run->lifecycle.contains(SETTING_HARDCORE))
            return;
        // No real tier selection or item mutation. Native wear, item stats,
        // preventative auras and minimum-one rounding remain untouched.
        auto const quotes = NaxxChallenge::UnbrokenSoul::InspectDurabilityLoss(source,percent);
        if (quotes)
            LOG_INFO("mod-challenge-modes", "Isolated boon durability shadow: source={} inventory={} native={} tier60={} tier70={} tier80={} (not applied)",
                uint32(source),inventory,percent,(*quotes)[0],(*quotes)[1],(*quotes)[2]);
        else
            LOG_INFO("mod-challenge-modes", "Isolated boon durability shadow: invalid native fraction (not applied)");
    }

    // Paired, process-local, staff-only trace. No cache mutation, SQL or grant.
    // A missing phase or lifecycle change must not be inferred as entitlement.
    void OnPlayerObservedXPLevelAttempt(Player const* player, uint64 attempt, uint8 source,
        uint8 oldLevel, uint32 requestedLevel, uint8 observedLevel, uint32 effectiveCap, uint8 phase, uint32 questId, bool selfIssuedQuest) override
    {
        if (!player || !attempt || phase > 4 || !DevelopmentEnrollmentRequested() ||
            snapshotSchemaState != SnapshotSchemaState::Ready ||
            !sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentXPAttemptDiagnostic", false) ||
            !player->GetSession() || player->GetSession()->GetSecurity() < SEC_GAMEMASTER ||
            player->GetSession()->IsSocketClosed() || player->GetSession()->IsLoggingOut() ||
            !player->IsInWorld() || player->GetLevel() != observedLevel ||
            !NaxxChallenge::MilestoneRewards::IsExpansionLevel(requestedLevel))
            return;
#if NAXX_CHALLENGE_PLAYERBOTS_AVAILABLE
        if (sPlayerbotAIConfig.IsInRandomAccountList(player->GetSession()->GetAccountId()))
            return;
#endif
        auto const* cache = GetSnapshotCache(player);
        if (!cache || !cache->loaded.run)
            return;
        namespace L = NaxxChallenge::LevelLifecycleObservation;
        L::Lifecycle images{};
        auto const& run = *cache->loaded.run;
        for (std::size_t i=0;i<NaxxChallenge::Rules.size();++i)
        {
            auto found=run.lifecycle.find(NaxxChallenge::Rules[i].slot);
            if(found==run.lifecycle.end()) continue;
            auto const& state=found->second;
            auto status=state.status==NaxxChallenge::RuleStatus::Active ? L::State::Active :
                state.status==NaxxChallenge::RuleStatus::Completed ? L::State::Completed : L::State::Failed;
            images[i]={status,state.endedAt,state.deathLevel.value_or(0)};
        }
        L::Step step{attempt,player->GetGUID().GetCounter(),source,oldLevel,requestedLevel,observedLevel,
            effectiveCap,questId,selfIssuedQuest,player->IsAlive()};
        if(phase==0)
            cache->levelLifecycleTrace.Begin(step,run.activatedAt,run.snapshot,images);
        else if(phase==4)
        {
            if(auto retained=cache->levelLifecycleTrace.Retained(step,run.activatedAt,run.snapshot,images))
                LOG_INFO("mod-challenge-modes", "Isolated XP return lifecycle: attempt={} observed={} active_before={} completed_at_boundary={} (not entitlement)",
                    attempt,uint32(observedLevel),retained->activeBefore,retained->completedAtBoundary);
        }
        else if(auto match=cache->levelLifecycleTrace.Finish(step,phase,run.activatedAt,run.snapshot,images))
            LOG_INFO("mod-challenge-modes", "Isolated matched milestone lifecycle: attempt={} active_before={} active_after={} completed_at_boundary={} (not entitlement)",
                attempt,match->activeBefore,match->unchangedActive,match->completedAtBoundary);
        for (auto const& [slot, state] : cache->loaded.run->lifecycle)
            LOG_INFO("mod-challenge-modes", "Isolated XP attempt diagnostic: attempt={} phase={} source={} old={} requested={} observed={} cap={} quest={} self_issued={} rule={} lifecycle={} alive={} (not entitlement)",
                attempt, uint32(phase), uint32(source), uint32(oldLevel), requestedLevel, uint32(observedLevel),
                effectiveCap, questId, selfIssuedQuest, static_cast<uint32>(slot), static_cast<uint32>(state.status), player->IsAlive());
    }

    void OnPlayerObservedXPLevelStep(Player const* player, uint8 source, uint8 oldLevel,
        uint8 newLevel, uint32 effectiveCap, uint32 requiredXP, uint64 availableXP) override
    {
        if (!player || !DevelopmentEnrollmentRequested() ||
            snapshotSchemaState != SnapshotSchemaState::Ready ||
            !player->GetSession() || player->GetSession()->GetSecurity() < SEC_GAMEMASTER ||
            player->GetSession()->IsSocketClosed() || player->GetSession()->IsLoggingOut() ||
            !player->IsInWorld() || player->GetLevel() != newLevel ||
            !NaxxChallenge::MilestoneRewards::IsExpansionLevel(newLevel))
            return;
#if NAXX_CHALLENGE_PLAYERBOTS_AVAILABLE
        if (sPlayerbotAIConfig.IsInRandomAccountList(player->GetSession()->GetAccountId()))
            return;
#endif
        auto const* cache = GetSnapshotCache(player);
        if (!cache || !cache->loaded.run)
            return;
        auto const& states = cache->loaded.run->lifecycle;
        auto const it = states.find(SETTING_HARDCORE);
        if (it == states.end())
            return;
        using namespace NaxxChallenge::UnbrokenSoul;
        auto const status = InspectXPStep({source,oldLevel,newLevel,effectiveCap,requiredXP,
            availableXP,player->IsAlive() && it->second.status == NaxxChallenge::RuleStatus::Active});
        LOG_INFO("mod-challenge-modes", "Isolated XP step observation: old={} new={} source={} cap={} status={} (not entitlement)",
            uint32(oldLevel),uint32(newLevel),uint32(source),effectiveCap,static_cast<uint32>(status));
        // Separate opt-in for a disposable DB with the dormant milestone
        // schema applied. No revision has yet been accepted for delivery.
        // Never turn this diagnostic into an earned tier or reward grant.
        if (sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentLevelLedgerDiagnostic", false))
        {
            auto const diagnostic = NaxxChallenge::ReadLevelEvidenceDiagnostic(
                player->GetGUID().GetCounter(), *cache->loaded.run,
                static_cast<uint64>(GameTime::GetGameTime().count()), 0);
            LOG_INFO("mod-challenge-modes", "Isolated level ledger diagnostic: status={} rows={} (not entitlement)",
                static_cast<uint32>(diagnostic.status), uint32(diagnostic.count));
        }
    }
};
}
#endif

// Add all scripts in one
void AddSC_mod_challenge_modes()
{
    new ChallengeModes_WorldScript();
    new ChallengeSnapshotLoginScript();
#if defined(NAXX_CHALLENGE_LEVEL_OBSERVATION) && NAXX_CHALLENGE_LEVEL_OBSERVATION == 1
    new ChallengeEarnedXPObservationScript();
#endif
#if defined(NAXX_CHALLENGE_RECOVERY_PREVIEW) && NAXX_CHALLENGE_RECOVERY_PREVIEW == 1
    new ChallengeRecoveryPreviewScript();
#endif
    new ChallengePrivateShrineConfirmationScript();
    new gobject_challenge_modes();
    new ChallengeMode_Hardcore();
    new ChallengeMode_SemiHardcore();
    new ChallengeMode_SelfCrafted();
    new ChallengeMode_ItemQualityLevel();
    new ChallengeMode_SlowXpGain();
    new ChallengeMode_VerySlowXpGain();
    new ChallengeMode_QuestXpOnly();
    new ChallengeMode_IronMan();
}


#if defined(NAXX_CHALLENGE_TEST_FIXTURES) && NAXX_CHALLENGE_TEST_FIXTURES == 1
// Test-only seam, compiled only by the separate unit-test workflow.
// Never register a command, expose a packet, write a database row, or use
// this to enroll a live character.
void NaxxChallengeRegisterTestHooks()
{
    new ChallengeSnapshotLoginScript();
    new ChallengeMode_Hardcore();
    new ChallengeMode_SemiHardcore();
    new ChallengeMode_SelfCrafted();
    new ChallengeMode_ItemQualityLevel();
    new ChallengeMode_SlowXpGain();
    new ChallengeMode_VerySlowXpGain();
    new ChallengeMode_QuestXpOnly();
    new ChallengeMode_IronMan();
}

bool NaxxChallengeSeedTestSnapshot(Player* player, uint32 selected, uint32 failed, uint32 completed)
{
    using namespace NaxxChallenge;
    if (!player || !ValidSelection(selected) || ((failed | completed) & ~selected) || (failed & completed))
        return false;
    std::vector<RuleSnapshot> entries;
    std::map<ChallengeModeSettings, StoredRuleState> lifecycle;
    for (auto const& rule : Rules)
    {
        if (!(selected & Bit(rule.slot)))
            continue;
        RuleParameters params;
        if (rule.slot == SETTING_SLOW_XP_GAIN)
            params.xpMultiplier = 0.5f;
        if (rule.slot == SETTING_VERY_SLOW_XP_GAIN)
            params.xpMultiplier = 0.25f;
        entries.push_back({rule.slot, rule.handlerVersion, params});
        auto status = (failed & Bit(rule.slot)) ? RuleStatus::Failed :
            ((completed & Bit(rule.slot)) ? RuleStatus::Completed : RuleStatus::Active);
        lifecycle.emplace(rule.slot, StoredRuleState{status, status == RuleStatus::Active ? 0u : 2u,
            rule.slot == SETTING_HARDCORE && status == RuleStatus::Failed ?
                std::optional<uint8>{11} : std::nullopt});
    }
    auto snapshot = RunSnapshot::Create(std::move(entries));
    if (!snapshot)
        return false;
    StoredRun run{std::move(*snapshot), 1, std::move(lifecycle)};
    ApplySnapshotMaintenancePolicy(player, run);
    player->CustomData.Set(SnapshotCacheKey,
        new ChallengeSnapshotCache(LoadResult{LoadState::Loaded, std::move(run)}));
    return true;
}
#endif
