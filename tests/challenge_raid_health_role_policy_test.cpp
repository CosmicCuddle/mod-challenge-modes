#include "ChallengeRaidHealthRolePolicy.h"
#include <cassert>
#include <iostream>
using namespace NaxxChallenge::RaidHealthRole;
using V=Verification;
using S=Status;
int main()
{
    RaidProofScope scope{"fixture",1,0,409,0,100,200};
    EncounterAttemptIdentity a{scope,671,3,7};
    Context c{a,42,10,11,1001,2001,100,Role::Damage,
        V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,
        V::VerifiedYes,V::VerifiedYes,V::VerifiedYes};
    Observation o{a,42,10,11,1001,2001,120,Role::Damage,-1,V::VerifiedYes};
    auto result=Inspect(c,o);
    assert(result.status==S::Candidate && result.activity);
    assert(result.activity->kind==NaxxChallenge::RaidParticipantTrace::EventKind::ReviewedActivity);
    auto bad=o;
    bad.healthDelta=0;assert(Inspect(c,bad).status==S::NotEvidence);
    bad.healthDelta=1;assert(Inspect(c,bad).status==S::NotEvidence);
    bad=o;bad.role=Role::Healing;assert(Inspect(c,bad).status==S::Invalid);
    bad=o;bad.attachment++;assert(Inspect(c,bad).status==S::Invalid);
    bad=o;bad.actorUnit++;assert(Inspect(c,bad).status==S::Invalid);
    bad=o;bad.targetUnit++;assert(Inspect(c,bad).status==S::Invalid);
    bad=o;bad.guid++;assert(Inspect(c,bad).status==S::Invalid);
    bad=o;bad.runActivatedAt++;assert(Inspect(c,bad).status==S::Invalid);
    bad=o;bad.attempt.attemptGeneration++;assert(Inspect(c,bad).status==S::Invalid);
    bad=o;bad.attempt.scope.instanceGeneration++;assert(Inspect(c,bad).status==S::Invalid);
    bad=o;bad.orderedEvent=100;assert(Inspect(c,bad).status==S::Invalid);
    bad=o;bad.nativeProvenance=V::Unknown;assert(Inspect(c,bad).status==S::HoldForReview);
    bad.nativeProvenance=V::VerifiedNo;assert(Inspect(c,bad).status==S::Invalid);
    for (auto field:{&Context::liveAttempt,&Context::reviewedRole,&Context::exactTargetMembership,
        &Context::actorClassification,&Context::attachmentContinuity,&Context::activeHardcore,
        &Context::progressionPermitted})
    {
        auto uncertain=c;uncertain.*field=V::Unknown;
        auto hold=Inspect(uncertain,o);assert(hold.status==S::HoldForReview && !hold.activity);
        uncertain.*field=V::VerifiedNo;
        auto no=Inspect(uncertain,o);assert(no.status==S::NotEvidence && !no.activity);
    }
    auto healer=c;healer.reviewedRoleKind=Role::Healing;
    auto heal=o;heal.role=Role::Healing;heal.healthDelta=1;
    assert(Inspect(healer,heal).status==S::Candidate);
    heal.healthDelta=0;assert(Inspect(healer,heal).status==S::NotEvidence);
    heal.healthDelta=-1;assert(Inspect(healer,heal).status==S::NotEvidence);
    healer.exactTargetMembership=V::Unknown;heal.healthDelta=1;
    assert(Inspect(healer,heal).status==S::HoldForReview);
    healer.exactTargetMembership=V::VerifiedYes;
    healer.targetUnit=healer.actorUnit;heal.targetUnit=heal.actorUnit;
    assert(Inspect(healer,heal).status==S::Candidate);
    auto self=c;self.targetUnit=self.actorUnit;bad=o;bad.targetUnit=bad.actorUnit;
    assert(Inspect(self,bad).status==S::NotEvidence);

    // Compose with existing trace without granting any character reward.
    namespace T=NaxxChallenge::RaidParticipantTrace;
    T::Trace trace(a,42,10,100);
    trace.Observe({a,42,10,100,11,T::EventKind::Attached,V::VerifiedYes,V::VerifiedYes});
    trace.Observe(*result.activity);
    AttemptCompletion done{a,100,200,true,true,false};
    T::FinalObservation final{a,42,10,200,11,CharacterKind::Human,
        V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,
        V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,true};
    auto outcome=trace.Finish(done,final);
    assert(outcome.status==ParticipationStatus::Candidate && outcome.personal);
    T::Trace absent(a,42,10,100);
    absent.Observe({a,42,10,100,11,T::EventKind::Attached,V::VerifiedYes,V::VerifiedYes});
    absent.Observe(*result.activity);
    final.connected=V::VerifiedNo;final.attachment=0;
    assert(absent.Finish(done,final).status==ParticipationStatus::NotEligible);
    std::cout<<"PASS effective health role evidence, exact target and attachment, no minimum threshold, trace composition and final absence refusal\n";
}
