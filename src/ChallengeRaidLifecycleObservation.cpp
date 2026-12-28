// Explicitly opt-in, development-only native diagnostics. Optional raw unit
// IDs are confined to map-owned memory, never logged. No participation proof,
// reward delivery or writes to any database.
#if defined(NAXX_CHALLENGE_RAID_LIFETIME_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_LIFETIME_DIAGNOSTIC == 1
#include "ChallengeRaidMapLifetime.h"
#include "ChallengeRestoredRaidCaptureReview.h"
#include "ChallengeRaidActivityCorrelation.h"
#include "ChallengeHorsemenCaptureReview.h"
#include "AllMapScript.h"
#if defined(NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC == 1
#include "AllCreatureScript.h"
#endif
#include "GlobalScript.h"
#include "Config.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"
#include "Creature.h"
#include "Unit.h"
#if defined(NAXX_CHALLENGE_RAID_ACTIVITY_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_ACTIVITY_DIAGNOSTIC == 1
#include "UnitScript.h"
#include "Player.h"
#endif

namespace
{
using namespace NaxxChallenge::RaidMapLifetime;
char const* const Key="naxx.challenge.stage4.raid-lifetime-diagnostic.v1";
GenerationSource Generations;

Identity Identify(Map const* map)
{
    return {map->GetId(),map->GetInstanceId(),static_cast<uint32>(map->GetDifficulty())};
}

// Snapshot only, using a reviewed ObjectData key, never a guessed state ID.
std::uint64_t RegisteredGuid(Map const* map,uint32 encounter)
{
    auto const slot=NaxxChallenge::RaidActivityCorrelation::RegistrationSlot(Identify(map),encounter);
    auto const* instance=map->ToInstanceMap();
    auto const* script=instance?instance->GetInstanceScript():nullptr;
    return slot && script ? script->GetGuidData(*slot).GetRawValue():0;
}

#if defined(NAXX_CHALLENGE_RAID_SPAWN_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_SPAWN_DIAGNOSTIC == 1
bool MatchesNativeSpawn(Map const* map,Creature const* creature,NaxxChallenge::RestoredRaidCapture::Binding const& binding)
{
    auto const* instance=map->ToInstanceMap();
    auto const* script=instance?instance->GetInstanceScript():nullptr;
    return script && creature && creature->FindMap()==map && creature->GetEntry()==binding.expectedCreature &&
        creature->GetSpawnId() && script->MatchesRegisteredBossSpawn(creature->GetSpawnId(),binding.stateId);
}
#endif

struct MapDiagnostic final:DataMap::Base
{
    MapDiagnostic(Identity id,std::uint64_t generation,bool load,uint32 mask,bool activity)
        : trace(id,generation,load,mask,activity) {}
    Trace trace;
};

MapDiagnostic* Find(Map const* map)
{
    return map?map->CustomData.Get<MapDiagnostic>(Key):nullptr;
}

#if defined(NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC == 1
NaxxChallenge::RaidCreatureLife::Key LifeKey(Creature const* creature)
{
    return {creature->GetGUID().GetRawValue(),creature->GetSpawnId(),creature->GetEntry()};
}

bool ReviewedDirectCreature(Map const* map,Creature const* creature)
{
    if (!map || !creature || !creature->GetSpawnId()) return false;
    auto const id=Identify(map);
    using namespace NaxxChallenge::RestoredRaidCapture;
    if (id.difficulty!=2) return false;
    if (id.mapId==249) return creature->GetEntry()==Onyxia.expectedCreature;
    if (id.mapId==533)
    {
        for (auto const& b:Naxx)
            if (b.credit.creditType==0 && b.expectedCreature==creature->GetEntry()) return true;
        for (auto entry:NaxxChallenge::HorsemenCapture::Entries)
            if (entry==creature->GetEntry()) return true;
    }
    return false;
}

class RaidCreatureLifeScript final:public AllCreatureScript
{
public:
    RaidCreatureLifeScript():AllCreatureScript("NaxxChallengeRaidCreatureLifeDiagnostic") {}
    void OnCreatureAddWorld(Creature* creature) override
    {
        Observe(creature,NaxxChallenge::RaidCreatureLife::Event::Add);
    }
    void OnCreatureRemoveWorld(Creature* creature) override
    {
        Observe(creature,NaxxChallenge::RaidCreatureLife::Event::Remove);
    }
    void OnRaidCreatureRespawnBoundary(Creature const* creature,bool completed) override
    {
        Observe(creature,completed?NaxxChallenge::RaidCreatureLife::Event::AfterRespawn:
            NaxxChallenge::RaidCreatureLife::Event::BeforeRespawn);
    }
private:
    static void Observe(Creature const* creature,NaxxChallenge::RaidCreatureLife::Event event)
    {
        if (!creature) return;
        auto const* map=creature->FindMap();
        if (auto* state=Find(map))
            if (ReviewedDirectCreature(map,creature))
                state->trace.ObserveCreatureLife(Identify(map),LifeKey(creature),event);
    }
};
#endif

#if defined(NAXX_CHALLENGE_RAID_HORSEMEN_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_HORSEMEN_DIAGNOSTIC == 1 && defined(NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC == 1
void SnapshotHorsemen(Map const* map,MapDiagnostic& state,Detail& d)
{
    auto const id=Identify(map);
    if (id.mapId!=533 || id.difficulty!=2 ||
        !((d.kind==Kind::AcceptedState && d.bossStateId==12) ||
          (d.kind==Kind::ExactCredit && d.encounterId==1009))) return;
    auto const* instance=map->ToInstanceMap();
    auto const* script=instance?instance->GetInstanceScript():nullptr;
    if (!script) return;
    using namespace NaxxChallenge::HorsemenCapture;
    for (std::size_t i=0;i<Slots.size();++i)
    {
        auto const* creature=script->GetCreatureForObservation(Slots[i]);
        if (!creature || creature->FindMap()!=map || !creature->IsInWorld() ||
            creature->GetEntry()!=Entries[i] || creature->GetGUID()!=script->GetGuidData(Slots[i])) continue;
        auto& m=d.horsemen[i];
        m.guid=creature->GetGUID().GetRawValue();
        m.entry=creature->GetEntry();
        m.spawn=creature->GetSpawnId();
        m.alive=creature->IsAlive();
        m.registered=script->MatchesRegisteredBossSpawn(m.spawn,12);
        m.life=state.trace.CreatureLife(id,LifeKey(creature));
    }
}
#endif

class RaidLifetimeMapScript final:public AllMapScript
{
public:
    RaidLifetimeMapScript():AllMapScript("NaxxChallengeRaidLifetimeMapDiagnostic",{
        ALLMAPHOOK_ON_BEFORE_CREATE_INSTANCE_SCRIPT,ALLMAPHOOK_ON_CREATE_MAP,
        ALLMAPHOOK_ON_DESTROY_INSTANCE,ALLMAPHOOK_ON_DESTROY_MAP}) {}

