#ifndef NAXXRAMAS_CHALLENGE_RESTORED_RAID_POLICY_H
#define NAXXRAMAS_CHALLENGE_RESTORED_RAID_POLICY_H

#include "ChallengeRaidParticipationPolicy.h"

namespace NaxxChallenge::RestoredRaid
{
using namespace RaidParticipation;

// Owner-supplied numeric snapshot, not an installed roster or native collector.
// A matching ID/bit is never sufficient to establish entitlement.
struct CreditRow
{
    std::uint32_t encounterId, bit, creditType, creditEntry;
    constexpr bool operator==(CreditRow const&) const = default;
};
constexpr std::array<CreditRow,1> OnyxiaRows{{{895,0,0,301000}}};
constexpr std::array<CreditRow,15> NaxxRows{{
    {1001,0,0,351009},{1002,1,0,351007},{1003,2,0,351006},
    {1004,3,0,351008},{1005,4,0,351005},{1006,5,0,351020},
    {1007,6,0,351036},{1008,7,0,351035},{1009,8,1,59450},
    {1010,9,0,351028},{1011,10,0,351003},{1012,11,0,351004},
    {1013,12,0,351000},{1014,13,0,351018},{1015,14,0,351019}
}};

template <std::size_t N, std::size_t M>
constexpr bool MatchesNumericRoster(std::array<CreditRow,N> const& expected,
    std::array<CreditRow,M> const& actual)
{
    if (N!=M) return false;
    for (auto const& row:expected)
    {
        std::size_t count=0;
        for (auto const& observed:actual)
            if (row==observed) ++count;
        if (count!=1) return false;
    }
    return true;
}

enum class RosterStatus { WrongScope, Drift, ReviewRequired, Candidate };
template <std::size_t N>
constexpr RosterStatus InspectRoster(RaidProofScope const& scope,
    std::array<CreditRow,N> const& actual, bool completeNativeRosterVerified)
{
    using S=RosterStatus;
    if (scope.expansion!=0 || scope.difficulty!=2 || !scope.catalogueRevision ||
        !scope.instanceId || !scope.instanceGeneration)
        return S::WrongScope;
    bool matches=false;
    if (scope.raidKey=="onyxia-vanilla" && scope.mapId==249)
        matches=MatchesNumericRoster(OnyxiaRows,actual);
    else if (scope.raidKey=="naxxramas-vanilla" && scope.mapId==533)
        matches=MatchesNumericRoster(NaxxRows,actual);
    else return S::WrongScope;
    if (!matches) return S::Drift;
    return completeNativeRosterVerified ? S::Candidate : S::ReviewRequired;
}

// Separate stages: native spell-credit callback precedes the final accepted
// boss-state transition in restored Naxx. A new bit alone cannot complete
// the aggregate encounter; require independent same-attempt native evidence.
// No retained Unit/Player pointers, no state writes, no reward delivery.
struct HorsemenTransition
{
    EncounterAttemptIdentity attempt;
    EncounterAttemptIdentity acceptedStateAttempt;
    std::uint64_t startedEvent, creditEvent, acceptedStateEvent;
    std::uint32_t creditType, creditEntry, beforeMask, afterMask;
    std::uint32_t distinctRegisteredDeadHorsemen;
    bool exactRegisteredCreditSource, acceptedLiveDone, verifiedOrdering;
    bool loadedOrRestored;
};
enum class TransitionStatus { Invalid, HoldForReview, Candidate };
constexpr TransitionStatus InspectHorsemenTransition(HorsemenTransition const& e)
{
    using S=TransitionStatus;
    auto const& a=e.attempt;
    auto const& scope=a.scope;
    constexpr std::uint32_t bit=1u<<8;
    if (!(a==e.acceptedStateAttempt) || scope.raidKey!="naxxramas-vanilla" ||
        scope.expansion!=0 || scope.mapId!=533 || scope.difficulty!=2 ||
        !scope.catalogueRevision || !scope.instanceId || !scope.instanceGeneration ||
        a.encounterId!=1009 || a.encounterIndex!=8 || !a.attemptGeneration ||
        e.creditType!=1 || e.creditEntry!=59450 ||
        !e.startedEvent || e.creditEvent<=e.startedEvent ||
        e.acceptedStateEvent<=e.creditEvent ||
        (e.beforeMask&bit) || e.afterMask!=(e.beforeMask|bit) ||
        e.distinctRegisteredDeadHorsemen>4)
        return S::Invalid;
    if (e.loadedOrRestored || !e.exactRegisteredCreditSource ||
        !e.acceptedLiveDone || !e.verifiedOrdering ||
        e.distinctRegisteredDeadHorsemen!=4)
        return S::HoldForReview;
    return S::Candidate;
}

// Bind the accepted completion to the exact personal proof. Do not treat
// the earlier credit event as the final completion event for presence.
constexpr ParticipationStatus InspectHorsemenPersonal(
    HorsemenTransition const& transition, PersonalEncounter const& personal)
{
    using S=ParticipationStatus;
    auto status=InspectHorsemenTransition(transition);
    if (status==TransitionStatus::Invalid ||
        !(personal.evidence.completion.attempt==transition.attempt) ||
        personal.evidence.completion.startedEvent!=transition.startedEvent ||
        personal.evidence.completion.completedEvent!=transition.acceptedStateEvent)
        return S::Invalid;
    auto participation=InspectCompletion(personal.evidence,personal.presence);
    if (participation==S::Invalid) return S::Invalid;
    if (status!=TransitionStatus::Candidate) return S::HoldForReview;
    return participation;
}
}
#endif
