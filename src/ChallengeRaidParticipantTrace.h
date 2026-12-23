#ifndef NAXXRAMAS_CHALLENGE_RAID_PARTICIPANT_TRACE_H
#define NAXXRAMAS_CHALLENGE_RAID_PARTICIPANT_TRACE_H

#include "ChallengeRaidParticipationPolicy.h"
#include <optional>
#include <string>

// Bounded per-character, per-attempt evidence accumulator. No native hooks,
// character writes, timers, retained native pointers or award authority.
// The owner of a future collector must establish exact native identity,
// event ordering, coverage, attachment continuity and role provenance.
namespace NaxxChallenge::RaidParticipantTrace
{
using namespace RaidParticipation;
enum class EventKind { Attached, Detached, ReviewedActivity, HardcoreDeath, Discontinuity };
struct Event
{
    EncounterAttemptIdentity attempt;
    std::uint32_t guid;
    std::uint64_t runActivatedAt, orderedEvent, attachment;
    EventKind kind;
    Verification provenance, continuity;
};
struct FinalObservation
{
    EncounterAttemptIdentity attempt;
    std::uint32_t guid;
    std::uint64_t runActivatedAt, orderedEvent, attachment;
    CharacterKind kind;
    Verification eligibility, connected, present, livingActiveHardcore,
        attachmentContinuity, progressionPermitted, uninterruptedStream;
    bool verifiedObservation;
};
struct Outcome
{
    ParticipationStatus status;
    std::optional<PersonalEncounter> personal;
};

class Trace
{
public:
    Trace(EncounterAttemptIdentity const& attempt,std::uint32_t guid,
        std::uint64_t runActivatedAt,std::uint64_t startedEvent)
        : key_(attempt.scope.raidKey.size()<=64?std::string(attempt.scope.raidKey):std::string{}),
          attempt_(attempt), guid_(guid), run_(runActivatedAt), start_(startedEvent)
    {
        // Own the catalogue name rather than retaining a caller's string_view.
        attempt_.scope.raidKey=key_;
        auto const& s=attempt_.scope;
        invalid_=key_.empty() || !s.catalogueRevision || s.expansion>2 ||
            !s.mapId || s.difficulty>3 || !s.instanceId || !s.instanceGeneration ||
            !attempt_.encounterId || attempt_.encounterIndex>=32 ||
            !attempt_.attemptGeneration || !guid_ || !run_ || !start_;
    }
    Trace(Trace const&)=delete;
    Trace& operator=(Trace const&)=delete;
    Trace(Trace&&)=delete;
    Trace& operator=(Trace&&)=delete;

    // Attachment is an opaque owner-verified lifetime identity, not a native
    // session-local generation. Producer must bind session token and generation
    // without aliasing; continuity attests freshness across all prior lifetimes.
    // Numeric ordering is deliberately not used.
    // Constant memory, no collection of raw damage/healing or personal data
    // beyond the exact scoped identity. Call only with relevant reviewed
    // observations for this participant; misrouting fails closed.
    void Observe(Event const& e)
    {
        if (closed_ || invalid_) return;
        if (!(e.attempt==attempt_) || e.guid!=guid_ || e.runActivatedAt!=run_ ||
            !e.orderedEvent || e.orderedEvent<start_ || e.orderedEvent<=last_ ||
            e.provenance==Verification::VerifiedNo)
        {
            invalid_=true;
            return;
        }
        last_=e.orderedEvent;
        if (e.provenance!=Verification::VerifiedYes || e.kind==EventKind::Discontinuity)
        {
            uncertain_=true;
            return;
        }
        switch(e.kind)
        {
            case EventKind::Attached:
                if (!e.attachment || attached_ || e.attachment==lastAttachment_) {invalid_=true;return;}
                if (e.continuity!=Verification::VerifiedYes) uncertain_=true;
                attached_=e.attachment;
                lastAttachment_=e.attachment;
                break;
            case EventKind::Detached:
                if (!attached_ || attached_!=e.attachment) {invalid_=true;return;}
                attached_=0;
                break;
            case EventKind::ReviewedActivity:
                if (!attached_ || attached_!=e.attachment || e.orderedEvent<=start_)
                {invalid_=true;return;}
                if (e.continuity!=Verification::VerifiedYes) {uncertain_=true;return;}
                if (!activity_)
                {
                    activity_=e.orderedEvent;
                    activityAttachment_=e.attachment;
                }
                break;
            case EventKind::HardcoreDeath:
                // Authoritative failure fact, even if a detached character
                // has no active attachment. Never cleared by reattachment.
                if (e.attachment!=attached_) {invalid_=true;return;}
                died_=true;
                break;
            case EventKind::Discontinuity:
                break;
            default:
                invalid_=true;
        }
    }