    void OnBeforeCreateInstanceScript(InstanceMap* map,InstanceScript**,
        bool load,std::string,uint32 completedMask) override
    {
        if (!map || !map->IsRaid() || !map->GetInstanceId()) return;
        if (auto* existing=Find(map))
        {
            existing->trace.Invalidate();
            return;
        }
        if (!sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentRaidLifetimeDiagnostic",false))
            return;
        bool activity=false;
#if defined(NAXX_CHALLENGE_RAID_ACTIVITY_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_ACTIVITY_DIAGNOSTIC == 1
        activity=sConfigMgr->GetOption<bool>("ChallengeModes.DevelopmentRaidActivityDiagnostic",false);
#endif
        map->CustomData.Set(Key,new MapDiagnostic(Identify(map),Generations.Next(),load,completedMask,activity));
    }

    void OnCreateMap(Map* map) override
    {
        if (auto* state=Find(map))
        {
            // Called after instance initialization and grid loading, but
            // before a new instance save is necessarily allocated.
            auto const* instance=map->ToInstanceMap();
            auto const* script=instance?instance->GetInstanceScript():nullptr;
            state->trace.Ready(Identify(map),script!=nullptr,
                script?script->GetCompletedEncounterMask():0);
        }
    }

    void OnDestroyInstance(MapInstanced*,Map* map) override
    {
        if (auto* state=Find(map))
            state->trace.Close(); // Stop before unload.
    }

    void OnDestroyMap(Map* map) override
    {
        if (auto* state=Find(map))
        {
            // Base destructor path: do not dereference the instance script.
            auto const s=state->trace.Close();
            auto const capture=state->trace.Snapshot();
            LOG_INFO("mod-challenge-modes","Raid lifetime diagnostic: map={} instance={} difficulty={} generation={} loaded={} initialMask={} acceptedStates={} exactCredits={} phase={} (not entitlement)",
                s.identity.mapId,s.identity.instanceId,s.identity.difficulty,s.generation,
                s.loaded,s.initialMask,s.stateCount,s.creditCount,static_cast<uint32>(s.phase));
            LOG_INFO("mod-challenge-modes","Raid observation capture: generation={} records={} incomplete={} (diagnostic only)",
                s.generation,capture.count,capture.incomplete);
            auto const review=NaxxChallenge::RestoredRaidCapture::Inspect(s,capture);
            if (review.status!=NaxxChallenge::RestoredRaidCapture::Status::Unsupported)
                LOG_INFO("mod-challenge-modes","Restored raid capture review: generation={} status={} matchedMask={} aggregateNeedsProofMask={} (not entitlement)",
                    s.generation,static_cast<uint32>(review.status),review.matchedMask,review.aggregateNeedsProofMask);
#if defined(NAXX_CHALLENGE_RAID_ACTIVITY_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_ACTIVITY_DIAGNOSTIC == 1
            if (auto const activity=state->trace.SnapshotActivity())
            {
                auto const& n=activity->counts;
                LOG_INFO("mod-challenge-modes","Raid activity diagnostic: generation={} seen={} retained={} incomplete={} damage={} healing={} incoming={} preKill={} petDamage={} petHeal={} aura={} dispel={} interrupt={} (candidates only)",
                    s.generation,activity->seen,activity->count,activity->incomplete,
                    n[0],n[1],n[2],n[3],n[4],n[5],n[6],n[7],n[8]);
#if defined(NAXX_CHALLENGE_RAID_HORSEMEN_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_HORSEMEN_DIAGNOSTIC == 1
                auto const horsemen=NaxxChallenge::HorsemenCapture::Inspect(s,capture,activity->lifeIncomplete);
                if (horsemen!=NaxxChallenge::HorsemenCapture::Status::Unsupported)
                    LOG_INFO("mod-challenge-modes","Horsemen member snapshot review: generation={} status={} (not entitlement)",
                        s.generation,static_cast<uint32>(horsemen));
#endif
                auto const correlation=NaxxChallenge::RaidActivityCorrelation::Inspect(s,capture,*activity);
                LOG_INFO("mod-challenge-modes","Raid activity window review: generation={} status={} unresolved={} (not eligibility)",
                    s.generation,static_cast<uint32>(correlation.status),correlation.unresolved);
                for (std::size_t bit=0;bit<correlation.directCandidates.size();++bit)
                    if (correlation.directCandidates[bit])
                        LOG_INFO("mod-challenge-modes","Raid activity window: generation={} bit={} directCandidates={} nativeSlotMatches={} nativeSpawnMatches={} lifeMatches={}",
                            s.generation,bit,correlation.directCandidates[bit],correlation.registeredCandidates[bit],correlation.nativeSpawnCandidates[bit],correlation.lifeCandidates[bit]);
            }
#endif
            // Emit bounded numeric rows only; no player identities or pointers.
            for (std::size_t i=0;i<capture.count;++i)
            {
                auto const& row=capture.records[i];
                auto const& d=row.detail;
                if (d.kind==Kind::AcceptedState)
                    LOG_INFO("mod-challenge-modes","Raid observation: generation={} event={} stateId={} old={} new={}",
                        row.stamp.generation,row.stamp.event,d.bossStateId,d.oldState,d.newState);
                else
                    LOG_INFO("mod-challenge-modes","Raid observation: generation={} event={} encounter={} bit={} type={} entry={} rosterDifficulty={} maskBefore={} maskAfter={} creatureEntry={} creatureSpawn={}",
                        row.stamp.generation,row.stamp.event,d.encounterId,d.encounterIndex,d.creditType,d.creditEntry,
                        d.rosterDifficulty,d.beforeMask,d.afterMask,d.creatureEntry,d.creatureSpawn);
            }
        }
    }
};

class RaidLifetimeGlobalScript final:public GlobalScript
{
public:
    RaidLifetimeGlobalScript():GlobalScript("NaxxChallengeRaidLifetimeGlobalDiagnostic",{
        GLOBALHOOK_ON_AFTER_ACCEPTED_BOSS_STATE,GLOBALHOOK_ON_AFTER_ACCEPTED_ENCOUNTER_CREDIT}) {}

