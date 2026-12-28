#ifndef NAXXRAMAS_CHALLENGE_NATIVE_RAID_ATTEMPT_H
#define NAXXRAMAS_CHALLENGE_NATIVE_RAID_ATTEMPT_H

#include "ChallengeRestoredRaidPolicy.h"

// Review-only, bounded value-based adapter. No hook registration, retained
// native pointers, persistent tracker, DB access or reward authority.
namespace NaxxChallenge::NativeRaidAttempt
{
using namespace RaidParticipation;

enum class CreditOrder { BeforeDone, AfterDone };
enum class NativeState { NotStarted, InProgress, Failed, Done, Special, Loading, Unknown };
enum class EventKind { AcceptedState, ExactCredit, Discontinuity };
enum class Status { Invalid, Incomplete, HoldForReview, Candidate };

struct ReviewedMapping
{
    EncounterAttemptIdentity attempt;
    std::uint32_t bossStateId, rosterDifficulty, creditType, creditEntry;
    std::uint64_t registeredCreditSource;
    CreditOrder order;
    Verification mappingReviewed;
};

struct Observation
{
    EncounterAttemptIdentity attempt;
    std::uint64_t event;
    EventKind kind;
    Verification nativeProvenance;
    std::uint32_t bossStateId{};
    NativeState oldState{NativeState::Unknown}, newState{NativeState::Unknown};
    std::uint32_t rosterDifficulty{}, creditType{}, creditEntry{}, beforeMask{}, afterMask{};
    std::uint64_t creditSource{};
};

struct Result
{
    Status status;
    std::optional<AttemptCompletion> completion;
};

constexpr Result Refuse(Status status)
{
    return {status,std::nullopt};
}

// The supplied stream must cover the original live attempt from start to
// terminal event without omissions. A saved mask or observed DONE on login
// cannot substitute for it. Generations and provenance must be independently
// established by the future native collector, not invented from this join.
template <std::size_t N>
constexpr Result Inspect(ReviewedMapping const& mapping,
    std::array<Observation,N> const& observations, Verification uninterruptedStream,
    Verification verifiedInstanceGeneration,
    std::optional<RestoredRaid::HorsemenTransition> const& horsemen=std::nullopt)
{
    auto const& a=mapping.attempt;
    auto const& scope=a.scope;
    if (N>3 || scope.raidKey.empty() || scope.raidKey.size()>64 ||
        !scope.catalogueRevision || scope.expansion>2 || !scope.mapId ||
        scope.difficulty>3 || !scope.instanceId || !scope.instanceGeneration ||
        !a.encounterId || a.encounterIndex>=32 || !a.attemptGeneration ||
        mapping.rosterDifficulty>3 || mapping.creditType>1 ||
        !mapping.creditEntry || !mapping.registeredCreditSource ||
        (mapping.order!=CreditOrder::BeforeDone && mapping.order!=CreditOrder::AfterDone))
        return Refuse(Status::Invalid);

    bool const isHorsemen=scope.raidKey=="naxxramas-vanilla" && a.encounterId==1009;
    if (isHorsemen && (scope.mapId!=533 || scope.expansion!=0 || scope.difficulty!=2 ||
        a.encounterIndex!=8 || mapping.creditType!=1 || mapping.creditEntry!=59450 ||
        mapping.order!=CreditOrder::BeforeDone))
        return Refuse(Status::Invalid);
    if (!isHorsemen && horsemen)
        return Refuse(Status::Invalid);

    bool uncertain=mapping.mappingReviewed!=Verification::VerifiedYes ||
        uninterruptedStream!=Verification::VerifiedYes ||
        verifiedInstanceGeneration!=Verification::VerifiedYes;
    std::uint64_t start=0,credit=0,done=0,previous=0;
    std::uint32_t beforeMask=0,afterMask=0;
    auto const bit=std::uint32_t{1}<<a.encounterIndex;
    for (auto const& e:observations)
    {
        if (!(e.attempt==a) || !e.event || e.event<=previous)
            return Refuse(Status::Invalid);
        previous=e.event;
        if (e.nativeProvenance==Verification::VerifiedNo)
            return Refuse(Status::Invalid);
        uncertain |= e.nativeProvenance!=Verification::VerifiedYes;
        if (e.kind==EventKind::Discontinuity)
            return Refuse(Status::HoldForReview);
        if (e.kind==EventKind::AcceptedState)
        {
            if (e.bossStateId!=mapping.bossStateId)
                return Refuse(Status::Invalid);
            if (e.oldState==NativeState::Loading || e.oldState==NativeState::Unknown ||
                e.newState==NativeState::Unknown || e.newState==NativeState::Loading)
                return Refuse(Status::HoldForReview);
            if (e.newState==NativeState::InProgress)
            {
                if (start || credit || done ||
                    (e.oldState!=NativeState::NotStarted && e.oldState!=NativeState::Failed))
                    return Refuse(Status::Invalid);
                start=e.event;
            }
            else if (e.newState==NativeState::Done)
            {
                if (!start || done || e.oldState!=NativeState::InProgress ||
                    (mapping.order==CreditOrder::BeforeDone && !credit) ||
                    (mapping.order==CreditOrder::AfterDone && credit))
                    return Refuse(Status::Invalid);
                done=e.event;
            }
            else
            {
                // Reset, fail and SPECIAL paths require a new separately
                // reviewed attempt; do not reuse credit from this attempt.
                return Refuse(Status::HoldForReview);
            }
        }
        else if (e.kind==EventKind::ExactCredit)
        {
            if (!start || credit ||
                (mapping.order==CreditOrder::BeforeDone && done) ||
                (mapping.order==CreditOrder::AfterDone && !done) ||
                e.rosterDifficulty!=mapping.rosterDifficulty ||
                e.creditType!=mapping.creditType || e.creditEntry!=mapping.creditEntry ||
                e.creditSource!=mapping.registeredCreditSource ||
                (e.beforeMask&bit) || e.afterMask!=(e.beforeMask|bit))
                return Refuse(Status::Invalid);
            credit=e.event;
            beforeMask=e.beforeMask;
            afterMask=e.afterMask;
        }
        else
            return Refuse(Status::Invalid);
    }
    if (!start || !credit || !done)
        return Refuse(uncertain?Status::HoldForReview:Status::Incomplete);
    if (isHorsemen)
    {
        if (!horsemen)
            return Refuse(Status::HoldForReview);
        if (!(horsemen->attempt==a) || !(horsemen->acceptedStateAttempt==a) ||
            horsemen->startedEvent!=start || horsemen->creditEvent!=credit ||
            horsemen->acceptedStateEvent!=done || horsemen->beforeMask!=beforeMask ||
            horsemen->afterMask!=afterMask)
            return Refuse(Status::Invalid);
        auto status=RestoredRaid::InspectHorsemenTransition(*horsemen);
        if (status==RestoredRaid::TransitionStatus::Invalid)
            return Refuse(Status::Invalid);
        uncertain |= status!=RestoredRaid::TransitionStatus::Candidate;
    }
    if (uncertain)
        return Refuse(Status::HoldForReview);
    // Presence and participation must be observed independently at this
    // final event, not retroactively fabricated from the accepted join.
    return {Status::Candidate,AttemptCompletion{a,start,previous,true,true,false}};
}
}
#endif
