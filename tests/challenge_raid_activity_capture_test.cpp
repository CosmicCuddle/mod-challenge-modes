#include "ChallengeRaidMapLifetime.h"
#include <cassert>
#include <iostream>
using namespace NaxxChallenge::RaidMapLifetime;
int main()
{
    Identity id{533,123,2};
    Activity damage{};
    damage.kind=ActivityKind::Damage;damage.actor=11;damage.target=22;damage.healthDelta=-1;
    Trace off(id,1,false,0);
    assert(off.Ready(id,true,0));
    assert(!off.ObserveActivity(id,damage) && !off.SnapshotActivity());

    Trace on(id,2,false,0,true);
    assert(!on.ObserveActivity(id,damage));
    assert(on.Ready(id,true,0));
    assert(on.ObserveActivity(id,damage));
    Detail start{Kind::AcceptedState};start.bossStateId=6;start.newState=1;
    auto first=on.Observe(id,start);
    assert(first && first->event==1);
    assert(on.ObserveActivity(id,damage));
    for(std::size_t k=1;k<ActivityKinds;++k)
    {
        Activity a=damage;a.kind=static_cast<ActivityKind>(k);
        if(a.kind==ActivityKind::PetDamage || a.kind==ActivityKind::PetHealing) a.owner=33;
        assert(on.ObserveActivity(id,a));
    }
    Detail credit{Kind::ExactCredit};credit.encounterId=1001;credit.encounterIndex=0;
    credit.creditEntry=351009;credit.rosterDifficulty=2;credit.afterMask=1;
    credit.creatureEntry=351009;credit.creatureGuid=44;
    auto second=on.Observe(id,credit);
    assert(second && second->event==2);
    assert(on.ObserveActivity(id,damage));
    auto sample=on.SnapshotActivity();
    assert(sample && !sample->incomplete && sample->seen==ActivityKinds+2);
    assert(sample->samples[0].generation==2 && sample->samples[0].boundaryEvent==0);
    assert(sample->samples[1].boundaryEvent==1 && sample->samples[1].ordinal==2);
    assert(sample->samples[sample->count-1].boundaryEvent==2);
    assert(sample->counts[0]==3);
    for(std::size_t k=1;k<ActivityKinds;++k) assert(sample->counts[k]==1);
    assert(on.Snapshot().count==2 && !on.Snapshot().incomplete);
    on.Close();assert(!on.ObserveActivity(id,damage));
    assert(on.SnapshotActivity()->seen==ActivityKinds+2);

    Trace overflow(id,3,false,0,true);assert(overflow.Ready(id,true,0));
    for(std::size_t i=0;i<ActivityLimit;++i) assert(overflow.ObserveActivity(id,damage));
    assert(!overflow.ObserveActivity(id,damage));
    auto over=overflow.SnapshotActivity();
    assert(over->incomplete && over->count==ActivityLimit && over->seen==ActivityLimit+1);
    assert(over->counts[0]==ActivityLimit+1 && over->samples.back().ordinal==ActivityLimit);
    assert(!overflow.Snapshot().incomplete); // candidate overflow does not corrupt boss trace

    Trace wrong(id,4,false,0,true);assert(wrong.Ready(id,true,0));
    assert(!wrong.ObserveActivity({533,124,2},damage));
    assert(wrong.SnapshotActivity()->incomplete && wrong.SnapshotActivity()->seen==0);
    auto pet=damage;pet.kind=ActivityKind::PetDamage;
    assert(!wrong.ObserveActivity(id,pet));
    pet.owner=pet.actor;assert(!wrong.ObserveActivity(id,pet));
    pet.owner=33;assert(wrong.ObserveActivity(id,pet));
    auto invalid=damage;invalid.kind=ActivityKind::Count;
    assert(!wrong.ObserveActivity(id,invalid));
    invalid=damage;invalid.owner=33;assert(!wrong.ObserveActivity(id,invalid));
    invalid=damage;invalid.target=0;assert(!wrong.ObserveActivity(id,invalid));
    Trace incomplete(id,5,false,0,true);assert(incomplete.Ready(id,true,0));
    assert(incomplete.ObserveActivity(id,damage));
    incomplete.Invalidate();
    assert(incomplete.SnapshotActivity()->incomplete && !incomplete.ObserveActivity(id,damage));
    Trace legacy(id,6,false,0,true);assert(legacy.Ready(id,true,0));
    assert(legacy.Observe(id,Kind::AcceptedState));
    assert(legacy.SnapshotActivity()->incomplete);
    namespace Life=NaxxChallenge::RaidCreatureLife;
    Life::Key key{500,123,351009};
    Life::Tracker lives;
    assert(lives.Lookup(key)==0);
    assert(lives.Observe(key,Life::Event::Add));
    auto firstLife=lives.Lookup(key);
    assert(firstLife!=0);
    assert(lives.Observe(key,Life::Event::BeforeRespawn));
    assert(lives.Lookup(key)==0);
    assert(lives.Observe(key,Life::Event::AfterRespawn));
    auto secondLife=lives.Lookup(key);
    assert(secondLife!=0 && secondLife!=firstLife);
    assert(lives.Observe(key,Life::Event::Remove));
    assert(lives.Lookup(key)==0);
    assert(lives.Observe(key,Life::Event::Add));
    assert(lives.Lookup(key)>secondLife);
    assert(!lives.Observe(key,Life::Event::Add));
    assert(lives.Incomplete() && lives.Lookup(key)==0);
    Life::Tracker missed;
    assert(!missed.Observe(key,Life::Event::AfterRespawn));
    assert(missed.Incomplete());
    Life::Tracker reused;
    assert(reused.Observe(key,Life::Event::Add));
    auto other=key;other.spawn++;
    assert(!reused.Observe(other,Life::Event::Remove));
    assert(reused.Incomplete() && reused.Lookup(key)==0);
    Life::Tracker bounded;
    for(std::uint64_t i=1;i<=64;++i)
        assert(bounded.Observe({i,static_cast<std::uint32_t>(i),351009},Life::Event::Add));
    assert(!bounded.Observe({65,65,351009},Life::Event::Add));
    assert(bounded.Incomplete());
    Trace lifeTrace(id,20,false,0,true);
    assert(lifeTrace.ObserveCreatureLife(id,key,Life::Event::Add));
    assert(lifeTrace.CreatureLife(id,key)==0);
    assert(lifeTrace.Ready(id,true,0));
    assert(lifeTrace.CreatureLife(id,key)!=0);
    assert(lifeTrace.CreatureLife({533,124,2},key)==0);
    assert(!lifeTrace.ObserveCreatureLife(id,key,Life::Event::AfterRespawn));
    assert(lifeTrace.SnapshotActivity()->lifeIncomplete);
    lifeTrace.Close();
    assert(lifeTrace.CreatureLife(id,key)==0);
    std::cout<<"PASS creature lifecycle token renewal, same-GUID respawn, removal/readd, missing/duplicate and capacity refusal\n";
    std::cout<<"PASS bounded native activity candidates, all nine categories, encounter boundary order, opt-in, overflow and identity refusal\n";
}