    void OnAfterAcceptedBossState(uint32 id,EncounterState oldState,EncounterState newState,Map const* map) override
    {
        if (auto* state=Find(map))
        {
            Detail d{Kind::AcceptedState};
            d.bossStateId=id;
            d.oldState=static_cast<uint32>(oldState);
            d.newState=static_cast<uint32>(newState);
            if (auto const* binding=NaxxChallenge::RestoredRaidCapture::Find(Identify(map),d))
                d.registeredGuid=RegisteredGuid(map,binding->credit.encounterId);
#if defined(NAXX_CHALLENGE_RAID_HORSEMEN_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_HORSEMEN_DIAGNOSTIC == 1 && defined(NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC == 1
            SnapshotHorsemen(map,*state,d);
#endif
            state->trace.Observe(Identify(map),d);
        }
    }

    void OnAfterAcceptedEncounterCredit(Map const* map,Unit const* source,EncounterCreditType type,
        uint32 entry,uint32 encounter,uint32 bit,Difficulty actualDifficulty,uint32 rosterDifficulty,uint32 before,uint32 after) override
    {
        if (auto* state=Find(map))
        {
            auto const identity=Identify(map);
            if (identity.difficulty!=static_cast<uint32>(actualDifficulty))
                state->trace.Invalidate();
            else
            {
                Detail d{Kind::ExactCredit};
                d.encounterId=encounter;
                d.encounterIndex=bit;
                d.creditType=static_cast<uint32>(type);
                d.creditEntry=entry;
                d.rosterDifficulty=rosterDifficulty;
                d.beforeMask=before;
                d.afterMask=after;
                d.registeredGuid=RegisteredGuid(map,encounter);
                if (auto const* creature=source?source->ToCreature():nullptr)
                {
                    d.creatureEntry=creature->GetEntry();
                    d.creatureSpawn=creature->GetSpawnId();
                    d.creatureGuid=creature->GetGUID().GetRawValue();
#if defined(NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC == 1
                    if (ReviewedDirectCreature(map,creature))
                        d.creatureLife=state->trace.CreatureLife(identity,LifeKey(creature));
#endif
#if defined(NAXX_CHALLENGE_RAID_SPAWN_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_SPAWN_DIAGNOSTIC == 1
                    if (auto const* binding=NaxxChallenge::RestoredRaidCapture::Find(identity,d))
                        if (binding->credit.creditType==0)
                            d.nativeSpawnMatch=MatchesNativeSpawn(map,creature,*binding);
#endif
                }
#if defined(NAXX_CHALLENGE_RAID_HORSEMEN_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_HORSEMEN_DIAGNOSTIC == 1 && defined(NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC == 1
                SnapshotHorsemen(map,*state,d);
#endif
                state->trace.Observe(identity,d);
            }
        }
    }
};

#if defined(NAXX_CHALLENGE_RAID_ACTIVITY_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_ACTIVITY_DIAGNOSTIC == 1
// Raw candidate capture only: exact runtime unit IDs are not authenticated
// character/attachment identities or evidence of encounter membership.
void RecordActivity(Unit const* actor,Unit const* target,Player const* owner,Activity a)
{
    if (!actor || !target || !actor->IsInWorld() || !target->IsInWorld()) return;
    auto const* map=actor->FindMap();
    if (!map || map!=target->FindMap() || (owner && (!owner->IsInWorld() || owner->FindMap()!=map))) return;
    auto* state=Find(map);
    if (!state) return;
    a.actor=actor->GetGUID().GetRawValue();
    a.target=target->GetGUID().GetRawValue();
    a.owner=owner?owner->GetGUID().GetRawValue():0;
    if (auto const* creature=actor->ToCreature()) a.actorEntry=creature->GetEntry();
    if (auto const* creature=target->ToCreature())
    {
        a.targetEntry=creature->GetEntry();
        a.targetSpawn=creature->GetSpawnId();
#if defined(NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC == 1
        if (ReviewedDirectCreature(map,creature))
            a.targetLife=state->trace.CreatureLife(Identify(map),LifeKey(creature));
#endif
        auto const identity=Identify(map);
        if (identity.difficulty==2)
        {
            using namespace NaxxChallenge::RestoredRaidCapture;
            auto observe=[&](Binding const& binding)
            {
                if (binding.expectedCreature==a.targetEntry)
                {
                    auto const guid=RegisteredGuid(map,binding.credit.encounterId);
                    if (guid==a.target) a.registeredTarget=guid;
#if defined(NAXX_CHALLENGE_RAID_SPAWN_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_SPAWN_DIAGNOSTIC == 1
                    if (binding.credit.creditType==0)
                        a.nativeSpawnMatch=MatchesNativeSpawn(map,creature,binding);
#endif
                }
            };
            if (identity.mapId==249) observe(Onyxia);
            else if (identity.mapId==533)
                for (auto const& binding:Naxx) observe(binding);
        }
    }
    state->trace.ObserveActivity(Identify(map),a);
}

class RaidActivityUnitScript final:public UnitScript
{
public:
    RaidActivityUnitScript():UnitScript("NaxxChallengeRaidActivityDiagnostic",true,{
        UNITHOOK_ON_RAID_HEALTH_DELTA,UNITHOOK_ON_RAID_PRE_REWARD_KILL,
        UNITHOOK_ON_RAID_OWNED_PET_HEALTH_DELTA,UNITHOOK_ON_RAID_AURA_EFFECT_CANDIDATE,
        UNITHOOK_ON_RAID_DISRUPTION_CANDIDATE}) {}

