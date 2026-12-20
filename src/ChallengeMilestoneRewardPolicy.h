#ifndef NAXXRAMAS_CHALLENGE_MILESTONE_REWARD_POLICY_H
#define NAXXRAMAS_CHALLENGE_MILESTONE_REWARD_POLICY_H

#include "ChallengeHardcoreRecoveryPolicy.h"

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

// The death fact is authoritative independently of the visual mark or
// recovery receipt. Historical achievement/boon claims are separate from
// transient title ownership; this policy does not delete either.
}
#endif
