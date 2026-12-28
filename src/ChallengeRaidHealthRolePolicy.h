#ifndef NAXX_CHALLENGE_RAID_HEALTH_ROLE_POLICY_H
#define NAXX_CHALLENGE_RAID_HEALTH_ROLE_POLICY_H

#include "ChallengeRaidParticipantTrace.h"

// Narrow, dormant role adapter for effective-health observations. It does
// not authenticate native IDs, establish membership or register callbacks.
namespace NaxxChallenge::RaidHealthRole
{
using namespace RaidParticipation;
enum class Role { Damage, Healing };
enum class Status { Invalid, HoldForReview, NotEvidence, Candidate };
struct Context
{
    EncounterAttemptIdentity attempt;
    std::uint32_t guid;
    std::uint64_t runActivatedAt, attachment, actorUnit, targetUnit, startedEvent;
    Role reviewedRoleKind;
    Verification liveAttempt, reviewedRole, exactTargetMembership,
        actorClassification, attachmentContinuity, activeHardcore, progressionPermitted;
};
struct Observation
{
    EncounterAttemptIdentity attempt;
    std::uint32_t guid;
    std::uint64_t runActivatedAt, attachment, actorUnit, targetUnit, orderedEvent;
    Role role;
    std::int32_t healthDelta;
    Verification nativeProvenance;
};
struct Result
{
    Status status;
    std::optional<RaidParticipantTrace::Event> activity;
};

constexpr Result Inspect(Context const& c, Observation const& o)
{
    auto refuse=[](Status status){return Result{status,std::nullopt};};
    auto const& a=c.attempt;
    auto const& s=a.scope;
    if (s.raidKey.empty() || !s.catalogueRevision || !s.mapId ||
        !s.instanceId || !s.instanceGeneration || !a.encounterId ||
        a.encounterIndex>=32 || !a.attemptGeneration || s.difficulty>3 ||
        s.expansion>2 || !c.guid || !c.runActivatedAt || !c.attachment ||
        !c.actorUnit || !c.targetUnit || !c.startedEvent ||
        !(o.attempt==a) || o.guid!=c.guid || o.runActivatedAt!=c.runActivatedAt ||
        o.attachment!=c.attachment || o.actorUnit!=c.actorUnit ||
        o.targetUnit!=c.targetUnit || o.orderedEvent<=c.startedEvent ||
        o.nativeProvenance==Verification::VerifiedNo || o.role!=c.reviewedRoleKind)
        return refuse(Status::Invalid);

    // A real nonzero delta, not a proposed amount or absorbed/overheal
    // value. No minimum damage or healing threshold. Self-healing can
    // qualify only through independently verified encounter context.
    switch(o.role)
    {
        case Role::Damage:
            if (o.healthDelta>=0 || o.actorUnit==o.targetUnit)
                return refuse(Status::NotEvidence);
            break;
        case Role::Healing:
            if (o.healthDelta<=0) return refuse(Status::NotEvidence);
            break;
        default:
            return refuse(Status::Invalid);
    }
    for (auto v:{c.liveAttempt,c.reviewedRole,c.exactTargetMembership,
        c.actorClassification,c.attachmentContinuity,c.activeHardcore,
        c.progressionPermitted})
        if (v==Verification::VerifiedNo)
            return refuse(Status::NotEvidence);
    for (auto v:{c.liveAttempt,c.reviewedRole,c.exactTargetMembership,
        c.actorClassification,c.attachmentContinuity,c.activeHardcore,
        c.progressionPermitted,o.nativeProvenance})
        if (v!=Verification::VerifiedYes)
            return refuse(Status::HoldForReview);

    // Caller must prove that the role review covers this exact kind of
    // effect and target, not merely that the character is in a raid.
    // These flags are supplied evidence, not derived from health delta.
    return {Status::Candidate,RaidParticipantTrace::Event{
        o.attempt,o.guid,o.runActivatedAt,o.orderedEvent,o.attachment,
        RaidParticipantTrace::EventKind::ReviewedActivity,
        Verification::VerifiedYes,Verification::VerifiedYes}};
}
}
#endif