    Outcome Finish(AttemptCompletion const& completion,FinalObservation const& f)
    {
        using S=ParticipationStatus;
        if (closed_) return {S::Invalid,std::nullopt};
        closed_=true;
        if (invalid_ || !(completion.attempt==attempt_) || !(f.attempt==attempt_) ||
            completion.startedEvent!=start_ || completion.completedEvent<=start_ ||
            completion.completedEvent<=last_ || f.orderedEvent!=completion.completedEvent ||
            f.guid!=guid_ || f.runActivatedAt!=run_ ||
            (f.connected==Verification::VerifiedYes && (!attached_ || f.attachment!=attached_)) ||
            (f.connected==Verification::VerifiedNo && f.attachment))
            return {S::Invalid,std::nullopt};
        if (uncertain_ || !f.verifiedObservation || !completion.acceptedLiveCompletion ||
            !completion.verifiedOrdering || completion.loadedOrRestored ||
            f.uninterruptedStream!=Verification::VerifiedYes)
            return {S::HoldForReview,std::nullopt};
        if (died_ || f.kind==CharacterKind::Ineligible ||
            f.connected==Verification::VerifiedNo || f.present==Verification::VerifiedNo ||
            f.eligibility==Verification::VerifiedNo ||
            f.livingActiveHardcore==Verification::VerifiedNo ||
            f.progressionPermitted==Verification::VerifiedNo ||
            f.attachmentContinuity==Verification::VerifiedNo)
            return {S::NotEligible,std::nullopt};
        if (f.kind!=CharacterKind::Human && f.kind!=CharacterKind::ControlledAlt)
            return {S::HoldForReview,std::nullopt};
        for (auto v:{f.connected,f.present,f.eligibility,f.livingActiveHardcore,
                     f.progressionPermitted,f.attachmentContinuity})
            if (v!=Verification::VerifiedYes) return {S::HoldForReview,std::nullopt};
        if (!activity_)
            return {S::NotEligible,std::nullopt};
        // Result borrows the caller's completion scope (existing policy
        // contract); it does not point into this trace's owned string.
        PersonalEncounter personal{
            {completion,
             {completion.attempt,guid_,run_,activity_,ParticipationSource::ReviewedEncounterParticipation,true},
             {{completion.attempt.scope,guid_,completion.attempt.encounterIndex,run_,
                completion.completedEvent,true,true,true,RuleLifecycle::Active},completion.attempt.encounterId}},
            {completion.attempt,guid_,run_,completion.completedEvent,activityAttachment_,
             f.attachment,f.kind,f.eligibility,f.connected,f.present,f.livingActiveHardcore,
             f.attachmentContinuity,Verification::VerifiedYes,true}};
        auto status=InspectCompletion(personal.evidence,personal.presence);
        return {status,status==S::Candidate?std::optional<PersonalEncounter>{personal}:std::nullopt};
    }

private:
    std::string const key_;
    EncounterAttemptIdentity attempt_;
    std::uint32_t guid_;
    std::uint64_t run_,start_,last_{},attached_{},lastAttachment_{},activity_{},activityAttachment_{};
    bool invalid_{},uncertain_{},died_{},closed_{};
};
}
#endif
