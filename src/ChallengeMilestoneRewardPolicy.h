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

// The death fact is authoritative independently of the visual mark or
// recovery receipt. Historical achievement/boon claims are separate from
// transient title ownership; this policy does not delete either.
}
#endif
