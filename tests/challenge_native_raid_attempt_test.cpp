#include "ChallengeNativeRaidAttempt.h"
#include <cassert>
#include <iostream>
using namespace NaxxChallenge::NativeRaidAttempt;
using V=Verification;
using S=Status;
using E=EventKind;
using NS=NativeState;
using O=CreditOrder;

static Observation state(ReviewedMapping const& m,std::uint64_t event,NS oldState,NS newState)
{
    Observation e{m.attempt,event,E::AcceptedState,V::VerifiedYes};
    e.bossStateId=m.bossStateId;
    e.oldState=oldState;
    e.newState=newState;
    return e;
}
static Observation credit(ReviewedMapping const& m,std::uint64_t event)
{
    Observation e{m.attempt,event,E::ExactCredit,V::VerifiedYes};
    e.rosterDifficulty=m.rosterDifficulty;
    e.creditType=m.creditType;
    e.creditEntry=m.creditEntry;
    e.creditSource=m.registeredCreditSource;
    e.beforeMask=1u;
    e.afterMask=e.beforeMask|(1u<<m.attempt.encounterIndex);
    return e;
}

int main()
{
    RaidProofScope scope{"fixture",1,0,409,0,100,200};
    ReviewedMapping m{{scope,671,3,10},8,0,0,12018,10001,O::AfterDone,V::VerifiedYes};
    auto start=state(m,100,NS::NotStarted,NS::InProgress);
    auto done=state(m,110,NS::InProgress,NS::Done);
    auto bit=credit(m,120);
    std::array events{start,done,bit};
    auto inspect=[&](auto const& seq){return Inspect(m,seq,V::VerifiedYes,V::VerifiedYes);};
    auto result=inspect(events);
    assert(result.status==S::Candidate && result.completion);
    assert(result.completion->attempt==m.attempt && result.completion->startedEvent==100 &&
           result.completion->completedEvent==120 && result.completion->acceptedLiveCompletion);
    assert(inspect(std::array{start,done}).status==S::Incomplete);
    assert(inspect(std::array{start}).status==S::Incomplete);
    assert(inspect(std::array<Observation,0>{}).status==S::Incomplete);
    assert(inspect(std::array{done,bit}).status==S::Invalid);
    assert(inspect(std::array{start,bit}).status==S::Invalid);
    assert(inspect(std::array{start,done,bit,bit}).status==S::Invalid);
    auto e=events;e[2].beforeMask=e[2].afterMask;
    assert(inspect(e).status==S::Invalid);
    e=events;e[2].afterMask|=16u;assert(inspect(e).status==S::Invalid);
    e=events;e[2].creditSource++;assert(inspect(e).status==S::Invalid);
    e=events;e[2].creditType=1;assert(inspect(e).status==S::Invalid);
    e=events;e[2].creditEntry++;assert(inspect(e).status==S::Invalid);
    e=events;e[2].rosterDifficulty=1;assert(inspect(e).status==S::Invalid);
    e=events;e[1].bossStateId++;assert(inspect(e).status==S::Invalid);
    e=events;e[2].attempt.attemptGeneration++;assert(inspect(e).status==S::Invalid);
    e=events;e[2].attempt.scope.instanceGeneration++;assert(inspect(e).status==S::Invalid);
    e=events;e[2].attempt.scope.difficulty++;assert(inspect(e).status==S::Invalid);
    e=events;e[2].event=110;assert(inspect(e).status==S::Invalid);
    e=events;e[2].event=109;assert(inspect(e).status==S::Invalid);
    e=events;e[0].oldState=NS::Loading;assert(inspect(e).status==S::HoldForReview);
    e=events;e[1].newState=NS::Failed;assert(inspect(e).status==S::HoldForReview);
    e=events;e[1].newState=NS::Special;assert(inspect(e).status==S::HoldForReview);
    e=events;e[1].kind=E::Discontinuity;assert(inspect(e).status==S::HoldForReview);
    e=events;e[1].nativeProvenance=V::Unknown;assert(inspect(e).status==S::HoldForReview);
    e=events;e[1].nativeProvenance=V::VerifiedNo;assert(inspect(e).status==S::Invalid);
    assert(Inspect(m,events,V::Unknown,V::VerifiedYes).status==S::HoldForReview);
    assert(Inspect(m,events,V::VerifiedYes,V::Unknown).status==S::HoldForReview);
    auto unreviewed=m;unreviewed.mappingReviewed=V::Unknown;
    assert(Inspect(unreviewed,events,V::VerifiedYes,V::VerifiedYes).status==S::HoldForReview);
    auto retry=m;retry.attempt.attemptGeneration++;
    assert(Inspect(retry,events,V::VerifiedYes,V::VerifiedYes).status==S::Invalid);

    // The two orderings require an explicit mapping, never inferred from
    // which observation happens to arrive first.
    m.order=O::BeforeDone;
    events={start,credit(m,110),state(m,120,NS::InProgress,NS::Done)};
    assert(inspect(events).status==S::Candidate);
    m.order=O::AfterDone;assert(inspect(events).status==S::Invalid);

    RaidProofScope naxx{"naxxramas-vanilla",1,0,533,2,101,201};
    ReviewedMapping hm{{naxx,1009,8,20},8,2,1,59450,10002,O::BeforeDone,V::VerifiedYes};
    auto hs=state(hm,200,NS::NotStarted,NS::InProgress);
    auto hc=credit(hm,210);
    auto hd=state(hm,220,NS::InProgress,NS::Done);
    std::array hEvents{hs,hc,hd};
    auto hi=[&](auto const& proof){return Inspect(hm,hEvents,V::VerifiedYes,V::VerifiedYes,proof);};
    assert(hi(std::nullopt).status==S::HoldForReview);
    NaxxChallenge::RestoredRaid::HorsemenTransition h{hm.attempt,hm.attempt,200,210,220,
        1,59450,hc.beforeMask,hc.afterMask,4,true,true,true,false};
    assert(hi(h).status==S::Candidate);
    auto bad=h;bad.distinctRegisteredDeadHorsemen=3;
    assert(hi(bad).status==S::HoldForReview);
    bad=h;bad.acceptedStateEvent++;assert(hi(bad).status==S::Invalid);
    bad=h;bad.beforeMask|=4u;bad.afterMask|=4u;assert(hi(bad).status==S::Invalid);
    bad=h;bad.loadedOrRestored=true;assert(hi(bad).status==S::HoldForReview);
    hm.order=O::AfterDone;assert(hi(h).status==S::Invalid);
    std::cout<<"PASS bounded native raid attempt join, both reviewed credit orders, replay/reset/foreign identity refusal, restored aggregate proof\n";
}
