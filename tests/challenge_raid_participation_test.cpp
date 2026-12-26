#include "ChallengeRaidParticipationPolicy.h"
#include <cassert>
#include <iostream>

using namespace NaxxChallenge::RaidParticipation;
using V=Verification;
using P=ParticipationStatus;
using S=RaidProofStatus;
using L=RuleLifecycle;

int main()
{
    // Synthetic DBC identities and bits, not installed or approved mappings.
    RaidProofScope scope{"fixture-raid",1,0,409,0,100,200};
    RaidProofRequest request{scope,42,10,3,true,true};
    ReviewedRaidCatalogue<3> catalogue{"fixture-raid",1,0,409,0,true,
        {{{9001,0,true},{9002,1,true},{9003,7,false}}}};
    auto make=[&](std::uint32_t id,std::uint32_t index,std::uint64_t start)
    {
        EncounterAttemptIdentity attempt{scope,id,index,start};
        AttemptBackedEncounterProof proof{
            {attempt,start,start+4,true,true,false},
            {attempt,42,10,start+2,ParticipationSource::ReviewedEncounterParticipation,true},
            {{scope,42,index,10,start+4,true,true,true,L::Active},id}};
        return PersonalEncounter{proof,{attempt,42,10,start+4,1,1,CharacterKind::Human,
            V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,
            V::VerifiedYes,V::VerifiedYes,true}};
    };
    auto first=make(9001,0,100),second=make(9002,1,200);
    assert(InspectCompletion(first.evidence,first.presence)==P::Candidate);
    assert(InspectPersonalFullClear(catalogue,request,std::array{first,second},V::VerifiedYes)==S::CandidateComplete);
    assert(InspectPersonalFullClear(catalogue,request,std::array{first},V::VerifiedYes)==S::Incomplete);
    assert(InspectPersonalFullClear(catalogue,request,std::array{first,second},V::Unknown)==S::HoldForReview);
    assert(InspectPersonalFullClear(catalogue,request,std::array{first,second},V::VerifiedNo)==S::Invalid);
    auto changed=second;
    changed.presence.connected=V::VerifiedNo;changed.presence.completionAttachment=0;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::NotEligible);
    assert(InspectPersonalFullClear(catalogue,request,std::array{first,changed},V::VerifiedYes)==S::Incomplete);
    changed=second;changed.presence.completionAttachment=2;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::Candidate);
    assert(InspectPersonalFullClear(catalogue,request,std::array{first,changed},V::VerifiedYes)==S::CandidateComplete);
    changed.presence.attachmentContinuity=V::Unknown;
    assert(InspectPersonalFullClear(catalogue,request,std::array{first,changed},V::VerifiedYes)==S::HoldForReview);
    changed.presence.attachmentContinuity=V::VerifiedNo;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::NotEligible);
    changed=second;changed.presence.kind=CharacterKind::ControlledAlt;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::Candidate);
    changed.presence.eligibility=V::Unknown;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::HoldForReview);
    changed.presence.eligibility=V::VerifiedNo;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::NotEligible);
    changed=second;changed.presence.kind=CharacterKind::Ineligible;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::NotEligible);
    changed.presence.kind=CharacterKind::Unknown;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::HoldForReview);
    changed=second;changed.presence.presentInEncounter=V::VerifiedNo;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::NotEligible);
    changed=second;changed.presence.livingActiveHardcore=V::VerifiedNo;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::NotEligible);
    changed=second;changed.presence.roleAppropriateParticipation=V::VerifiedNo;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::NotEligible);
    changed=second;changed.evidence.participation.source=ParticipationSource::PresenceOnly;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::HoldForReview);
    changed=second;changed.presence.verifiedObservation=false;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::HoldForReview);
    changed=second;changed.presence.guid=43;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::Invalid);
    changed=second;changed.presence.runActivatedAt=11;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::Invalid);
    changed=second;changed.presence.completedEvent++;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::Invalid);
    changed=second;changed.evidence.participation.attempt.attemptGeneration++;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::Invalid);
    changed=second;changed.evidence.completion.loadedOrRestored=true;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::HoldForReview);
    changed=second;changed.presence.attempt.scope.instanceGeneration++;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::Invalid);
    changed=second;changed.presence.attempt.scope.difficulty++;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::Invalid);
    changed=second;changed.evidence.identified.proof.hardcoreAtEvent=L::Failed;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::Invalid);
    assert(InspectPersonalFullClear(catalogue,request,std::array{first,first},V::VerifiedYes)==S::Invalid);
    auto subset=request;subset.requiredEncounterBits=1;
    assert(InspectPersonalFullClear(catalogue,subset,std::array{first},V::VerifiedYes)==S::Invalid);
    auto optional=make(9003,7,300);
    assert(InspectPersonalFullClear(catalogue,request,std::array{first,second,optional},V::VerifiedYes)==S::Invalid);
    // Equal attachment IDs cannot substitute for independently verified continuity.
    changed=second;changed.presence.attachmentContinuity=V::Unknown;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::HoldForReview);
    changed.presence.attachmentContinuity=V::VerifiedNo;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::NotEligible);
    changed=second;changed.presence.participationAttachment=0;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::Invalid);
    changed=second;changed.presence.completionAttachment=0;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::Invalid);
    changed=second;changed.presence.connected=V::Unknown;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::HoldForReview);
    changed=second;changed.presence.roleAppropriateParticipation=V::Unknown;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::HoldForReview);
    changed=second;changed.presence.presentInEncounter=V::Unknown;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::HoldForReview);
    changed=second;changed.presence.completionAttachment=2;
    changed.presence.verifiedObservation=false;
    assert(InspectCompletion(changed.evidence,changed.presence)==P::HoldForReview);
    std::cout<<"PASS attachment continuity cannot be inferred from equal IDs; missing identity and unknown evidence refused or held\n";
    std::cout<<"PASS approved personal raid participation, verified reconnect, absence, controlled-alt eligibility, same-lockout and replay refusal\n";
}