    void OnRaidHealthDelta(Unit const* actor,Unit const* target,int32 delta) override
    {
        if (!actor || !target || !delta) return;
        Activity a{};
        if (delta<0 && actor->IsPlayer() && target->IsCreature()) a.kind=ActivityKind::Damage;
        else if (delta<0 && actor->IsCreature() && target->IsPlayer()) a.kind=ActivityKind::IncomingDamage;
        else if (delta>0 && actor->IsPlayer() && target->IsPlayer()) a.kind=ActivityKind::Healing;
        else return;
        a.healthDelta=delta;
        RecordActivity(actor,target,nullptr,a);
    }
    void OnRaidPreRewardKill(Unit const* killer,Unit const* victim) override
    {
        Activity a{};a.kind=ActivityKind::PreRewardKill;
        RecordActivity(killer,victim,nullptr,a);
    }
    void OnRaidOwnedPetHealthDelta(Unit const* pet,Player const* owner,Unit const* target,int32 delta) override
    {
        if (!owner || !delta) return;
        Activity a{};a.kind=delta<0?ActivityKind::PetDamage:ActivityKind::PetHealing;
        a.healthDelta=delta;
        RecordActivity(pet,target,owner,a);
    }
    void OnRaidAuraEffectCandidate(Unit const* caster,Unit const* target,uint32 spell,uint32 effectIndex,uint32 auraType) override
    {
        Activity a{};a.kind=ActivityKind::Aura;a.spell=spell;a.effectIndex=effectIndex;a.auraType=auraType;
        RecordActivity(caster,target,nullptr,a);
    }
    void OnRaidDisruptionCandidate(Unit const* actor,Unit const* target,uint32 spell,uint32 affectedSpell,bool interrupt,uint32 before,uint32 after) override
    {
        Activity a{};a.kind=interrupt?ActivityKind::Interrupt:ActivityKind::Dispel;
        a.spell=spell;a.affectedSpell=affectedSpell;a.before=before;a.after=after;
        RecordActivity(actor,target,nullptr,a);
    }
};
#endif
}

void AddSC_NaxxChallengeRaidLifetimeDiagnostic()
{
    new RaidLifetimeMapScript();
    new RaidLifetimeGlobalScript();
#if defined(NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_CREATURE_LIFE_DIAGNOSTIC == 1
    new RaidCreatureLifeScript();
#endif
#if defined(NAXX_CHALLENGE_RAID_ACTIVITY_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_ACTIVITY_DIAGNOSTIC == 1
    new RaidActivityUnitScript();
#endif
}
#endif
