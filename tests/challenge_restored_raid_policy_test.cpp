#include "ChallengeRestoredRaidPolicy.h"
#include <cassert>
#include <iostream>
using namespace NaxxChallenge::RestoredRaid;
using R=RosterStatus;
using T=TransitionStatus;
using P=ParticipationStatus;
using V=Verification;

int main()
{
    RaidProofScope naxx{"naxxramas-vanilla",1,0,533,2,100,200};
    RaidProofScope onyxia{"onyxia-vanilla",1,0,249,2,101,201};
    assert(InspectRoster(naxx,NaxxRows,false)==R::ReviewRequired);
    assert(InspectRoster(naxx,NaxxRows,true)==R::Candidate);
    assert(InspectRoster(onyxia,OnyxiaRows,true)==R::Candidate);
    assert(InspectRoster(naxx,OnyxiaRows,true)==R::Drift);
    auto scope=naxx;scope.difficulty=0;
    assert(InspectRoster(scope,NaxxRows,true)==R::WrongScope);
    scope=naxx;scope.raidKey="naxxramas-wotlk";
    assert(InspectRoster(scope,NaxxRows,true)==R::WrongScope);
    scope=naxx;scope.expansion=2;
    assert(InspectRoster(scope,NaxxRows,true)==R::WrongScope);
    for (std::size_t i=0;i<NaxxRows.size();++i)
    {
        auto rows=NaxxRows;rows[i].creditEntry++;
        assert(InspectRoster(naxx,rows,true)==R::Drift);
        rows=NaxxRows;rows[i].bit=31;
        assert(InspectRoster(naxx,rows,true)==R::Drift);
        rows=NaxxRows;rows[i].encounterId+=20;
        assert(InspectRoster(naxx,rows,true)==R::Drift);
        rows=NaxxRows;rows[i].creditType^=1;
        assert(InspectRoster(naxx,rows,true)==R::Drift);
    }
    auto rows=NaxxRows;rows[1]=rows[0];
    assert(InspectRoster(naxx,rows,true)==R::Drift);
    rows=NaxxRows;std::swap(rows[0],rows[14]);
    assert(InspectRoster(naxx,rows,true)==R::Candidate);
    std::array<CreditRow,16> extra{};
    for (std::size_t i=0;i<NaxxRows.size();++i) extra[i]=NaxxRows[i];
    extra[15]={1016,15,0,12345};
    assert(InspectRoster(naxx,extra,true)==R::Drift);
    EncounterAttemptIdentity a{naxx,1009,8,30};
    HorsemenTransition good{a,a,100,120,130,1,59450,0x7f,0x17f,4,true,true,true,false};
    assert(InspectHorsemenTransition(good)==T::Candidate);
    for (unsigned dead=0;dead<4;++dead)
    {
        auto e=good;e.distinctRegisteredDeadHorsemen=dead;
        assert(InspectHorsemenTransition(e)==T::HoldForReview);
    }
    auto e=good;e.distinctRegisteredDeadHorsemen=5;
    assert(InspectHorsemenTransition(e)==T::Invalid);
    e=good;e.acceptedLiveDone=false;
    assert(InspectHorsemenTransition(e)==T::HoldForReview);
    e=good;e.loadedOrRestored=true;
    assert(InspectHorsemenTransition(e)==T::HoldForReview);
    e=good;e.exactRegisteredCreditSource=false;
    assert(InspectHorsemenTransition(e)==T::HoldForReview);
    e=good;e.verifiedOrdering=false;
    assert(InspectHorsemenTransition(e)==T::HoldForReview);
    e=good;e.acceptedStateEvent=e.creditEvent;
    assert(InspectHorsemenTransition(e)==T::Invalid);
    e=good;e.acceptedStateAttempt.attemptGeneration++;
    assert(InspectHorsemenTransition(e)==T::Invalid);
    e=good;e.beforeMask=e.afterMask;
    assert(InspectHorsemenTransition(e)==T::Invalid);
    e=good;e.afterMask|=1u<<10;
    assert(InspectHorsemenTransition(e)==T::Invalid);
    e=good;e.creditType=0;
    assert(InspectHorsemenTransition(e)==T::Invalid);
    e=good;e.creditEntry=351009;
    assert(InspectHorsemenTransition(e)==T::Invalid);
    PersonalEncounter personal{
        {{a,100,130,true,true,false},
         {a,42,10,110,ParticipationSource::ReviewedEncounterParticipation,true},
         {{naxx,42,8,10,130,true,true,true,RuleLifecycle::Active},1009}},
        {a,42,10,130,1,1,CharacterKind::Human,V::VerifiedYes,V::VerifiedYes,
         V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,V::VerifiedYes,true}};
    assert(InspectHorsemenPersonal(good,personal)==P::Candidate);
    auto early=personal;early.evidence.completion.completedEvent=120;
    early.evidence.identified.proof.orderedEvent=120;early.presence.completedEvent=120;
    assert(InspectHorsemenPersonal(good,early)==P::Invalid);
    auto absent=personal;absent.presence.connected=V::VerifiedNo;
    absent.presence.completionAttachment=0;
    assert(InspectHorsemenPersonal(good,absent)==P::NotEligible);
    e=good;e.acceptedLiveDone=false;
    assert(InspectHorsemenPersonal(e,personal)==P::HoldForReview);
    std::cout<<"PASS restored raid roster identity/drift, ordered aggregate Horsemen credit and personal completion boundary\n";
}
