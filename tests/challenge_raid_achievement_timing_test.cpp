#include "ChallengeCandidateAchievementCatalogue.h"
#include <cassert>
#include <iostream>
using namespace NaxxChallenge::RaidAchievementTiming;
using D=Decision;
using V=Verification;
using A=NativeAchievementState;

static PersonalEncounter make(RaidProofScope scope, unsigned id, unsigned bit, std::uint64_t start)
{
    EncounterAttemptIdentity attempt{scope,id,bit,start};
    return {{{attempt,start,start+4,true,true,false},
             {attempt,42,10,start+2,ParticipationSource::ReviewedEncounterParticipation,true},
             {{scope,42,bit,10,start+4,true,true,true,RuleLifecycle::Active},id}},
            {attempt,42,10,start+4,1,1,CharacterKind::Human,V::VerifiedYes,V::VerifiedYes,
             V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,true}};
}
static CompletionContext context(PersonalEncounter const& last,A ordinary)
{
    return {Trigger::AcceptedLiveEncounter,ordinary,last.evidence.completion.attempt,42,10,
        last.evidence.completion.completedEvent,V::VerifiedYes,V::VerifiedYes,V::VerifiedNo};
}
int main()
{
    RaidProofScope scope{"fixture-raid",1,0,409,0,100,200};
    RaidProofRequest request{scope,42,10,3,true,true};
    ReviewedRaidCatalogue<2> catalogue{"fixture-raid",1,0,409,0,true,{{{9001,0,true},{9002,1,true}}}};
    auto first=make(scope,9001,0,100),last=make(scope,9002,1,200);
    std::array events{first,last};
    auto c=context(last,A::NewlyEarned);
    auto decide=[&](CompletionContext const& value)
    {return InspectAtCompletion(catalogue,request,events,V::VerifiedYes,value);};
    for (auto ordinary:{A::NewlyEarned,A::AlreadyOwned,A::NotAwarded,A::SuppressedByProgression})
    {
        c.ordinary=ordinary;
        assert(decide(c)==D::CandidateAtCompletion);
    }
    c=context(last,A::NewlyEarned);c.trigger=Trigger::OrdinaryAchievementOnly;
    assert(decide(c)==D::NoNewAward);
    c.trigger=Trigger::HistoricalLoad;
    assert(decide(c)==D::NoNewAward);
    c=context(last,A::AlreadyOwned);c.priorHardcoreAward=V::VerifiedYes;
    assert(decide(c)==D::NoNewAward);
    c.priorHardcoreAward=V::Unknown;
    assert(decide(c)==D::HoldForReview);
    c=context(last,A::NotAwarded);c.reviewedNativeCompletion=V::Unknown;
    assert(decide(c)==D::HoldForReview);
    c=context(last,A::NotAwarded);c.dedicatedAssetReviewed=V::VerifiedNo;
    assert(decide(c)==D::HoldForReview);
    c=context(last,A::NewlyEarned);c.guid++;
    assert(decide(c)==D::Invalid);
    c=context(last,A::NewlyEarned);c.acceptedEvent++;
    assert(decide(c)==D::Invalid);
    c=context(first,A::NewlyEarned);
    assert(decide(c)==D::Invalid);
    assert(InspectAtCompletion(catalogue,request,std::array{first},V::VerifiedYes,c)==D::NoNewAward);
    c=context(last,A::NewlyEarned);
    assert(InspectAtCompletion(catalogue,request,events,V::Unknown,c)==D::HoldForReview);
    auto absent=events;absent[1].presence.connected=V::VerifiedNo;absent[1].presence.completionAttachment=0;
    assert(InspectAtCompletion(catalogue,request,absent,V::VerifiedYes,c)==D::NoNewAward);
    auto failed=events;failed[1].evidence.identified.proof.hardcoreAtEvent=RuleLifecycle::Failed;
    assert(InspectAtCompletion(catalogue,request,failed,V::VerifiedYes,c)==D::Invalid);

    RaidProofScope ony{"onyxia-vanilla",1,0,249,2,101,201};
    RaidProofRequest onyr{ony,42,10,1,true,true};
    ReviewedRaidCatalogue<1> onyc{"onyxia-vanilla",1,0,249,2,true,{{{895,0,true}}}};
    auto dragon=make(ony,895,0,100);
    assert(InspectAtCompletion(onyc,onyr,std::array{dragon},V::VerifiedYes,
        context(dragon,A::SuppressedByProgression))==D::CandidateAtCompletion);
    auto drift=onyc;drift.encounters[0].encounterId=707;
    assert(InspectAtCompletion(drift,onyr,std::array{dragon},V::VerifiedYes,
        context(dragon,A::SuppressedByProgression))==D::Invalid);
    RaidProofScope naxx{"naxxramas-vanilla",1,0,533,2,102,202};
    RaidProofRequest nr{naxx,42,10,0x7fff,true,true};
    ReviewedRaidCatalogue<15> nc{"naxxramas-vanilla",1,0,533,2,true,{}};
    std::array<PersonalEncounter,15> clear{};
    for (std::size_t i=0;i<clear.size();++i)
    {
        auto row=NaxxChallenge::RestoredRaid::NaxxRows[i];
        nc.encounters[i]={row.encounterId,row.bit,true};
        clear[i]=make(naxx,row.encounterId,row.bit,100+10*i);
    }
    auto const& horse=clear[8].evidence.completion;
    NaxxChallenge::RestoredRaid::HorsemenTransition ht{horse.attempt,horse.attempt,horse.startedEvent,
        horse.startedEvent+3,horse.completedEvent,1,59450,0xff,0x1ff,4,true,true,true,false};
    auto nctx=context(clear.back(),A::SuppressedByProgression);
    assert(InspectAtCompletion(nc,nr,clear,V::VerifiedYes,nctx)==D::HoldForReview);
    assert(InspectAtCompletion(nc,nr,clear,V::VerifiedYes,nctx,ht)==D::CandidateAtCompletion);
    auto bad=ht;bad.acceptedLiveDone=false;
    assert(InspectAtCompletion(nc,nr,clear,V::VerifiedYes,nctx,bad)==D::HoldForReview);
    bad=ht;bad.acceptedStateEvent=ht.creditEvent;
    assert(InspectAtCompletion(nc,nr,clear,V::VerifiedYes,nctx,bad)==D::Invalid);
    auto partial=nc;partial.encounters[0].required=false;
    assert(InspectAtCompletion(partial,nr,clear,V::VerifiedYes,nctx,ht)==D::Invalid);
    // A valid native completion is not enough without authenticated presence.
    c=context(last,A::NewlyEarned);
    auto uncertain=events;
    uncertain[1].presence.attachmentContinuity=V::Unknown;
    assert(InspectAtCompletion(catalogue,request,uncertain,V::VerifiedYes,c)==D::HoldForReview);
    uncertain=events;uncertain[1].presence.roleAppropriateParticipation=V::Unknown;
    assert(InspectAtCompletion(catalogue,request,uncertain,V::VerifiedYes,c)==D::HoldForReview);
    uncertain=events;uncertain[1].presence.completionAttachment=2;
    assert(InspectAtCompletion(catalogue,request,uncertain,V::VerifiedYes,c)==D::CandidateAtCompletion);
    uncertain[1].presence.verifiedObservation=false;
    assert(InspectAtCompletion(catalogue,request,uncertain,V::VerifiedYes,c)==D::HoldForReview);
    uncertain=events;uncertain[1].presence.attempt.scope.instanceGeneration++;
    assert(InspectAtCompletion(catalogue,request,uncertain,V::VerifiedYes,c)==D::Invalid);
    c.priorHardcoreAward=V::VerifiedYes;
    assert(InspectAtCompletion(catalogue,request,events,V::VerifiedYes,c)==D::NoNewAward);
    std::cout<<"PASS achievement timing preserves authenticated participation and prior award guards\n";
    std::cout<<"PASS natural raid achievement timing policy, normal award independence, no replay, exact full-clear event and restored aggregate guard\n";
    using NaxxChallenge::CandidateAchievementCatalogue::InspectRaidCandidate;
    auto dc=context(dragon,A::SuppressedByProgression);
    assert(InspectRaidCandidate(onyc,onyr,std::array{dragon},V::VerifiedYes,dc)==6315);
    dc.trigger=Trigger::HistoricalLoad;
    assert(!InspectRaidCandidate(onyc,onyr,std::array{dragon},V::VerifiedYes,dc));
    dc=context(dragon,A::AlreadyOwned);dc.priorHardcoreAward=V::VerifiedYes;
    assert(!InspectRaidCandidate(onyc,onyr,std::array{dragon},V::VerifiedYes,dc));
    dc=context(dragon,A::NotAwarded);
    assert(!InspectRaidCandidate(onyc,onyr,std::array{dragon},V::Unknown,dc));
    assert(!InspectRaidCandidate(onyc,onyr,std::array<PersonalEncounter,0>{},V::VerifiedYes,dc));
    auto missing=dragon;missing.presence.connected=V::VerifiedNo;
    assert(!InspectRaidCandidate(onyc,onyr,std::array{missing},V::VerifiedYes,dc));
    assert(!InspectRaidCandidate(onyc,onyr,std::array{dragon},V::VerifiedYes,dc,ht));
    assert(InspectRaidCandidate(nc,nr,clear,V::VerifiedYes,nctx,ht)==6316);
    assert(!InspectRaidCandidate(nc,nr,clear,V::VerifiedYes,nctx));
    assert(!InspectRaidCandidate(nc,nr,clear,V::VerifiedYes,nctx,bad));
    assert(!InspectRaidCandidate(partial,nr,clear,V::VerifiedYes,nctx,ht));
    assert(!InspectRaidCandidate(catalogue,request,events,V::VerifiedYes,context(last,A::NewlyEarned)));
}
