#include "ChallengeRaidMapLifetime.h"
#include <array>
#include <cassert>
#include <iostream>
#include <thread>
#include <vector>
#include <algorithm>
using namespace NaxxChallenge::RaidMapLifetime;
int main()
{
    GenerationSource ids;
    Identity id{533,123,2};
    auto first=ids.Next();
    Trace fresh(id,first,false,0);
    assert(!fresh.Observe(id,Kind::AcceptedState));
    assert(fresh.Ready(id,true,0));
    auto a=fresh.Observe(id,Kind::AcceptedState);
    auto b=fresh.Observe(id,Kind::ExactCredit);
    assert(a && b && a->generation==first && a->event==1 && b->event==2);
    auto summary=fresh.Close();
    assert(summary.phase==Phase::Ready && !summary.loaded && summary.stateCount==1 && summary.creditCount==1);
    assert(!fresh.Observe(id,Kind::AcceptedState));
    assert(!fresh.Ready(id,true,0));
    assert(fresh.Close().phase==Phase::Closed);
    auto second=ids.Next();
    assert(second!=first);
    Trace restored(id,second,true,0x100);
    assert(!restored.Observe(id,Kind::ExactCredit));
    assert(restored.Ready(id,true,0x100));
    auto credit=restored.Observe(id,Kind::ExactCredit);
    assert(credit && credit->generation==second && credit->event==1);
    summary=restored.Close();
    assert(summary.loaded && summary.initialMask==0x100 && summary.creditCount==1);

    Trace maskDrift(id,ids.Next(),true,1);
    assert(!maskDrift.Ready(id,true,2) && !maskDrift.Observe(id,Kind::ExactCredit));
    Trace noScript(id,ids.Next(),false,0);
    assert(!noScript.Ready(id,false,0));
    Trace duplicate(id,ids.Next(),false,0);
    assert(duplicate.Ready(id,true,0) && !duplicate.Ready(id,true,0));
    assert(!duplicate.Observe(id,Kind::AcceptedState));
    Trace wrong(id,ids.Next(),false,0);
    assert(wrong.Ready(id,true,0));
    assert(!wrong.Observe({533,124,2},Kind::AcceptedState));
    assert(!wrong.Observe(id,Kind::AcceptedState));
    Trace badMask(id,ids.Next(),false,1);
    assert(!badMask.Ready(id,true,1));
    Trace invalid(id,0,false,0);
    assert(!invalid.Ready(id,true,0));
    Trace invalidated(id,ids.Next(),false,0);
    invalidated.Invalidate();
    assert(!invalidated.Ready(id,true,0));
    GenerationSource end(std::numeric_limits<std::uint64_t>::max()-1);
    assert(end.Next()==std::numeric_limits<std::uint64_t>::max());
    assert(end.Next()==0 && end.Next()==0);

    // Independent map creation threads must never receive the same process
    // generation. The counters serialize observation ordering, not native
    // event provenance or DataMap ownership.
    GenerationSource concurrent;
    std::array<std::vector<std::uint64_t>,4> values;
    std::vector<std::thread> threads;
    for (auto& v:values)
        threads.emplace_back([&concurrent,&v]{for (unsigned n=0;n<1000;++n)v.push_back(concurrent.Next());});
    for (auto& t:threads)t.join();
    std::vector<std::uint64_t> all;
    for(auto const& v:values)all.insert(all.end(),v.begin(),v.end());
    std::sort(all.begin(),all.end());
    for (unsigned i=0;i<all.size();++i)assert(all[i]==i+1);
    // Detailed capture uses the same sequence and mutex as lifetime counts.
    Trace detailed(id,ids.Next(),false,0);
    Detail start{Kind::AcceptedState};
    start.bossStateId=12;start.oldState=0;start.newState=1;
    Detail creditDetail{Kind::ExactCredit};
    creditDetail.encounterId=1009;creditDetail.encounterIndex=8;
    creditDetail.creditType=1;creditDetail.creditEntry=59450;
    creditDetail.rosterDifficulty=2;creditDetail.beforeMask=1;
    creditDetail.afterMask=257;creditDetail.creatureEntry=351037;
    creditDetail.creatureSpawn=456;creditDetail.creatureGuid=123456;
    Detail done=start;done.oldState=1;done.newState=3;
    assert(!detailed.Observe(id,start));
    assert(detailed.Ready(id,true,0));
    assert(detailed.Observe(id,start));
    assert(detailed.Observe(id,creditDetail));
    assert(detailed.Observe(id,done));
    auto capture=detailed.Snapshot();
    assert(capture.count==3 && !capture.incomplete);
    assert(capture.records[0].stamp.event==1 && capture.records[0].detail.bossStateId==12);
    assert(capture.records[1].stamp.event==2 && capture.records[1].detail.encounterId==1009);
    assert(capture.records[1].detail.afterMask==257 && capture.records[1].detail.creatureSpawn==456);
    assert(capture.records[2].stamp.event==3 && capture.records[2].detail.newState==3);
    detailed.Close();
    assert(!detailed.Observe(id,start) && detailed.Snapshot().count==3);

    Trace overflow(id,ids.Next(),false,0);
    assert(overflow.Ready(id,true,0));
    for (std::size_t i=0;i<CaptureLimit+1;++i) assert(overflow.Observe(id,start));
    capture=overflow.Snapshot();
    assert(capture.count==CaptureLimit && capture.incomplete);
    assert(capture.records.front().stamp.event==1 && capture.records.back().stamp.event==CaptureLimit);
    assert(overflow.Close().stateCount==CaptureLimit+1);

    Trace malformed(id,ids.Next(),false,0);
    assert(malformed.Ready(id,true,0));
    auto bad=creditDetail;bad.afterMask|=2;
    assert(!malformed.Observe(id,bad));
    assert(malformed.Snapshot().incomplete && !malformed.Observe(id,start));

    Trace absentSource(id,ids.Next(),false,0);
    assert(absentSource.Ready(id,true,0));
    bad=creditDetail;bad.creatureGuid=0;
    assert(absentSource.Observe(id,bad));
    assert(absentSource.Snapshot().incomplete && absentSource.Snapshot().count==1);

    Trace lost(id,ids.Next(),false,0);
    assert(lost.Ready(id,true,0));
    assert(lost.Observe(id,start));
    lost.Invalidate();
    assert(lost.Snapshot().incomplete);
    assert(fresh.Snapshot().incomplete); // legacy count-only path
    assert(maskDrift.Snapshot().incomplete);
    std::cout<<"PASS detailed numeric capture, exact masks, bounded overflow, incomplete source and invalidation refusal\n";
    std::cout<<"PASS fresh and restored map lifetimes, teardown refusal, identity/mask drift, generation exhaustion and 4000 unique concurrent generations\n";
}
