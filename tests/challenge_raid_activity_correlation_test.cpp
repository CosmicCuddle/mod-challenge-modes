#include "ChallengeRaidActivityCorrelation.h"
#include <cassert>
#include <iostream>
using namespace NaxxChallenge::RaidActivityCorrelation;
int main()
{
    Identity id{533,123,2};
    Trace trace(id,7,false,0,true);
    assert(trace.Ready(id,true,0));
    Activity hit{};hit.kind=ActivityKind::Damage;hit.actor=10;hit.target=99;
    hit.targetEntry=351009;hit.healthDelta=-1;
    auto add=[&](Activity const& a){assert(trace.ObserveActivity(id,a));};
    auto state=[&](unsigned boss,unsigned old,unsigned next){
        Detail d{Kind::AcceptedState};d.bossStateId=boss;d.oldState=old;d.newState=next;
        assert(trace.Observe(id,d));
    };
    auto credit=[&](unsigned encounter,unsigned bit,unsigned entry,unsigned guid,unsigned before){
        Detail d{Kind::ExactCredit};d.encounterId=encounter;d.encounterIndex=bit;
        d.creditEntry=entry;d.rosterDifficulty=2;d.beforeMask=before;
        d.afterMask=before|(1u<<bit);d.creatureEntry=entry;d.creatureGuid=guid;
        assert(trace.Observe(id,d));
    };
    add(hit); // no attempt
    state(6,0,1);add(hit);
    state(6,1,2); // failed attempt
    state(6,2,1);add(hit);
    state(7,0,1); // overlapping encounter with distinct source
    Activity second=hit;second.target=100;second.targetEntry=351007;add(second);
    auto other=hit;other.target=101;add(other);
    auto pet=hit;pet.kind=ActivityKind::PetDamage;pet.actor=12;pet.owner=10;add(pet);
    auto heal=hit;heal.kind=ActivityKind::Healing;heal.healthDelta=1;add(heal);
    auto kill=hit;kill.kind=ActivityKind::PreRewardKill;kill.healthDelta=0;add(kill);
    credit(1001,0,351009,99,0);
    add(hit); // after credit, not counted
    state(6,1,3);
    credit(1002,1,351007,100,1);
    state(7,1,3);
    add(second);
    auto s=trace.Close();auto c=trace.Snapshot();auto a=*trace.SnapshotActivity();
    auto result=Inspect(s,c,a);
    assert(result.status==Status::Reviewed && result.directCandidates[0]==3 &&
           result.directCandidates[1]==1 && result.unresolved==6);
    auto bad=a;bad.incomplete=true;assert(Inspect(s,c,bad).status==Status::Incomplete);
    bad=a;bad.samples[2].generation++;assert(Inspect(s,c,bad).status==Status::Inconsistent);
    bad=a;bad.samples[2].ordinal++;assert(Inspect(s,c,bad).status==Status::Inconsistent);
    bad=a;bad.samples[2].boundaryEvent=0;assert(Inspect(s,c,bad).status==Status::Inconsistent);
    bad=a;bad.counts[0]++;assert(Inspect(s,c,bad).status==Status::Inconsistent);
    bad=a;bad.samples[2].activity.targetEntry++;auto changed=Inspect(s,c,bad);
    assert(changed.status==Status::Reviewed && changed.directCandidates[0]==2 && changed.unresolved==7);
    auto wrong=s;wrong.identity.difficulty=0;assert(Inspect(wrong,c,a).status==Status::Unsupported);

    // Horsemen aggregate never becomes a direct-match candidate.
    Trace aggregate(id,8,false,0,true);assert(aggregate.Ready(id,true,0));
    Detail start{Kind::AcceptedState};start.bossStateId=12;start.newState=1;
    assert(aggregate.Observe(id,start));
    Activity h=hit;h.target=300;h.targetEntry=351037;assert(aggregate.ObserveActivity(id,h));
    Detail spell{Kind::ExactCredit};spell.encounterId=1009;spell.encounterIndex=8;
    spell.creditType=1;spell.creditEntry=59450;spell.rosterDifficulty=2;
    spell.afterMask=256;spell.creatureEntry=351037;spell.creatureGuid=300;
    assert(aggregate.Observe(id,spell));
    auto done=start;done.oldState=1;done.newState=3;assert(aggregate.Observe(id,done));
    auto hs=aggregate.Close();auto hc=aggregate.Snapshot();auto ha=*aggregate.SnapshotActivity();
    auto hr=Inspect(hs,hc,ha);assert(hr.status==Status::Reviewed && hr.unresolved==1 && hr.directCandidates[8]==0);
    // Native ObjectData corroboration is a separate stricter diagnostic.
    // Only the seven reviewed slots are supported, including Onyxia slot 0.
    assert(RegistrationSlot({249,1,2},895)==0u);
    assert(RegistrationSlot(id,1007)==104u);
    assert(RegistrationSlot(id,1008)==105u);
    assert(RegistrationSlot(id,1010)==100u);
    assert(RegistrationSlot(id,1013)==103u);
    assert(RegistrationSlot(id,1014)==110u);
    assert(RegistrationSlot(id,1015)==111u);
    assert(!RegistrationSlot(id,1001) && !RegistrationSlot(id,1009));
    assert(!RegistrationSlot({533,1,0},1010));
    assert(!RegistrationSlot({249,1,2},1010));
    assert(result.registeredCandidates[0]==0 && result.registeredCandidates[1]==0);

    Trace registered(id,9,false,0,true);assert(registered.Ready(id,true,0));
    Detail ps{Kind::AcceptedState};ps.bossStateId=0;ps.newState=1;ps.registeredGuid=500;
    assert(registered.Observe(id,ps));
    auto ph=hit;ph.target=500;ph.targetEntry=351028;ph.registeredTarget=500;
    assert(registered.ObserveActivity(id,ph));
    auto without=ph;without.registeredTarget=0;assert(registered.ObserveActivity(id,without));
    Detail pc{Kind::ExactCredit};pc.encounterId=1010;pc.encounterIndex=9;
    pc.creditEntry=351028;pc.rosterDifficulty=2;pc.afterMask=512;
    pc.creatureEntry=351028;pc.creatureGuid=500;pc.registeredGuid=500;
    assert(registered.Observe(id,pc));
    auto pd=ps;pd.oldState=1;pd.newState=3;assert(registered.Observe(id,pd));
    auto rs=registered.Close();auto rc=registered.Snapshot();auto ra=*registered.SnapshotActivity();
    auto rr=Inspect(rs,rc,ra);
    assert(rr.status==Status::Reviewed && rr.directCandidates[9]==2 && rr.registeredCandidates[9]==1);
    auto drift=rc;drift.records[0].detail.registeredGuid=501;
    assert(Inspect(rs,drift,ra).registeredCandidates[9]==0);
    drift=rc;drift.records[1].detail.registeredGuid=501;
    assert(Inspect(rs,drift,ra).registeredCandidates[9]==0);
    auto sample=ra;sample.samples[0].activity.registeredTarget=501;
    assert(Inspect(rs,rc,sample).registeredCandidates[9]==0);
    // A fabricated slot observation on an unsupported boss cannot qualify.
    auto fake=c;auto fa=a;
    for(std::size_t i=0;i<fake.count;++i)fake.records[i].detail.registeredGuid=99;
    for(std::size_t i=0;i<fa.count;++i)fa.samples[i].activity.registeredTarget=99;
    assert(Inspect(s,fake,fa).registeredCandidates[0]==0);
    std::cout<<"PASS reviewed native ObjectData slot corroboration, missing or drifted registration refusal and unsupported mapping exclusion\n";
    // Existing BossAI spawn registry also covers direct encounters that
    // lack an ObjectData slot. Neither snapshot alone can corroborate.
    auto spawned=c;auto acts=a;
    for(std::size_t i=0;i<spawned.count;++i)
        if(spawned.records[i].detail.kind==Kind::ExactCredit &&
           spawned.records[i].detail.encounterId==1001)
        {
            spawned.records[i].detail.creatureSpawn=123;
            spawned.records[i].detail.nativeSpawnMatch=true;
        }
    for(std::size_t i=0;i<acts.count;++i)
        if(acts.samples[i].activity.target==99)
        {
            acts.samples[i].activity.targetSpawn=123;
            acts.samples[i].activity.nativeSpawnMatch=true;
        }
    auto sr=Inspect(s,spawned,acts);
    assert(sr.status==Status::Reviewed && sr.nativeSpawnCandidates[0]==3);
    assert(sr.registeredCandidates[0]==0 && sr.nativeSpawnCandidates[1]==0);
    auto altered=acts;altered.samples[2].activity.targetSpawn=124;
    assert(Inspect(s,spawned,altered).nativeSpawnCandidates[0]==2);
    altered=acts;altered.samples[2].activity.nativeSpawnMatch=false;
    assert(Inspect(s,spawned,altered).nativeSpawnCandidates[0]==2);
    for(std::size_t i=0;i<spawned.count;++i)
        if(spawned.records[i].detail.kind==Kind::ExactCredit)
            spawned.records[i].detail.nativeSpawnMatch=false;
    assert(Inspect(s,spawned,acts).nativeSpawnCandidates[0]==0);
    assert(hr.nativeSpawnCandidates[8]==0);
    std::cout<<"PASS native BossAI spawn corroboration without ObjectData slots, mismatch and absent proof refusal\n";
    auto lived=c;auto lifeActs=a;
    for(std::size_t i=0;i<lived.count;++i)
        if(lived.records[i].detail.kind==Kind::ExactCredit &&
           lived.records[i].detail.encounterId==1001)
        {
            lived.records[i].detail.creatureSpawn=123;
            lived.records[i].detail.nativeSpawnMatch=true;
            lived.records[i].detail.creatureLife=2;
        }
    for(std::size_t i=0;i<lifeActs.count;++i)
        if(lifeActs.samples[i].activity.target==99)
        {
            lifeActs.samples[i].activity.targetSpawn=123;
            lifeActs.samples[i].activity.nativeSpawnMatch=true;
            lifeActs.samples[i].activity.targetLife=2;
        }
    // Same GUID/spawn but older in-place respawn generation.
    lifeActs.samples[2].activity.targetLife=1;
    auto lr=Inspect(s,lived,lifeActs);
    assert(lr.nativeSpawnCandidates[0]==3 && lr.lifeCandidates[0]==2);
    lifeActs.lifeIncomplete=true;
    lr=Inspect(s,lived,lifeActs);
    assert(lr.nativeSpawnCandidates[0]==3 && lr.lifeCandidates[0]==0);
    assert(hr.lifeCandidates[8]==0);
    std::cout<<"PASS same observed creature lifetime corroboration and earlier respawn exclusion\n";
    std::cout<<"PASS restored raid activity window correlation, failed attempt exclusion, exact target, overlapping encounters, aggregate hold and incomplete refusal\n";
}
