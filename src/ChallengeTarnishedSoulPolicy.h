#ifndef NAXXRAMAS_CHALLENGE_TARNISHED_SOUL_POLICY_H
#define NAXXRAMAS_CHALLENGE_TARNISHED_SOUL_POLICY_H

#include "ChallengeHardcoreRecoveryPolicy.h"

namespace NaxxChallenge::HardcoreRecovery
{
// Structural inspection is necessary, never sufficient for a new spell.
// Approval includes the exact server/client assets and external references.
enum class MarkAction { None, HoldForReview, ApplyOnce, Keep };
struct MarkObservation
{
    bool approvedExactAssets;
    bool nativeShapeValid;
    bool stableLivingAttachment;
    unsigned selfApplications;
    unsigned otherApplications;
    unsigned selfStacks;
};

constexpr MarkAction PlanMark(State state, MarkObservation const& observed)
{
    if (state == State::Invalid)
        return MarkAction::HoldForReview;
    if (state != State::Recovered)
        return (observed.selfApplications || observed.otherApplications || observed.selfStacks)
            ? MarkAction::HoldForReview : MarkAction::None;
    if (!observed.approvedExactAssets || !observed.nativeShapeValid ||
        observed.otherApplications || observed.selfApplications > 1 ||
        (observed.selfApplications == 1 && observed.selfStacks != 1) ||
        (!observed.selfApplications && observed.selfStacks))
        return MarkAction::HoldForReview;
    if (observed.selfApplications)
        return MarkAction::Keep;
    return observed.stableLivingAttachment ? MarkAction::ApplyOnce : MarkAction::None;
}
// No aura mutation, no automatic deletion or cast, no recovery authority.
}
#endif
