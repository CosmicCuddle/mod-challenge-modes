// Explicitly opt-in, development-only native diagnostics. No player data,
// participation proof, reward delivery or writes to any database.
#if defined(NAXX_CHALLENGE_RAID_LIFETIME_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_LIFETIME_DIAGNOSTIC == 1
#include "ChallengeRaidMapLifetime.h"
#include "AllMapScript.h"
#include "GlobalScript.h"
#include "Config.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"

namespace
{
using namespace NaxxChallenge::RaidMapLifetime;
char const* const Key="naxx.challenge.stage4.raid-lifetime-diagnostic.v1";
GenerationSource Generations;

Identity Identify(Map const* map)
{
    return {map->GetId(),map->GetInstanceId(),static_cast<uint32>(map->GetDifficulty())};
}

struct MapDiagnostic final:DataMap::Base
{
    MapDiagnostic(Identity id,std::uint64_t generation,bool load,uint32 mask)
        : trace(id,generation,load,mask) {}
    Trace trace;
};

MapDiagnostic* Find(Map const* map)
{
    return map?map->CustomData.Get<MapDiagnostic>(Key):nullptr;
}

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
        map->CustomData.Set(Key,new MapDiagnostic(Identify(map),Generations.Next(),load,completedMask));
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
            LOG_INFO("mod-challenge-modes","Raid lifetime diagnostic: map={} instance={} difficulty={} generation={} loaded={} initialMask={} acceptedStates={} exactCredits={} phase={} (not entitlement)",
                s.identity.mapId,s.identity.instanceId,s.identity.difficulty,s.generation,
                s.loaded,s.initialMask,s.stateCount,s.creditCount,static_cast<uint32>(s.phase));
        }
    }
};

class RaidLifetimeGlobalScript final:public GlobalScript
{
public:
    RaidLifetimeGlobalScript():GlobalScript("NaxxChallengeRaidLifetimeGlobalDiagnostic",{
        GLOBALHOOK_ON_AFTER_ACCEPTED_BOSS_STATE,GLOBALHOOK_ON_AFTER_ACCEPTED_ENCOUNTER_CREDIT}) {}

    void OnAfterAcceptedBossState(uint32,EncounterState,EncounterState,Map const* map) override
    {
        if (auto* state=Find(map))
            state->trace.Observe(Identify(map),Kind::AcceptedState);
    }

    void OnAfterAcceptedEncounterCredit(Map const* map,Unit const*,EncounterCreditType,
        uint32,uint32,uint32,Difficulty actualDifficulty,uint32,uint32,uint32) override
    {
        if (auto* state=Find(map))
        {
            auto const identity=Identify(map);
            if (identity.difficulty!=static_cast<uint32>(actualDifficulty))
                state->trace.Invalidate();
            else
                state->trace.Observe(identity,Kind::ExactCredit);
        }
    }
};
}

void AddSC_NaxxChallengeRaidLifetimeDiagnostic()
{
    new RaidLifetimeMapScript();
    new RaidLifetimeGlobalScript();
}
#endif
