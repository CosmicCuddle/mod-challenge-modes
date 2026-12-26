#include "ChallengeRaidParticipantTrace.h"
#include <cassert>
#include <iostream>
using namespace NaxxChallenge::RaidParticipantTrace;
using V=Verification;
using S=ParticipationStatus;
using E=EventKind;

int main()
{
    RaidProofScope scope{"fixture",1,0,409,0,100,200};
    EncounterAttemptIdentity a{scope,671,3,7};
    AttemptCompletion done{a,100,200,true,true,false};
    FinalObservation f{a,42,10,200,11,CharacterKind::Human,
        V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,
        V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,true};
    auto event=[&](E kind,std::uint64_t time,std::uint64_t attachment)
    {return Event{a,42,10,time,attachment,kind,V::VerifiedYes,V::VerifiedYes};};
    auto attach=event(E::Attached,100,11);
    auto activity=event(E::ReviewedActivity,120,11);
    auto detach=event(E::Detached,130,11);
    auto reconnect=event(E::Attached,140,12);
    auto death=event(E::HardcoreDeath,150,12);
    auto run=[&](auto const& events,FinalObservation const& final)
    {
        Trace trace(a,42,10,100);
        for(auto const& e:events) trace.Observe(e);
        return trace.Finish(done,final);
    };
    auto ordinary=run(std::array{attach,activity},f);
    assert(ordinary.status==S::Candidate && ordinary.personal);
    assert(ordinary.personal->evidence.participation.orderedEvent==120);
    assert(InspectCompletion(ordinary.personal->evidence,ordinary.personal->presence)==S::Candidate);
    auto rejoined=f;rejoined.attachment=12;
    auto r=run(std::array{attach,activity,detach,reconnect},rejoined);
    assert(r.status==S::Candidate && r.personal);
    assert(r.personal->presence.participationAttachment==11 && r.personal->presence.completionAttachment==12);
    assert(run(std::array{attach,activity,detach,reconnect,death},rejoined).status==S::NotEligible);
    auto offline=f;offline.connected=V::VerifiedNo;offline.present=V::VerifiedNo;offline.attachment=0;
    assert(run(std::array{attach,activity,detach},offline).status==S::NotEligible);
    assert(run(std::array{attach},f).status==S::NotEligible);
    assert(run(std::array{attach,activity,activity},f).status==S::Invalid);
    assert(run(std::array{activity},f).status==S::Invalid);
    auto wrong=activity;wrong.attachment=12;
    assert(run(std::array{attach,wrong},f).status==S::Invalid);
    wrong=activity;wrong.guid++;
    assert(run(std::array{attach,wrong},f).status==S::Invalid);
    wrong=activity;wrong.runActivatedAt++;
    assert(run(std::array{attach,wrong},f).status==S::Invalid);
    wrong=activity;wrong.attempt.attemptGeneration++;
    assert(run(std::array{attach,wrong},f).status==S::Invalid);
    wrong=activity;wrong.attempt.scope.instanceGeneration++;
    assert(run(std::array{attach,wrong},f).status==S::Invalid);
    wrong=activity;wrong.orderedEvent=200;
    assert(run(std::array{attach,wrong},f).status==S::Invalid);
    wrong=activity;wrong.provenance=V::Unknown;
    assert(run(std::array{attach,wrong},f).status==S::HoldForReview);
    wrong=activity;wrong.provenance=V::VerifiedNo;
    assert(run(std::array{attach,wrong},f).status==S::Invalid);
    wrong=reconnect;wrong.continuity=V::Unknown;
    assert(run(std::array{attach,activity,detach,wrong},rejoined).status==S::HoldForReview);
    wrong=reconnect;wrong.attachment=11;
    assert(run(std::array{attach,activity,detach,wrong},f).status==S::Invalid);
    wrong=reconnect;wrong.attachment=10;
    auto lower=f;lower.attachment=10;
    // Opaque lifetime identity may decrease across verified sessions.
    assert(run(std::array{attach,activity,detach,wrong},lower).status==S::Candidate);
    wrong.continuity=V::Unknown;
    assert(run(std::array{attach,activity,detach,wrong},lower).status==S::HoldForReview);
    auto missing=event(E::Discontinuity,160,11);
    assert(run(std::array{attach,activity,missing},f).status==S::HoldForReview);
    auto final=f;final.uninterruptedStream=V::Unknown;
    assert(run(std::array{attach,activity},final).status==S::HoldForReview);
    final=f;final.attachment=12;
    assert(run(std::array{attach,activity},final).status==S::Invalid);
    final=f;final.kind=CharacterKind::ControlledAlt;
    assert(run(std::array{attach,activity},final).status==S::Candidate);
    final.kind=CharacterKind::Unknown;
    assert(run(std::array{attach,activity},final).status==S::HoldForReview);
    final.kind=CharacterKind::Ineligible;
    assert(run(std::array{attach,activity},final).status==S::NotEligible);
    final=f;final.progressionPermitted=V::VerifiedNo;
    assert(run(std::array{attach,activity},final).status==S::NotEligible);
    final=f;final.livingActiveHardcore=V::VerifiedNo;
    assert(run(std::array{attach,activity},final).status==S::NotEligible);
    final=f;final.present=V::Unknown;
    assert(run(std::array{attach,activity},final).status==S::HoldForReview);
    Trace once(a,42,10,100);
    once.Observe(attach);once.Observe(activity);
    assert(once.Finish(done,f).status==S::Candidate);
    assert(once.Finish(done,f).status==S::Invalid);
    // Owned key remains stable if caller's original name storage changes.
    std::string key="fixture";
    auto temporary=a;temporary.scope.raidKey=key;
    Trace owned(temporary,42,10,100);
    key[0]='X';
    owned.Observe(attach);owned.Observe(activity);
    assert(owned.Finish(done,f).status==S::Candidate);
    Trace restored(a,42,10,100);
    restored.Observe(attach);restored.Observe(activity);
    auto old=done;old.loadedOrRestored=true;
    assert(restored.Finish(old,f).status==S::HoldForReview);
    std::cout<<"PASS bounded participant trace, verified reconnect, absence/death, exact scope and single finalization\n";
}
