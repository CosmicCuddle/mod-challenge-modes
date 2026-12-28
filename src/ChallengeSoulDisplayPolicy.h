#ifndef NAXXRAMAS_CHALLENGE_SOUL_DISPLAY_POLICY_H
#define NAXXRAMAS_CHALLENGE_SOUL_DISPLAY_POLICY_H

#include "ChallengeUnbrokenSoulPolicy.h"
#include <array>

namespace NaxxChallenge::UnbrokenSoul
{
// Projection only. No entitlement can be inferred from an aura.
enum class DisplayStatus { HoldForReview, AlreadyCorrect, CandidateChange };
struct DisplayAura
{
    unsigned selfApplications, otherApplications, selfStacks;
};
struct DisplayObservation
{
    bool exactAssetsApprovedAndVerified;
    bool stableLivingAttachment;
    bool completeAuraObservation;
    std::array<DisplayAura,3> tiers;
};
struct DisplayPlan
{
    DisplayStatus status;
    unsigned removeMask;
    std::uint32_t addSpell;
};
constexpr std::array<std::uint32_t,3> DisplaySpells{90071,90072,90073};
constexpr DisplayPlan PlanDisplay(Selection selection, DisplayObservation const& observed)
{
    constexpr DisplayPlan hold{DisplayStatus::HoldForReview,0,0};
    if (selection.status != SelectionStatus::Verified || !ApprovedBenefits(selection.tier) ||
        !observed.exactAssetsApprovedAndVerified || !observed.stableLivingAttachment ||
        !observed.completeAuraObservation)
        return hold;

    unsigned present=0;
    for (unsigned i=0; i<observed.tiers.size(); ++i)
    {
        auto const& aura=observed.tiers[i];
        if (aura.otherApplications || aura.selfApplications > 1 ||
            aura.selfStacks != aura.selfApplications)
            return hold;
        if (aura.selfApplications)
            present |= 1u << i;
    }
    auto const tier=static_cast<unsigned>(selection.tier);
    unsigned const wanted=tier ? 1u << (tier-1) : 0;
    // A stronger-than-earned marker may signal stale/corrupt entitlement
    // evidence. Do not silently revoke or downgrade while unresolved.
    if (present & ~((wanted ? (wanted << 1)-1 : 0u)))
        return hold;
    unsigned const remove=present & ~wanted;
    std::uint32_t const add=wanted && !(present & wanted) ? DisplaySpells[tier-1] : 0;
    return {remove || add ? DisplayStatus::CandidateChange : DisplayStatus::AlreadyCorrect,remove,add};
}
// CandidateChange is not authorization to mutate: revalidate durable selection,
// owner attachment, aura identity and effects before any future native action.
// RemoveMask indexes only the three approved Unbroken Soul markers; Tarnished
// Soul and unrelated spells are not in scope. No casts or mechanical effects.
}
#endif
