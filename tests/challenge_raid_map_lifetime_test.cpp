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
    std::cout<<"PASS fresh and restored map lifetimes, teardown refusal, identity/mask drift, generation exhaustion and 4000 unique concurrent generations\n";
}
