#ifndef NAXXRAMAS_CHALLENGE_RAID_ACHIEVEMENT_TIMING_H
#define NAXXRAMAS_CHALLENGE_RAID_ACHIEVEMENT_TIMING_H

#include "ChallengeRestoredRaidPolicy.h"

namespace NaxxChallenge::RaidAchievementTiming
{
using namespace RaidParticipation;

// Ordinary achievement presentation is independent of HC entitlement.
// No ordinary achievement callback is accepted as completion evidence.
enum class NativeAchievementState
{
    NewlyEarned, AlreadyOwned, NotAwarded, SuppressedByProgression
};
enum class Trigger { AcceptedLiveEncounter, OrdinaryAchievementOnly, HistoricalLoad };
enum class Decision { Invalid, HoldForReview, NoNewAward, CandidateAtCompletion };

struct CompletionContext
{
    Trigger trigger;
    NativeAchievementState ordinary;
    EncounterAttemptIdentity attempt;
    std::uint32_t guid;
    std::uint64_t runActivatedAt, acceptedEvent;
    Verification reviewedNativeCompletion;
    Verification dedicatedAssetReviewed;
    Verification priorHardcoreAward; // Yes = independently verified prior award
};

// Pure composition only. CandidateAtCompletion is NOT permission to call
// CompletedAchievement, a durable receipt, or a new character writer.
template <std::size_t N, std::size_t M>
constexpr Decision InspectAtCompletion(ReviewedRaidCatalogue<N> const& catalogue,
    RaidProofRequest request, std::array<PersonalEncounter,M> const& events,
    Verification lockoutLineage, CompletionContext const& context,
    std::optional<RestoredRaid::HorsemenTransition> const& horsemen = std::nullopt)
{
    using D=Decision;
    using S=RaidProofStatus;
    if (context.trigger!=Trigger::AcceptedLiveEncounter)
        return D::NoNewAward;
    if (!(context.attempt.scope==request.scope) || context.guid!=request.guid ||
        context.runActivatedAt!=request.runActivatedAt || !context.acceptedEvent)
        return D::Invalid;
    // Restored identities must use their own complete numeric roster and
    // must not be relabelled as Wrath or supplied with a reduced catalogue.
    auto const& scope=request.scope;
    bool restoredScope=(scope.mapId==249 || scope.mapId==533) && scope.difficulty==2;
    bool restoredKey=scope.raidKey=="onyxia-vanilla" || scope.raidKey=="naxxramas-vanilla";
    if (restoredScope!=restoredKey) return D::Invalid;
    if (restoredKey)
    {
        auto matches=[&](auto const& rows)
        {
            if (rows.size()!=N) return false;
            for (auto const& expected:rows)
            {
                std::size_t count=0;
                for (auto const& row:catalogue.encounters)
                    if (row.required && row.encounterId==expected.encounterId &&
                        row.encounterIndex==expected.bit) ++count;
                if (count!=1) return false;
            }
            return true;
        };
        if (scope.expansion!=0 ||
            (scope.raidKey=="naxxramas-vanilla"
                ? scope.mapId!=533 || !matches(RestoredRaid::NaxxRows)
                : scope.mapId!=249 || !matches(RestoredRaid::OnyxiaRows)))
            return D::Invalid;
    }
    auto result=InspectPersonalFullClear(catalogue,request,events,lockoutLineage);
    if (result==S::Invalid) return D::Invalid;
    if (result==S::Incomplete) return D::NoNewAward;
    if (result==S::HoldForReview) return D::HoldForReview;
    if constexpr (M==0)
        return D::Invalid;
    else
    {
        // Award candidate only at the event completing the required personal
        // clear, not another player's event, unrelated optional boss, or login.
        auto const& last=events.back().evidence.completion;
        if (!(last.attempt==context.attempt) ||
            last.completedEvent!=context.acceptedEvent)
            return D::Invalid;
        if (request.scope.raidKey=="naxxramas-vanilla")
        {
            // Previously approved special aggregate guard must not be bypassed
            // by the generic personal-clear wrapper.
            bool found=false;
            for (auto const& event:events)
                if (event.evidence.completion.attempt.encounterId==1009)
                {
                    found=true;
                    if (!horsemen) return D::HoldForReview;
                    auto p=RestoredRaid::InspectHorsemenPersonal(*horsemen,event);
                    if (p==ParticipationStatus::Invalid) return D::Invalid;
                    if (p==ParticipationStatus::NotEligible) return D::NoNewAward;
                    if (p!=ParticipationStatus::Candidate) return D::HoldForReview;
                }
            if (!found) return D::HoldForReview;
        }
        else if (horsemen) return D::Invalid;
        if (context.reviewedNativeCompletion!=Verification::VerifiedYes ||
            context.dedicatedAssetReviewed!=Verification::VerifiedYes)
            return D::HoldForReview;
        if (context.priorHardcoreAward==Verification::VerifiedYes)
            return D::NoNewAward;
        if (context.priorHardcoreAward!=Verification::VerifiedNo)
            return D::HoldForReview;
        // All ordinary achievement states are deliberately neutral. The
        // native award system remains independent; no forced Wrath award.
        switch (context.ordinary)
        {
            case NativeAchievementState::NewlyEarned:
            case NativeAchievementState::AlreadyOwned:
            case NativeAchievementState::NotAwarded:
            case NativeAchievementState::SuppressedByProgression:
                return D::CandidateAtCompletion;
        }
        return D::Invalid;
    }
}
}
#endif
