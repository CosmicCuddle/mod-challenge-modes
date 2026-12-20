#ifndef NAXXRAMAS_CHALLENGE_RUN_STORAGE_H
#define NAXXRAMAS_CHALLENGE_RUN_STORAGE_H

#include "ChallengeRunSnapshot.h"
#include "ChallengeHardcoreRecoveryPolicy.h"
#include "ChallengeLevelEvidenceRead.h"
#include "DatabaseEnv.h"
#include "ObjectMgr.h"
#include "SpellMgr.h"
#include "Trainer.h"
#include <algorithm>
#include <bit>
#include <limits>

namespace NaxxChallenge
{
// Journal foundation: not wired to service admission until durable save
// ordering, receipts, writer ownership and recovery authority are reviewed.
enum class PaymentService : uint8 { Vendor = 1, Trainer = 2, Flight = 3, Repair = 4 };
enum class PaymentFenceState { Clear, Pending, Unknown };
struct PaymentPreparation
{
    uint32 guid;
    PaymentService service;
    uint64 npcGuid;
    uint32 offerId;
    uint32 quantity;
    uint32 copper;
    uint32 balanceBefore;
    uint64 preparedAt;

    bool Valid() const
    {
        auto const kind = uint32(service);
        return guid && kind >= 1 && kind <= 4 && npcGuid && quantity && preparedAt &&
            (offerId || service == PaymentService::Repair) &&
            copper <= balanceBefore && balanceBefore <= 2147483646u;
    }
};

inline PaymentFenceState ReadPaymentFence(uint32 guid)
{
    if (!guid)
        return PaymentFenceState::Unknown;
    // COUNT yields a row even when no matching attempt exists. Never treat
    // an empty/failed query as an absent journal entry.
    auto result = CharacterDatabase.Query(
        "SELECT COUNT(*) FROM naxx_challenge_payment_attempt WHERE open_guid={}", guid);
    if (!result || result->Fetch()[0].IsNull())
        return PaymentFenceState::Unknown;
    auto const count = result->Fetch()[0].Get<uint64>();
    if (count > 1)
        return PaymentFenceState::Unknown;
    return count ? PaymentFenceState::Pending : PaymentFenceState::Clear;
}

inline bool AppendPaymentPreparation(CharacterDatabaseTransaction const& tx, PaymentPreparation const& record)
{
    if (!tx || !record.Valid())
        return false;
    tx->Append("INSERT INTO naxx_challenge_payment_attempt "
        "(guid,service_kind,npc_guid,offer_id,quantity,copper,balance_before,prepared_at) "
        "VALUES ({},{},{},{},{},{},{},{})", record.guid, uint32(record.service), record.npcGuid,
        record.offerId, record.quantity, record.copper, record.balanceBefore, record.preparedAt);
    // Caller must obtain a durable commit receipt and verify the exact
    // record before proceeding. A queued/asynchronous save is insufficient.
    return true;
}

static_assert(sizeof(float) == sizeof(std::uint32_t) && std::numeric_limits<float>::is_iec559);

// Admission checks the actual loaded native catalogue, not arbitrary IDs
// in a proposed revision. Do not re-admit an already frozen run at login:
// catalogue changes must not silently replace its captured classification.
inline bool ValidateNewRunOverrideCatalogue(RunSnapshot const& snapshot)
{
    auto const* rule = snapshot.Find(SETTING_COST_OF_LIVING);
    if (!rule)
        return true;
    if (!rule->parameters.costOfLiving || !rule->parameters.costOfLiving->Valid())
        return false;
    using namespace CostOfLiving;
    for (auto const& row : rule->parameters.costOfLiving->overrides)
    {
        auto const* npc = sObjectMgr->GetCreatureTemplate(row.npcEntry);
        if (!npc)
            return false;
        if (row.kind == OfferKind::Trainer)
        {
            auto const* trainer = sObjectMgr->GetTrainer(row.npcEntry);
            if (!trainer || !(npc->npcflag & UNIT_NPC_FLAG_TRAINER) ||
                !sSpellMgr->GetSpellInfo(row.offerId) || !trainer->GetSpell(row.offerId))
                return false;
            switch (trainer->GetTrainerType())
            {
                case Trainer::Type::Class:
                case Trainer::Type::Mount:
                case Trainer::Type::Tradeskill:
                    break;
                default:
                    return false; // No pet or unrecognised trainer overrides.
            }
        }
        else if (row.kind == OfferKind::Vendor)
        {
            auto const* list = sObjectMgr->GetNpcVendorItemList(row.npcEntry);
            if (!(npc->npcflag & UNIT_NPC_FLAG_VENDOR) || !sObjectMgr->GetItemTemplate(row.offerId) ||
                !list || !std::any_of(list->m_items.begin(), list->m_items.end(), [&](VendorItem const* item)
                    { return item && item->item == row.offerId; }))
                return false;
        }
        else
            return false;
    }
    return true;
}

// Append only; caller owns transaction, legacy settings mirror and commit receipt.
// Never call from a recurring gameplay hook. No automatic activation yet.
inline bool AppendNewRun(CharacterDatabaseTransaction const& tx, std::uint32_t guid,
    std::uint64_t activatedAt, RunSnapshot const& snapshot)
{
    if (!tx || !guid || !activatedAt || snapshot.Entries().empty() ||
        !ValidateNewRunOverrideCatalogue(snapshot))
        return false;

    tx->Append("INSERT INTO naxx_challenge_run (guid,schema_version,activated_at) VALUES ({},{},{})",
        guid, snapshot.SchemaVersion(), activatedAt);

    for (auto const& entry : snapshot.Entries())
    {
        // IDs and reward kind strings are exclusively from the internal catalogue.
        auto const& rule = *FindRule(entry.slot);
        auto const& p = entry.parameters;
        tx->Append("INSERT INTO naxx_challenge_rule "
            "(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount) "
            "VALUES ({},'{}',{},{},{},{})", guid, rule.id, entry.handlerVersion,
            std::bit_cast<std::uint32_t>(p.xpMultiplier), p.disableLevel, p.itemRewardAmount);

        if (p.costOfLiving)
        {
            auto const& q = p.costOfLiving->quarters;
            tx->Append("INSERT INTO naxx_challenge_cost_profile (guid,rule_id,riding_quarters,mount_quarters,class_quarters,profession_quarters,vendor_quarters,flight_quarters,repair_quarters) "
                "VALUES ({},'cost-of-living',{},{},{},{},{},{},{})", guid,
                uint32(q[0]), uint32(q[1]), uint32(q[2]), uint32(q[3]), uint32(q[4]), uint32(q[5]), uint32(q[6]));
            auto const& profile = *p.costOfLiving;
            for (auto const& row : profile.overrides)
                tx->Append("INSERT INTO naxx_challenge_cost_override "
                    "(guid,revision,entry_count,offer_kind,npc_entry,offer_id,category,reason) "
                    "VALUES ({},{},{},{},{},{},{},'{}')", guid, profile.classificationRevision,
                    uint32(profile.overrides.size()), uint32(row.kind), row.npcEntry, row.offerId,
                    uint32(row.category), row.reason); // Validated narrow ASCII by RunSnapshot::Create.
        }

        auto append = [&](std::string_view kind, MilestoneMap const& rewards)
        {
            for (auto const& [level, value] : rewards)
                tx->Append("INSERT INTO naxx_challenge_milestone "
                    "(guid,rule_id,level,reward_kind,reward_value) VALUES ({},'{}',{},'{}',{})",
                    guid, rule.id, static_cast<unsigned>(level), kind, value);
        };
        append("title", p.titles);
        append("talent", p.talents);
        append("item", p.items);
        append("achievement", p.achievements);
    }
    return true;
}

// Submit the new snapshot as an acknowledged transaction. The caller must
// serialize requests for this character and consume the returned callback.
// A false receipt may be ambiguous after a lost COMMIT; reload durable state
// before any retry. Never change Player Settings or grant gameplay on submission.
[[nodiscard]] inline std::optional<TransactionCallback> SubmitNewRun(
    std::uint32_t guid, std::uint64_t activatedAt, RunSnapshot const& snapshot)
{
    auto tx = CharacterDatabase.BeginTransaction();
    if (!AppendNewRun(tx, guid, activatedAt, snapshot))
        return std::nullopt;
    return CharacterDatabase.AsyncCommitTransaction(std::move(tx));
}

// A sentinel row distinguishes confirmed absence from a query error.
// Confirmed absence alone does not establish enrollment eligibility.
enum class LoadState { Unavailable, Absent, Invalid, Loaded };
enum class RuleStatus { Active, Failed, Completed };

struct StoredRuleState
{
    RuleStatus status;
    std::uint64_t endedAt;
    std::optional<std::uint8_t> deathLevel = std::nullopt;
};

struct StoredRun
{
    RunSnapshot snapshot;
    std::uint64_t activatedAt;
    std::map<ChallengeModeSettings, StoredRuleState> lifecycle;
    // Read-only diagnostic state until the verified delivery path is wired.
    HardcoreRecovery::State recoveryState = HardcoreRecovery::State::NotFailed;
    std::optional<HardcoreRecovery::RecoveryReceipt> recoveryReceipt = std::nullopt;
};

struct LoadResult
{
    LoadState state = LoadState::Unavailable;
    std::optional<StoredRun> run;
};

// Pinned native MySQL adapter aborts on missing table/column errors.
// Check the optional fixture schema BEFORE naming any table in a data query.
// This is a presence check, not full type/key validation or DDL locking.
// Never run this diagnostic during schema changes.
inline bool LevelEvidenceDiagnosticSchemaPresent()
{
    auto tables = CharacterDatabase.Query(
        "SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() "
        "AND engine='InnoDB' AND table_name IN ('naxx_challenge_run','naxx_challenge_rule',"
        "'naxx_challenge_hardcore_death','naxx_challenge_level_evidence')");
    if (!tables || tables->Fetch()[0].IsNull() || tables->Fetch()[0].Get<std::uint64_t>()!=4)
        return false;
    auto columns = CharacterDatabase.Query(
        "SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND ("
        "(table_name='naxx_challenge_run' AND column_name IN ('guid','activated_at')) OR "
        "(table_name='naxx_challenge_rule' AND column_name IN ('guid','rule_id','status','ended_at')) OR "
        "(table_name='naxx_challenge_hardcore_death' AND column_name IN ('guid','rule_id','death_level','died_at')) OR "
        "(table_name='naxx_challenge_level_evidence' AND column_name IN "
        "('guid','rule_id','level','catalogue_revision','run_activated_at','reached_at')))");
    return columns && !columns->Fetch()[0].IsNull() && columns->Fetch()[0].Get<std::uint64_t>()==16;
}

// Optional disposable diagnostic. Read the HC parent and its evidence in
// one statement, not a separate stale lifecycle query. The cached run is
// a consistency check only, not shared writer ownership or a proof source.
// No caller may use the result to award or revoke a boon.
inline UnbrokenSoul::LedgerRead ReadLevelEvidenceDiagnostic(std::uint32_t guid,
    StoredRun const& expected, std::uint64_t observedAt, std::uint32_t reviewedRevision)
{
    using namespace UnbrokenSoul;
    using L = HardcoreRecovery::RuleLifecycle;
    using S = LedgerStatus;
    auto const hc = expected.lifecycle.find(SETTING_HARDCORE);
    if (!guid || hc == expected.lifecycle.end() ||
        (hc->second.status != RuleStatus::Active && hc->second.status != RuleStatus::Failed))
        return {S::Invalid};
    auto const& state = hc->second;
    auto const lifecycle = state.status == RuleStatus::Active ? L::Active : L::Failed;
    if (!LevelEvidenceDiagnosticSchemaPresent())
        return {S::Unavailable};
    auto result = CharacterDatabase.Query(
        "SELECT h.guid,h.activated_at,r.rule_id,r.status,r.ended_at,d.death_level,d.died_at,"
        "e.guid,e.rule_id,e.level,e.catalogue_revision,e.run_activated_at,e.reached_at "
        "FROM (SELECT {} AS guid) requested "
        "LEFT JOIN naxx_challenge_run h ON h.guid=requested.guid "
        "LEFT JOIN naxx_challenge_rule r ON r.guid=requested.guid AND r.rule_id='hardcore' "
        "LEFT JOIN naxx_challenge_hardcore_death d ON d.guid=requested.guid AND d.rule_id='hardcore' "
        "LEFT JOIN naxx_challenge_level_evidence e ON e.guid=requested.guid AND e.rule_id='hardcore' "
        "ORDER BY e.level LIMIT 4",guid);
    if (!result)
        return {S::Unavailable};
    if (!result->GetRowCount() || result->GetRowCount()>3)
        return {S::Invalid};
    std::vector<LevelLedgerColumns> rows;
    rows.reserve(result->GetRowCount());
    do
    {
        auto const* f = result->Fetch();
        if (f[0].IsNull() || f[0].Get<std::uint32_t>()!=guid ||
            f[1].IsNull() || f[1].Get<std::uint64_t>()!=expected.activatedAt ||
            f[2].IsNull() || f[2].Get<std::string>()!="hardcore" || f[3].IsNull() ||
            f[3].Get<std::string>()!=(lifecycle==L::Active?"active":"failed"))
            return {S::Invalid};
        if (lifecycle==L::Active)
        {
            if (state.endedAt || state.deathLevel || !f[4].IsNull() ||
                !f[5].IsNull() || !f[6].IsNull())
                return {S::Invalid};
        }
        else if (!state.endedAt || !state.deathLevel || !*state.deathLevel ||
            f[4].IsNull() || f[4].Get<std::uint64_t>()!=state.endedAt ||
            f[5].IsNull() || f[5].Get<std::uint32_t>()!=*state.deathLevel ||
            f[6].IsNull() || f[6].Get<std::uint64_t>()!=state.endedAt)
            return {S::Invalid};
        LevelLedgerColumns row;
        if (!f[7].IsNull()) row.guid=f[7].Get<std::uint32_t>();
        if (!f[8].IsNull()) row.ruleId=f[8].Get<std::string>();
        if (!f[9].IsNull()) row.level=f[9].Get<std::uint32_t>();
        if (!f[10].IsNull()) row.revision=f[10].Get<std::uint32_t>();
        if (!f[11].IsNull()) row.activatedAt=f[11].Get<std::uint64_t>();
        if (!f[12].IsNull()) row.reachedAt=f[12].Get<std::uint64_t>();
        rows.push_back(std::move(row));
    } while (result->NextRow());
    return InspectLevelLedger({guid,"hardcore",expected.activatedAt,lifecycle,state.endedAt,observedAt},
        reviewedRevision,rows);
}

inline LoadResult LoadRun(std::uint32_t guid)
{
    if (!guid)
        return {LoadState::Invalid, std::nullopt};

    auto result = CharacterDatabase.Query(
        "SELECT h.schema_version,h.activated_at,r.rule_id,r.handler_version,"
        "r.xp_multiplier_bits,r.disable_level,r.item_reward_amount,r.status,r.ended_at,"
        "m.level,m.reward_kind,m.reward_value,d.death_level,d.died_at,"
        "p.guid,p.rule_id,p.riding_quarters,p.mount_quarters,p.class_quarters,p.profession_quarters,p.vendor_quarters,p.flight_quarters,p.repair_quarters,"
        "hc.guid,hc.death_level,hc.died_at,hc.accepted_at,hc.phase,hc.delivered_at "
        "FROM (SELECT {} AS guid) requested "
        "LEFT JOIN naxx_challenge_run h ON h.guid=requested.guid "
        "LEFT JOIN naxx_challenge_rule r ON r.guid=h.guid "
        "LEFT JOIN naxx_challenge_milestone m ON m.guid=r.guid AND m.rule_id=r.rule_id "
        "LEFT JOIN naxx_challenge_hardcore_death d ON d.guid=r.guid AND d.rule_id=r.rule_id "
        "LEFT JOIN naxx_challenge_cost_profile p ON p.guid=h.guid "
        "LEFT JOIN naxx_challenge_hardcore_recovery hc ON hc.guid=requested.guid", guid);
    if (!result)
        return {};

    auto invalid = []() -> LoadResult { return {LoadState::Invalid, std::nullopt}; };
    auto receiptColumns = [](Field const* f) -> HardcoreRecovery::ReceiptColumns
    {
        HardcoreRecovery::ReceiptColumns row;
        if (!f[23].IsNull()) row.guid = f[23].Get<std::uint32_t>();
        if (!f[24].IsNull()) row.level = f[24].Get<std::uint32_t>();
        if (!f[25].IsNull()) row.diedAt = f[25].Get<std::uint64_t>();
        if (!f[26].IsNull()) row.acceptedAt = f[26].Get<std::uint64_t>();
        if (!f[27].IsNull()) row.phase = f[27].Get<std::uint32_t>();
        if (!f[28].IsNull()) row.deliveredAt = f[28].Get<std::uint64_t>();
        return row;
    };
    auto const receiptRow = receiptColumns(result->Fetch());
    auto const decoded = HardcoreRecovery::DecodeReceipt(guid, receiptRow);
    if (!decoded.valid)
        return invalid();
    if (result->Fetch()[0].IsNull())
        return result->GetRowCount() == 1 && !decoded.receipt
            ? LoadResult{LoadState::Absent, std::nullopt}
            : invalid();

    std::uint64_t activatedAt = 0;
    auto const schemaVersion = result->Fetch()[0].Get<std::uint32_t>();
    if (schemaVersion != RunSnapshot::LegacySchemaVersion && schemaVersion != RunSnapshot::PricingSchemaVersion &&
        schemaVersion != RunSnapshot::OverrideSchemaVersion)
        return invalid();
    bool const hasPricingRow = !result->Fetch()[14].IsNull();
    if (hasPricingRow != (schemaVersion != RunSnapshot::LegacySchemaVersion))
        return invalid();
    std::map<ChallengeModeSettings, RuleSnapshot> entries;
    std::map<ChallengeModeSettings, StoredRuleState> lifecycle;
    do
    {
        auto const* f = result->Fetch();
        if (receiptColumns(f) != receiptRow)
            return invalid();
        if (f[0].Get<std::uint32_t>() != schemaVersion ||
            !f[1].Get<std::uint64_t>() || f[2].IsNull())
            return invalid();

        if (activatedAt && activatedAt != f[1].Get<std::uint64_t>())
            return invalid();
        activatedAt = f[1].Get<std::uint64_t>();

        auto const* rule = FindRule(f[2].Get<std::string>());
        if (!rule)
            return invalid();

        auto version = f[3].Get<std::uint32_t>();
        auto bits = f[4].Get<std::uint32_t>();
        auto disableLevel = f[5].Get<std::uint32_t>();
        auto itemCount = f[6].Get<std::uint32_t>();
        std::string status = f[7].Get<std::string>();
        RuleStatus ruleStatus;
        if (status == "active") ruleStatus = RuleStatus::Active;
        else if (status == "failed") ruleStatus = RuleStatus::Failed;
        else if (status == "completed") ruleStatus = RuleStatus::Completed;
        else return invalid();

        std::uint64_t endedAt = f[8].IsNull() ? 0 : f[8].Get<std::uint64_t>();
        if ((ruleStatus == RuleStatus::Active && !f[8].IsNull()) ||
            (ruleStatus != RuleStatus::Active && (f[8].IsNull() || endedAt < activatedAt)))
            return invalid();

        std::optional<std::uint8_t> deathLevel;
        if (!f[12].IsNull() || !f[13].IsNull())
        {
            if (rule->slot != SETTING_HARDCORE || ruleStatus != RuleStatus::Failed ||
                f[12].IsNull() || f[13].IsNull() || !f[12].Get<std::uint8_t>() ||
                f[13].Get<std::uint64_t>() != endedAt)
                return invalid();
            deathLevel = f[12].Get<std::uint8_t>();
        }
        if (rule->slot == SETTING_HARDCORE && ruleStatus == RuleStatus::Failed && !deathLevel)
            return invalid(); // No recovery or revival based on an unknown death level.

        std::optional<CostOfLiving::Profile> pricing;
        if (rule->slot == SETTING_COST_OF_LIVING)
        {
            if (!hasPricingRow || f[15].IsNull() || f[15].Get<std::string>() != "cost-of-living" ||
                ruleStatus != RuleStatus::Active)
                return invalid();
            CostOfLiving::Profile profile;
            for (std::size_t i = 0; i < CostOfLiving::CategoryCount; ++i)
            {
                if (f[16+i].IsNull())
                    return invalid();
                auto const rate = f[16+i].Get<std::uint32_t>();
                if (rate < CostOfLiving::MinQuarters || rate > CostOfLiving::MaxQuarters)
                    return invalid();
                profile.quarters[i] = static_cast<std::uint8_t>(rate);
            }
            pricing = profile;
        }

        auto [it, fresh] = entries.try_emplace(rule->slot, RuleSnapshot{rule->slot, version, {}});
        auto& p = it->second.parameters;
        if (fresh)
        {
            p.xpMultiplier = std::bit_cast<float>(bits);
            p.disableLevel = disableLevel;
            p.itemRewardAmount = itemCount;
            p.costOfLiving = pricing;
            lifecycle.emplace(rule->slot, StoredRuleState{ruleStatus, endedAt, deathLevel});
        }
        else if (it->second.handlerVersion != version ||
            std::bit_cast<std::uint32_t>(p.xpMultiplier) != bits ||
            p.disableLevel != disableLevel || p.itemRewardAmount != itemCount ||
            lifecycle.at(rule->slot).status != ruleStatus ||
            lifecycle.at(rule->slot).endedAt != endedAt ||
            lifecycle.at(rule->slot).deathLevel != deathLevel)
            return invalid();

        if (f[9].IsNull())
        {
            if (!fresh || !f[10].IsNull() || !f[11].IsNull())
                return invalid();
            continue;
        }
        if (f[10].IsNull() || f[11].IsNull())
            return invalid();
        auto kind = f[10].Get<std::string>();
        MilestoneMap* target = nullptr;
        if (kind == "title") target = &p.titles;
        else if (kind == "talent") target = &p.talents;
        else if (kind == "item") target = &p.items;
        else if (kind == "achievement") target = &p.achievements;
        else return invalid();
        if (!target->emplace(f[9].Get<std::uint8_t>(), f[11].Get<std::uint32_t>()).second)
            return invalid();
    } while (result->NextRow());

    // Query separately to avoid a milestone x override Cartesian product.
    // The sentinel distinguishes a genuinely empty set from a failed query.
    auto overrides = CharacterDatabase.Query(
        "SELECT o.guid,o.revision,o.entry_count,o.offer_kind,o.npc_entry,o.offer_id,o.category,o.reason "
        "FROM (SELECT {} AS guid) requested LEFT JOIN naxx_challenge_cost_override o ON o.guid=requested.guid "
        "ORDER BY o.offer_kind,o.npc_entry,o.offer_id", guid);
    if (!overrides)
        return {};
    bool const hasOverrides = !overrides->Fetch()[0].IsNull();
    if (hasOverrides != (schemaVersion == RunSnapshot::OverrideSchemaVersion))
        return invalid();
    if (hasOverrides)
    {
        auto it = entries.find(SETTING_COST_OF_LIVING);
        if (it == entries.end() || !it->second.parameters.costOfLiving ||
            overrides->GetRowCount() > CostOfLiving::MaxClassificationOverrides)
            return invalid();
        auto& profile = *it->second.parameters.costOfLiving;
        auto const count = overrides->GetRowCount();
        do
        {
            auto const* f = overrides->Fetch();
            for (std::size_t i = 0; i < 8; ++i)
                if (f[i].IsNull())
                    return invalid();
            auto const revision = f[1].Get<std::uint32_t>();
            auto const kind = f[3].Get<std::uint32_t>();
            auto const category = f[6].Get<std::uint32_t>();
            if (f[0].Get<std::uint32_t>() != guid || !revision ||
                f[2].Get<std::uint32_t>() != count ||
                (profile.classificationRevision && profile.classificationRevision != revision) ||
                (kind != 1 && kind != 2) || category >= CostOfLiving::CategoryCount)
                return invalid();
            profile.classificationRevision = revision;
            profile.overrides.push_back({static_cast<CostOfLiving::OfferKind>(kind),
                f[4].Get<std::uint32_t>(), f[5].Get<std::uint32_t>(),
                static_cast<CostOfLiving::Category>(category), f[7].Get<std::string>()});
        } while (overrides->NextRow());
        if (!profile.Valid() || profile.overrides.size() != count)
            return invalid();
    }
    else if (overrides->GetRowCount() != 1)
        return invalid();

    std::vector<RuleSnapshot> ordered;
    for (auto& [slot, entry] : entries)
        ordered.push_back(std::move(entry));
    auto snapshot = RunSnapshot::Create(std::move(ordered));
    if (!snapshot || snapshot->SchemaVersion() != schemaVersion)
        return invalid();
    // Evaluate only the original failed lifecycle/death record from the
    // same query, not the character's current level or any mutable flag.
    auto const hardcore = lifecycle.find(SETTING_HARDCORE);
    auto hcLifecycle = HardcoreRecovery::RuleLifecycle::Absent;
    std::uint64_t endedAt = 0;
    std::optional<HardcoreRecovery::DeathEvidence> death;
    if (hardcore != lifecycle.end())
    {
        auto const& state = hardcore->second;
        endedAt = state.endedAt;
        switch (state.status)
        {
            case RuleStatus::Active: hcLifecycle = HardcoreRecovery::RuleLifecycle::Active; break;
            case RuleStatus::Failed: hcLifecycle = HardcoreRecovery::RuleLifecycle::Failed; break;
            case RuleStatus::Completed: hcLifecycle = HardcoreRecovery::RuleLifecycle::Completed; break;
        }
        if (state.deathLevel)
            death = HardcoreRecovery::DeathEvidence{*state.deathLevel, endedAt};
    }
    auto const recovery = HardcoreRecovery::Evaluate(hcLifecycle, endedAt, death, decoded.receipt);
    if (recovery == HardcoreRecovery::State::Invalid)
        return invalid();
    return {LoadState::Loaded, StoredRun{std::move(*snapshot), activatedAt, std::move(lifecycle),
        recovery, decoded.receipt}};
}
}
#endif
