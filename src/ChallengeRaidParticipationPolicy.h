#ifndef NAXXRAMAS_CHALLENGE_RAID_PARTICIPATION_POLICY_H
#define NAXXRAMAS_CHALLENGE_RAID_PARTICIPATION_POLICY_H

#include "ChallengeMilestoneRewardPolicy.h"
#include <initializer_list>

// Isolated policy only. No native collection, persistence or grant path.
// All verification fields require independent native provenance.
namespace NaxxChallenge::RaidParticipation
{
using namespace MilestoneRewards;

enum class CharacterKind { Human, ControlledAlt, Ineligible, Unknown };
enum class Verification { Unknown, VerifiedNo, VerifiedYes };
enum class ParticipationStatus { Invalid, HoldForReview, NotEligible, Candidate };

// A completion observation must belong to the same accepted attempt,
// character/run and exact ordered event, not simply a later login.
struct CompletionPresence
{
    EncounterAttemptIdentity attempt;
    std::uint32_t guid;
    std::uint64_t runActivatedAt, completedEvent;
    std::uint64_t participationAttachment, completionAttachment;
    CharacterKind kind;
    Verification eligibility, connected, presentInEncounter, livingActiveHardcore;
    Verification attachmentContinuity, roleAppropriateParticipation;
    bool verifiedObservation;
};

constexpr ParticipationStatus InspectCompletion(
    AttemptBackedEncounterProof const& evidence, CompletionPresence const& presence)
{
    using S = ParticipationStatus;
    auto const& p = evidence.identified.proof;
    auto const& c = evidence.completion;
    if (!(presence.attempt == c.attempt) || presence.guid != p.guid ||
        presence.runActivatedAt != p.runActivatedAt ||
        presence.completedEvent != c.completedEvent ||
        !presence.participationAttachment ||
        (presence.connected == Verification::VerifiedYes && !presence.completionAttachment))
        return S::Invalid;

    auto joined = InspectAttemptParticipation(c,evidence.participation,evidence.identified);
    if (joined == AttemptJoinStatus::Invalid)
        return S::Invalid;
    // Never interpret unknown or unverified observations as a definite miss.
    if (!presence.verifiedObservation || joined != AttemptJoinStatus::Candidate)
        return S::HoldForReview;
    switch (presence.kind)
    {
        case CharacterKind::Human:
        case CharacterKind::ControlledAlt:
            break;
        case CharacterKind::Ineligible:
            return S::NotEligible;
        case CharacterKind::Unknown:
        default:
            return S::HoldForReview;
    }
    for (auto v : {presence.eligibility,presence.connected,presence.presentInEncounter,
        presence.livingActiveHardcore,presence.attachmentContinuity,
        presence.roleAppropriateParticipation})
        if (v == Verification::VerifiedNo)
            return S::NotEligible;
    for (auto v : {presence.eligibility,presence.connected,presence.presentInEncounter,
        presence.livingActiveHardcore,presence.attachmentContinuity,
        presence.roleAppropriateParticipation})
        if (v != Verification::VerifiedYes)
            return S::HoldForReview;

    // Attachments may differ after a verified same-attempt reconnect.
    // Equality is not itself proof of continuity; both cases require it.
    return S::Candidate;
}

struct PersonalEncounter
{
    AttemptBackedEncounterProof evidence;
    CompletionPresence presence;
};

// Only independently verified prior personal evidence may be reused after
// reconnect/restart. Different lockouts/attempts/characters remain rejected
// by the existing exact-scope joins. No synthetic evidence from saved masks.
template <std::size_t N, std::size_t M>
constexpr RaidProofStatus InspectPersonalFullClear(
    ReviewedRaidCatalogue<N> const& catalogue, RaidProofRequest request,
    std::array<PersonalEncounter,M> const& events,
    Verification verifiedLockoutLineage)
{
    using S = RaidProofStatus;
    if (M > 32)
        return S::Invalid;
    std::array<AttemptBackedEncounterProof,M> proofs{};
    bool hold = false, missed = false;
    for (std::size_t i=0;i<M;++i)
    {
        auto s=InspectCompletion(events[i].evidence,events[i].presence);
        if (s==ParticipationStatus::Invalid)
            return S::Invalid;
        hold |= s==ParticipationStatus::HoldForReview;
        missed |= s==ParticipationStatus::NotEligible;
        proofs[i]=events[i].evidence;
    }
    auto result=InspectAttemptBackedFullClear(catalogue,request,proofs);
    if (result==S::Invalid || verifiedLockoutLineage==Verification::VerifiedNo)
        return S::Invalid;
    if (hold || result==S::HoldForReview || verifiedLockoutLineage!=Verification::VerifiedYes)
        return S::HoldForReview;
    return missed ? S::Incomplete : result;
}
}
#endif
