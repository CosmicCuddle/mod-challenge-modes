#ifndef NAXXRAMAS_CHALLENGE_MILESTONE_REWARD_POLICY_H
#define NAXXRAMAS_CHALLENGE_MILESTONE_REWARD_POLICY_H

#include "ChallengeHardcoreRecoveryPolicy.h"
#include <array>
#include <string_view>

namespace NaxxChallenge::MilestoneRewards
{
using HardcoreRecovery::RuleLifecycle;

// New achievement catalogue only; never rewrites existing configured
// milestones, historical achievements, talents, items or title claims.
constexpr bool IsExpansionLevel(std::uint32_t level)
{
    return level == 60 || level == 70 || level == 80;
}

// Owner-approved level milestone identities; isolated policy only.
// No DBC load, native grant, persistence or exclusive ownership authority.
struct LevelAsset
{
    std::uint32_t level, achievementId, titleId, titleBit;
};
inline constexpr std::array<LevelAsset, 3> LevelAssets{{
    {60, 6300, 178, 143},
    {70, 6301, 179, 144},
    {80, 6302, 180, 145}
}};
// Dedicated future titles cannot enter generic isolated claim replay;
// they have separate Hardcore lifecycle and exclusive ownership rules.
constexpr bool IsDedicatedCandidateTitle(std::uint32_t id)
{
    for (auto const& asset:LevelAssets)
        if (asset.titleId==id) return true;
    return false;
}
constexpr LevelAsset const* FindLevelAsset(std::uint32_t level)
{
    for (auto const& asset : LevelAssets)
        if (asset.level == level)
            return &asset;
    return nullptr;
}
constexpr bool MatchesLevelAsset(std::uint32_t level, std::uint32_t achievementId,
    std::uint32_t titleId, std::uint32_t titleBit)
{
    auto asset = FindLevelAsset(level);
    return asset && asset->achievementId == achievementId &&
        asset->titleId == titleId && asset->titleBit == titleBit;
}
static_assert(MatchesLevelAsset(60, 6300, 178, 143));
static_assert(MatchesLevelAsset(70, 6301, 179, 144));
static_assert(MatchesLevelAsset(80, 6302, 180, 145));
static_assert(!MatchesLevelAsset(59, 6300, 178, 143));
static_assert(!MatchesLevelAsset(60, 6301, 178, 143));
static_assert(!MatchesLevelAsset(60, 6300, 179, 143));
static_assert(!MatchesLevelAsset(60, 6300, 178, 144));

struct LevelEvidence
{
    std::uint32_t level;
    std::uint64_t runActivatedAt, reachedAt;
    bool exactVerifiedLevelEvent;
    bool progressionPermitsMilestone;
    bool continuouslyQualified;
    RuleLifecycle lifecycleAtEvent;
};
constexpr bool MayRecordLevel(LevelEvidence const& evidence)
{
    return IsExpansionLevel(evidence.level) && evidence.runActivatedAt &&
        evidence.reachedAt >= evidence.runActivatedAt &&
        evidence.exactVerifiedLevelEvent && evidence.progressionPermitsMilestone &&
        evidence.continuouslyQualified && evidence.lifecycleAtEvent == RuleLifecycle::Active;
}

// Dedicated future Hardcore-only titles must be collision-reviewed across
// CharTitles bit indices and every native/custom grant source. Never reuse
// an unrelated title simply because its ID is present in a reward claim.
enum class TitleAction { LeaveUntouched, HoldForReview, Grant, Keep, Revoke };
struct TitleEvidence
{
    bool hardcoreOnly;
    bool exclusiveReviewedIdentity;
    bool durableStateVerified;
    bool earnedClaim;
    bool currentlyOwned;
    RuleLifecycle hardcore;
};
constexpr TitleAction PlanTitle(TitleEvidence const& evidence)
{
    if (!evidence.hardcoreOnly)
        return TitleAction::LeaveUntouched;
    if (!evidence.exclusiveReviewedIdentity || !evidence.durableStateVerified)
        return TitleAction::HoldForReview;
    switch (evidence.hardcore)
    {
        case RuleLifecycle::Failed:
            // Death is the revocation authority, not optional recovery.
            // No restoration even with a previously earned achievement.
            return evidence.currentlyOwned ? TitleAction::Revoke : TitleAction::LeaveUntouched;
        case RuleLifecycle::Active:
            if (!evidence.earnedClaim)
                return evidence.currentlyOwned ? TitleAction::HoldForReview : TitleAction::LeaveUntouched;
            return evidence.currentlyOwned ? TitleAction::Keep : TitleAction::Grant;
        case RuleLifecycle::Completed:
        case RuleLifecycle::Absent:
            // Future Hardcore must not end at the first expansion cap.
            // Do not infer historical eligibility or remove unknown assets.
            return evidence.currentlyOwned || evidence.earnedClaim
                ? TitleAction::HoldForReview : TitleAction::LeaveUntouched;
    }
    return TitleAction::HoldForReview;
}


// The client owns title bits, not DBC IDs. Bit zero is the native
// no-current-title sentinel and is not suitable for a dedicated new title.
constexpr bool IsUsableTitleBit(std::uint32_t bit, std::uint32_t capacity)
{
    return bit > 0 && bit < capacity;
}

struct TitleCollisionEvidence
{
    std::uint32_t expectedId, expectedBit, loadedId, loadedBit, bitCapacity;
    std::uint32_t matchingLoadedBits;
    bool achievementRewardReference, questRewardReference, otherChallengeReference;
};

constexpr bool PassesLoadedTitleCollisionScreen(TitleCollisionEvidence const& e)
{
    return e.expectedId && e.expectedId == e.loadedId &&
        e.expectedBit == e.loadedBit && IsUsableTitleBit(e.loadedBit,e.bitCapacity) &&
        e.matchingLoadedBits == 1 && !e.achievementRewardReference &&
        !e.questRewardReference && !e.otherChallengeReference;
}
// A passing screen is NOT exclusive ownership approval. External script,
// module, historical configuration, SQL and client asset review remain required.


// Only the dedicated catalogue may enter this planner. A matching identity
// does not replace independent loaded-asset and durable lifecycle review.
constexpr TitleAction PlanLevelTitle(std::uint32_t level, std::uint32_t achievementId,
    TitleCollisionEvidence const& collision, TitleEvidence const& evidence)
{
    if (!evidence.hardcoreOnly)
        return TitleAction::LeaveUntouched;
    if (!MatchesLevelAsset(level, achievementId, collision.expectedId,
            collision.expectedBit) || !PassesLoadedTitleCollisionScreen(collision))
        return TitleAction::HoldForReview;
    return PlanTitle(evidence);
}
namespace LevelTitlePolicyChecks
{
constexpr TitleCollisionEvidence clean{178,143,178,143,192,1,false,false,false};
constexpr TitleEvidence active{true,true,true,true,false,RuleLifecycle::Active};
constexpr TitleEvidence failed{true,true,true,true,true,RuleLifecycle::Failed};
static_assert(PlanLevelTitle(60,6300,clean,active) == TitleAction::Grant);
static_assert(PlanLevelTitle(60,6300,clean,failed) == TitleAction::Revoke);
static_assert(PlanLevelTitle(70,6300,clean,failed) == TitleAction::HoldForReview);
static_assert(PlanLevelTitle(60,6301,clean,failed) == TitleAction::HoldForReview);
static_assert(PlanLevelTitle(60,6300,{178,143,178,144,192,1,false,false,false},failed) == TitleAction::HoldForReview);
static_assert(PlanLevelTitle(60,6300,{178,143,178,143,192,2,false,false,false},failed) == TitleAction::HoldForReview);
static_assert(PlanLevelTitle(60,6300,{178,143,178,143,192,1,true,false,false},failed) == TitleAction::HoldForReview);
static_assert(PlanLevelTitle(60,6300,clean,{true,true,true,true,false,RuleLifecycle::Failed}) == TitleAction::LeaveUntouched);
static_assert(PlanLevelTitle(60,6300,clean,{false,true,true,true,true,RuleLifecycle::Failed}) == TitleAction::LeaveUntouched);
static_assert(PlanLevelTitle(60,6300,clean,{true,true,false,true,true,RuleLifecycle::Failed}) == TitleAction::HoldForReview);
}


// Read-only delivery classification. Receipt and native observations must
// be independently authenticated by the shared writer, not caller guesses.
// Historical entitlement is independent of current Hardcore lifecycle.
enum class AchievementDelivery { HoldForReview, Pending, AwaitReconciliation, Delivered };
enum class AchievementReceipt { Unknown, NoCommittedEffect, Committed };
struct AchievementDeliveryEvidence
{
    std::uint32_t level, achievementId;
    bool verifiedEarnedClaim, reviewedLoadedAsset, verifiedWriterObservation;
    AchievementReceipt receipt;
    bool nativeHasAchievement, nativeRefused;
};
constexpr AchievementDelivery InspectAchievementDelivery(AchievementDeliveryEvidence const& e)
{
    using D = AchievementDelivery;
    auto asset = FindLevelAsset(e.level);
    if (!asset || asset->achievementId != e.achievementId ||
        !e.verifiedEarnedClaim || !e.reviewedLoadedAsset ||
        !e.verifiedWriterObservation || e.nativeRefused)
        return D::HoldForReview;
    switch (e.receipt)
    {
        case AchievementReceipt::Unknown: return D::HoldForReview;
        case AchievementReceipt::NoCommittedEffect:
            return e.nativeHasAchievement ? D::HoldForReview : D::Pending;
        case AchievementReceipt::Committed:
            return e.nativeHasAchievement ? D::Delivered : D::AwaitReconciliation;
    }
    return D::HoldForReview;
}
namespace AchievementDeliveryChecks
{
using D = AchievementDelivery;
using R = AchievementReceipt;
static_assert(InspectAchievementDelivery({60,6300,true,true,true,R::NoCommittedEffect,false,false}) == D::Pending);
static_assert(InspectAchievementDelivery({60,6300,true,true,true,R::Committed,true,false}) == D::Delivered);
static_assert(InspectAchievementDelivery({60,6300,true,true,true,R::Committed,false,false}) == D::AwaitReconciliation);
static_assert(InspectAchievementDelivery({60,6300,true,true,true,R::NoCommittedEffect,true,false}) == D::HoldForReview);
static_assert(InspectAchievementDelivery({60,6300,true,true,true,R::Unknown,false,false}) == D::HoldForReview);
static_assert(InspectAchievementDelivery({60,6300,true,true,true,R::Committed,true,true}) == D::HoldForReview);
static_assert(InspectAchievementDelivery({60,6301,true,true,true,R::Committed,true,false}) == D::HoldForReview);
static_assert(InspectAchievementDelivery({60,6300,false,true,true,R::Committed,true,false}) == D::HoldForReview);
static_assert(InspectAchievementDelivery({60,6300,true,false,true,R::Committed,true,false}) == D::HoldForReview);
static_assert(InspectAchievementDelivery({60,6300,true,true,false,R::Committed,true,false}) == D::HoldForReview);

constexpr bool ExhaustiveDeliveryClassification()
{
    unsigned pending=0, delivered=0, reconcile=0, held=0;
    for (auto const& asset : LevelAssets)
        for (unsigned receipt=0; receipt<4; ++receipt)
            for (unsigned mask=0; mask<32; ++mask)
            {
                auto bit=[mask](unsigned n){return (mask & (1u<<n)) != 0;};
                auto actual=InspectAchievementDelivery({asset.level,asset.achievementId,
                    bit(0),bit(1),bit(2),static_cast<R>(receipt),bit(3),bit(4)});
                auto expected=D::HoldForReview;
                if (mask==7 && receipt==1) expected=D::Pending;
                if (mask==7 && receipt==2) expected=D::AwaitReconciliation;
                if (mask==15 && receipt==2) expected=D::Delivered;
                if (actual!=expected) return false;
                pending+=actual==D::Pending;
                delivered+=actual==D::Delivered;
                reconcile+=actual==D::AwaitReconciliation;
                held+=actual==D::HoldForReview;
            }
    return pending==3 && delivered==3 && reconcile==3 && held==375;
}
static_assert(ExhaustiveDeliveryClassification());
}

// Read-only structural classification of existing evidence. This is NOT
// authorization to award, revoke, backfill or trust a database row. The
// caller must separately verify the catalogue and original event source.
enum class StoredEvidenceStatus { Invalid, HoldForReview, StructurallyConsistent };

struct StoredRunContext
{
    std::uint64_t guid;
    std::string_view ruleId;
    std::uint64_t activatedAt;
    RuleLifecycle lifecycle;
    std::uint64_t endedAt;
    std::uint64_t observedAt;
};

struct StoredEventIdentity
{
    std::uint64_t guid;
    std::string_view ruleId;
    std::uint64_t catalogueRevision;
    std::uint64_t runActivatedAt;
    std::uint64_t eventAt;
};

constexpr StoredEvidenceStatus InspectStoredEvent(StoredRunContext const& run,
    StoredEventIdentity const& row, std::uint32_t reviewedRevision)
{
    constexpr auto invalid = StoredEvidenceStatus::Invalid;
    constexpr auto hold = StoredEvidenceStatus::HoldForReview;
    if (!run.guid || run.guid > UINT32_MAX || row.guid != run.guid ||
        run.ruleId.empty() || run.ruleId.size() > 64 || row.ruleId != run.ruleId ||
        !run.activatedAt || row.runActivatedAt != run.activatedAt ||
        !row.catalogueRevision || row.catalogueRevision > UINT32_MAX ||
        row.eventAt < run.activatedAt || row.eventAt > run.observedAt)
        return invalid;

    switch (run.lifecycle)
    {
        case RuleLifecycle::Active:
            if (run.endedAt)
                return invalid;
            break;
        case RuleLifecycle::Failed:
        case RuleLifecycle::Completed:
            if (!run.endedAt || run.endedAt < run.activatedAt ||
                run.endedAt > run.observedAt || row.eventAt > run.endedAt)
                return invalid;
            // Whole-second timestamps cannot prove the order of these events.
            if (row.eventAt == run.endedAt)
                return hold;
            break;
        case RuleLifecycle::Absent:
        default:
            return invalid;
    }
    if (!reviewedRevision || row.catalogueRevision != reviewedRevision ||
        row.eventAt == run.activatedAt)
        return hold;

    return StoredEvidenceStatus::StructurallyConsistent;
}

constexpr StoredEvidenceStatus InspectStoredLevel(StoredRunContext const& run,
    StoredEventIdentity const& row, std::uint32_t level,
    std::uint32_t reviewedRevision)
{
    if (!IsExpansionLevel(level))
        return StoredEvidenceStatus::Invalid;
    return InspectStoredEvent(run, row, reviewedRevision);
}

struct StoredRaidIdentity
{
    std::string_view raidKey;
    std::uint32_t expansion;
    std::array<std::uint8_t,32> evidenceDigest;
};

constexpr StoredEvidenceStatus InspectStoredRaid(StoredRunContext const& run,
    StoredEventIdentity const& row, StoredRaidIdentity const& raid,
    std::uint32_t reviewedRevision, std::string_view reviewedRaidKey,
    std::uint32_t reviewedExpansion)
{
    constexpr auto invalid = StoredEvidenceStatus::Invalid;
    if (run.ruleId != "hardcore" || raid.raidKey.empty() ||
        raid.raidKey.size() > 64 || raid.expansion > 2)
        return invalid;
    bool anyDigestByte = false;
    for (auto byte : raid.evidenceDigest)
        if (byte)
            anyDigestByte = true;
    if (!anyDigestByte)
        return invalid;

    auto status = InspectStoredEvent(run, row, reviewedRevision);
    if (status == invalid)
        return status;
    if (reviewedRaidKey.empty() || raid.raidKey != reviewedRaidKey ||
        raid.expansion != reviewedExpansion)
        return StoredEvidenceStatus::HoldForReview;
    // A nonzero digest is merely a reference, not verified completion proof.
    return status;
}



// Native post-credit observation: not a player's completion proof. The
// core callback can fire without an updated mask, and normalized credit
// difficulty can differ from the actual instance difficulty.
struct EncounterCreditObservation
{
    std::uint32_t mapId, actualDifficulty, creditDifficulty, instanceId;
    std::uint32_t matchingRows, encounterId, encounterIndex, completedMask;
    bool isRaid, sourceInExactInstance, maskUpdated;
};
constexpr bool IsCandidateEncounterCredit(EncounterCreditObservation const& e)
{
    return e.mapId && e.actualDifficulty <= 3 && e.creditDifficulty <= 3 &&
        e.instanceId && e.isRaid && e.sourceInExactInstance && e.maskUpdated &&
        e.matchingRows == 1 && e.encounterId && e.encounterIndex < 32 &&
        (e.completedMask & (std::uint32_t{1} << e.encounterIndex)) != 0;
}

// Representative source-pinned Molten Core scripted credit. IDs are the
// base SQL and native script identity, not an approved effective catalogue.
// No expected encounterIndex is guessed from the script's boss index (8).
// DONE corroborates the observation; it does not prove a live transition.
constexpr bool IsMajordomoSurrenderCandidate(EncounterCreditObservation const& e,
    std::uint32_t sourceEntry, bool nativeKillCredit, bool registeredBossGuid,
    bool scriptDone)
{
    return IsCandidateEncounterCredit(e) && e.mapId == 409 &&
        e.encounterId == 671 && sourceEntry == 12018 && nativeKillCredit &&
        registeredBossGuid && scriptDone;
}

// Candidate completion proof for ONE reviewed encounter scope. This does
// not choose which encounters, difficulty, lockout or participation policy
// is required. Callers must not manufacture a reviewed catalogue or flags.
// No reward/receipt authority and no automatic historical reconstruction.
struct RaidProofScope
{
    std::string_view raidKey;
    std::uint32_t catalogueRevision, expansion, mapId, difficulty, instanceId;
    std::uint64_t instanceGeneration;
    constexpr bool operator==(RaidProofScope const&) const = default;
};

struct RaidProofRequest
{
    RaidProofScope scope;
    std::uint32_t guid;
    std::uint64_t runActivatedAt, requiredEncounterBits;
    bool reviewedCatalogue, verifiedLifecycleOrdering;
};

struct EncounterProof
{
    RaidProofScope scope;
    std::uint32_t guid, encounterIndex;
    std::uint64_t runActivatedAt, orderedEvent;
    bool verifiedLiveCompletion, verifiedParticipation, progressionPermitted;
    RuleLifecycle hardcoreAtEvent;
};

enum class RaidProofStatus { Invalid, HoldForReview, Incomplete, CandidateComplete };

template <std::size_t N>
constexpr RaidProofStatus InspectRaidProof(RaidProofRequest const& request,
    std::array<EncounterProof,N> const& events)
{
    constexpr auto invalid = RaidProofStatus::Invalid;
    constexpr auto hold = RaidProofStatus::HoldForReview;
    auto const& scope = request.scope;
    if (scope.raidKey.empty() || scope.raidKey.size() > 64 ||
        !scope.catalogueRevision || scope.expansion > 2 || !scope.mapId ||
        scope.difficulty > 3 || !scope.instanceId || !scope.instanceGeneration ||
        !request.guid || !request.runActivatedAt || !request.requiredEncounterBits)
        return invalid;
    if (!request.reviewedCatalogue || !request.verifiedLifecycleOrdering)
        return hold;

    std::uint64_t covered = 0, previousEvent = 0;
    bool uncertain = false;
    for (auto const& event : events)
    {
        if (!(event.scope == scope) || event.guid != request.guid ||
            event.runActivatedAt != request.runActivatedAt ||
            event.encounterIndex >= 64 || !event.orderedEvent ||
            event.orderedEvent <= previousEvent ||
            event.hardcoreAtEvent != RuleLifecycle::Active)
            return invalid;
        previousEvent = event.orderedEvent;
        auto bit = std::uint64_t{1} << event.encounterIndex;
        // Input is specifically the required encounter evidence, not an
        // unfiltered stream of optional bosses, unrelated kills or retries.
        if (!(request.requiredEncounterBits & bit) || (covered & bit))
            return invalid;
        covered |= bit;
        if (!event.verifiedLiveCompletion || !event.verifiedParticipation ||
            !event.progressionPermitted)
            uncertain = true;
    }
    if (uncertain)
        return hold;
    return covered == request.requiredEncounterBits ?
        RaidProofStatus::CandidateComplete : RaidProofStatus::Incomplete;
}


struct IdentifiedEncounterProof
{
    EncounterProof proof;
    std::uint32_t encounterId;
};

// Correlate independently verified observations for the SAME live
// encounter attempt. Raw combat callbacks, presence, loot and restored
// boss states are not verified participation. This is a pure evidence
// join, not a tracker, a grant, or a choice of contribution threshold.
struct EncounterAttemptIdentity
{
    RaidProofScope scope;
    std::uint32_t encounterId, encounterIndex;
    std::uint64_t attemptGeneration;
    constexpr bool operator==(EncounterAttemptIdentity const&) const = default;
};

enum class ParticipationSource
{
    PresenceOnly,
    NativeRewardCandidate,
    CombatObservation,
    ReviewedEncounterParticipation
};

struct AttemptParticipation
{
    EncounterAttemptIdentity attempt;
    std::uint32_t guid;
    std::uint64_t runActivatedAt, orderedEvent;
    ParticipationSource source;
    bool verifiedSource;
};

struct AttemptCompletion
{
    EncounterAttemptIdentity attempt;
    std::uint64_t startedEvent, completedEvent;
    bool acceptedLiveCompletion, verifiedOrdering;
    bool loadedOrRestored;
};

enum class AttemptJoinStatus { Invalid, HoldForReview, Candidate };

constexpr AttemptJoinStatus InspectAttemptParticipation(
    AttemptCompletion const& completion, AttemptParticipation const& participation,
    IdentifiedEncounterProof const& identified)
{
    using S = AttemptJoinStatus;
    auto const& proof = identified.proof;
    auto const& attempt = completion.attempt;
    if (!(attempt == participation.attempt) || !(attempt.scope == proof.scope) ||
        !attempt.scope.instanceId || !attempt.scope.instanceGeneration ||
        !attempt.encounterId || attempt.encounterId != identified.encounterId || attempt.encounterIndex >= 32 ||
        attempt.encounterIndex != proof.encounterIndex || !attempt.attemptGeneration ||
        !proof.guid || participation.guid != proof.guid || !proof.runActivatedAt ||
        participation.runActivatedAt != proof.runActivatedAt ||
        !completion.startedEvent || completion.completedEvent <= completion.startedEvent ||
        !participation.orderedEvent || proof.orderedEvent != completion.completedEvent ||
        participation.orderedEvent < completion.startedEvent ||
        participation.orderedEvent > completion.completedEvent ||
        proof.hardcoreAtEvent != RuleLifecycle::Active)
        return S::Invalid;

    // Equality at a boundary is ambiguous until independently ordered.
    // A restored state is never an observed live completion.
    if (completion.loadedOrRestored || !completion.acceptedLiveCompletion ||
        !completion.verifiedOrdering ||
        participation.orderedEvent == completion.startedEvent ||
        participation.orderedEvent == completion.completedEvent ||
        participation.source != ParticipationSource::ReviewedEncounterParticipation ||
        !participation.verifiedSource || !proof.verifiedLiveCompletion ||
        !proof.verifiedParticipation || !proof.progressionPermitted)
        return S::HoldForReview;
    return S::Candidate;
}

// Option A: required coverage is derived from a reviewed complete catalogue,
// not from a caller-selected subset of boss bits. The definitions below are
// DBC encounter identities, NOT script boss-state indices. An approved
// catalogue provider must independently establish completeness and scope.
struct CatalogueEncounter
{
    std::uint32_t encounterId, encounterIndex;
    bool required;
};
template <std::size_t N>
struct ReviewedRaidCatalogue
{
    std::string_view raidKey;
    std::uint32_t revision, expansion, mapId, difficulty;
    bool completeRosterReviewed;
    std::array<CatalogueEncounter,N> encounters;
};
template <std::size_t N, std::size_t M>
constexpr RaidProofStatus InspectFullRaidClear(ReviewedRaidCatalogue<N> const& catalogue,
    RaidProofRequest request, std::array<IdentifiedEncounterProof,M> const& evidence)
{
    using S = RaidProofStatus;
    auto const& scope = request.scope;
    if (catalogue.raidKey != scope.raidKey || catalogue.revision != scope.catalogueRevision ||
        catalogue.expansion != scope.expansion || catalogue.mapId != scope.mapId ||
        catalogue.difficulty != scope.difficulty || N == 0 || N > 32 || M > 32)
        return S::Invalid;
    if (!catalogue.completeRosterReviewed || !request.reviewedCatalogue)
        return S::HoldForReview;

    std::uint64_t all = 0, required = 0;
    for (std::size_t i = 0; i < N; ++i)
    {
        auto const& row = catalogue.encounters[i];
        if (!row.encounterId || row.encounterIndex >= 32)
            return S::Invalid;
        auto bit = std::uint64_t{1} << row.encounterIndex;
        if (all & bit)
            return S::Invalid;
        for (std::size_t j = 0; j < i; ++j)
            if (catalogue.encounters[j].encounterId == row.encounterId)
                return S::Invalid;
        all |= bit;
        if (row.required)
            required |= bit;
    }
    if (!required || request.requiredEncounterBits != required)
        return S::Invalid;

    std::array<EncounterProof,M> proofs{};
    for (std::size_t i = 0; i < M; ++i)
    {
        bool matched = false;
        for (auto const& row : catalogue.encounters)
            if (row.required && row.encounterId == evidence[i].encounterId &&
                row.encounterIndex == evidence[i].proof.encounterIndex)
            {
                matched = true;
                break;
            }
        if (!matched)
            return S::Invalid;
        proofs[i] = evidence[i].proof;
    }
    return InspectRaidProof(request, proofs);
}

// Use the attempt join for every required proof before accepting a full-clear
// candidate. This is the intended evidence path, not a native collector or
// durability guarantee. All inputs are still required to be independently
// verified; fixture flags must never become production authorization.
struct AttemptBackedEncounterProof
{
    AttemptCompletion completion;
    AttemptParticipation participation;
    IdentifiedEncounterProof identified;
};

template <std::size_t N, std::size_t M>
constexpr RaidProofStatus InspectAttemptBackedFullClear(
    ReviewedRaidCatalogue<N> const& catalogue, RaidProofRequest request,
    std::array<AttemptBackedEncounterProof,M> const& events)
{
    using S = RaidProofStatus;
    if (M > 32)
        return S::Invalid;
    std::array<IdentifiedEncounterProof,M> proofs{};
    bool uncertain = false;
    for (std::size_t i = 0; i < M; ++i)
    {
        auto const& e = events[i];
        auto status = InspectAttemptParticipation(e.completion, e.participation, e.identified);
        if (status == AttemptJoinStatus::Invalid)
            return S::Invalid;
        if (status == AttemptJoinStatus::HoldForReview)
            uncertain = true;
        proofs[i] = e.identified;
    }
    auto result = InspectFullRaidClear(catalogue, request, proofs);
    if (result == S::Invalid)
        return result;
    return uncertain ? S::HoldForReview : result;
}

// The death fact is authoritative independently of the visual mark or
// recovery receipt. Historical achievement/boon claims are separate from
// transient title ownership; this policy does not delete either.
}
#endif
