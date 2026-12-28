#include "ChallengeHorsemenCaptureReview.h"
#include <cassert>
#include <iostream>
using namespace NaxxChallenge::HorsemenCapture;
int main()
{
    Identity id{533,123,2};
    Trace trace(id,7,false,0);
    assert(trace.Ready(id,true,0));
    Detail start{Kind::AcceptedState};start.bossStateId=12;start.newState=1;
    for(std::size_t i=0;i<4;++i)
        start.horsemen[i]={100+i,200+i,Entries[i],static_cast<std::uint32_t>(300+i),true,true};
    assert(trace.Observe(id,start));
    Detail credit{Kind::ExactCredit};credit.encounterId=1009;credit.encounterIndex=8;
    credit.creditType=1;credit.creditEntry=59450;credit.rosterDifficulty=2;credit.afterMask=256;
    credit.horsemen=start.horsemen;
    for(auto& m:credit.horsemen)m.alive=false;
    credit.creatureGuid=100;credit.creatureEntry=351037;credit.creatureSpawn=300;
    assert(trace.Observe(id,credit));
    auto done=start;done.oldState=1;done.newState=3;done.horsemen=credit.horsemen;
    assert(trace.Observe(id,done));
    auto s=trace.Close();auto c=trace.Snapshot();
    assert(Inspect(s,c,false)==Status::Corroborated);
    assert(Inspect(s,c,true)==Status::Incomplete);
    for(std::size_t i=0;i<4;++i)
    {
        auto wrong=c;wrong.records[0].detail.horsemen[i].alive=false;
        assert(Inspect(s,wrong,false)==Status::Incomplete);
        wrong=c;wrong.records[1].detail.horsemen[i].alive=true;
        assert(Inspect(s,wrong,false)==Status::Incomplete);
        wrong=c;wrong.records[2].detail.horsemen[i].registered=false;
        assert(Inspect(s,wrong,false)==Status::Incomplete);
        wrong=c;wrong.records[1].detail.horsemen[i].life+=99;
        assert(Inspect(s,wrong,false)==Status::Inconsistent);
        wrong=c;wrong.records[2].detail.horsemen[i].guid+=99;
        assert(Inspect(s,wrong,false)==Status::Inconsistent);
        wrong=c;wrong.records[1].detail.horsemen[i].spawn=0;
        assert(Inspect(s,wrong,false)==Status::Incomplete);
    }
    auto wrong=c;wrong.records[1].detail.horsemen[3].guid=100;
    assert(Inspect(s,wrong,false)==Status::Incomplete);
    wrong=c;wrong.records[1].detail.creatureGuid=101;
    assert(Inspect(s,wrong,false)==Status::Inconsistent);
    wrong=c;wrong.incomplete=true;
    assert(Inspect(s,wrong,false)==Status::Incomplete);
    auto foreign=s;foreign.identity.difficulty=0;
    assert(Inspect(foreign,c,false)==Status::Unsupported);
    std::cout<<"PASS four distinct registered Horsemen lifetimes, alive start/dead credit and DONE, original Mograine source, missing and reused member refusal\n";
}
