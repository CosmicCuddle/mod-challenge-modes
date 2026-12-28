#include "ChallengeRestoredRaidCaptureReview.h"
#include <cassert>
#include <iostream>
using namespace NaxxChallenge::RestoredRaidCapture;

static void encounter(Trace& trace,Identity id,Binding const& b,std::uint32_t& mask)
{
    Detail start{Kind::AcceptedState};
    start.bossStateId=b.stateId;start.oldState=0;start.newState=1;
    assert(trace.Observe(id,start));
    Detail credit{Kind::ExactCredit};
    credit.encounterId=b.credit.encounterId;credit.encounterIndex=b.credit.bit;
    credit.creditType=b.credit.creditType;credit.creditEntry=b.credit.creditEntry;
    credit.rosterDifficulty=2;credit.beforeMask=mask;mask|=1u<<b.credit.bit;
    credit.afterMask=mask;credit.creatureEntry=b.expectedCreature;
    credit.creatureGuid=12345+b.expectedCreature;
    assert(trace.Observe(id,credit));
    Detail done=start;done.oldState=1;done.newState=3;
    assert(trace.Observe(id,done));
}

int main()
{
    Identity id{533,42,2};
    Trace trace(id,17,false,0);
    assert(trace.Ready(id,true,0));
    std::uint32_t mask=0;
    // Complete in arbitrary order, deliberately not state-ID order.
    for(auto it=Naxx.rbegin();it!=Naxx.rend();++it) encounter(trace,id,*it,mask);
    auto s=trace.Close();auto c=trace.Snapshot();
    auto good=Inspect(s,c);
    assert(good.status==Status::Reviewed && good.matchedMask==(0x7fffu&~256u) &&
           good.aggregateNeedsProofMask==256u);
    for(std::size_t i=0;i<c.count;++i)
    {
        auto bad=c;bad.records[i].stamp.generation++;
        assert(Inspect(s,bad).status==Status::Inconsistent);
        bad=c;bad.records[i].stamp.event++;
        assert(Inspect(s,bad).status==Status::Inconsistent);
        if(c.records[i].detail.kind==Kind::ExactCredit)
        {
            for(int field=0;field<6;++field)
            {
                bad=c;auto& d=bad.records[i].detail;
                switch(field)
                {
                    case 0: ++d.creditEntry;break;
                    case 1: ++d.encounterIndex;break;
                    case 2: ++d.creatureEntry;break;
                    case 3: d.beforeMask^=1;break;
                    case 4: d.rosterDifficulty=0;break;
                    case 5: d.creatureGuid=0;break;
                }
                assert(Inspect(s,bad).status==Status::Inconsistent);
            }
        }
    }
    auto bad=c;bad.incomplete=true;
    assert(Inspect(s,bad).status==Status::Incomplete);
    bad=c;--bad.count;assert(Inspect(s,bad).status==Status::Incomplete);
    auto wrong=s;wrong.identity.difficulty=0;assert(Inspect(wrong,c).status==Status::Unsupported);
    wrong=s;wrong.identity.mapId=249;assert(Inspect(wrong,c).status==Status::Inconsistent);
    wrong=s;wrong.initialMask=1;assert(Inspect(wrong,c).status==Status::Inconsistent);

    Identity ony{249,43,2};
    Trace dragon(ony,18,false,0);assert(dragon.Ready(ony,true,0));
    mask=0;encounter(dragon,ony,Onyxia,mask);
    auto os=dragon.Close();auto oc=dragon.Snapshot();
    assert(Inspect(os,oc).matchedMask==1);
    auto swapped=oc;std::swap(swapped.records[1].detail,swapped.records[2].detail);
    assert(Inspect(os,swapped).status==Status::Inconsistent);
    Trace restored(ony,19,true,1);assert(restored.Ready(ony,true,1));
    auto prior=Inspect(restored.Close(),restored.Snapshot());
    assert(prior.status==Status::Reviewed && !prior.matchedMask);
    Trace retry(ony,20,false,0);assert(retry.Ready(ony,true,0));
    Detail start{Kind::AcceptedState};start.newState=1;
    Detail fail=start;fail.oldState=1;fail.newState=2;
    assert(retry.Observe(ony,start));assert(retry.Observe(ony,fail));
    mask=0;encounter(retry,ony,Onyxia,mask);
    assert(Inspect(retry.Close(),retry.Snapshot()).matchedMask==1);
    Trace pending(ony,21,false,0);assert(pending.Ready(ony,true,0));
    assert(pending.Observe(ony,start));
    assert(Inspect(pending.Close(),pending.Snapshot()).status==Status::Incomplete);
    std::cout<<"PASS restored capture correlation: all sixteen mappings, wrong source/bit/order/generation refusal, saved mask exclusion and aggregate hold\n";
}
