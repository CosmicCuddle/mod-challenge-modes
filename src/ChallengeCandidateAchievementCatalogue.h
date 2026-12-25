#pragma once
#include "ChallengeAchievementDifficultyPolicy.h"
#include "ChallengeNaturalLevelEvidence.h"
#include "ChallengeRaidAchievementTiming.h"
#include <array>
namespace NaxxChallenge::CandidateAchievementCatalogue
{
// Screening identities ONLY. No allocation, DBC or grant authority.
struct Candidate { ChallengeModeSettings slot; std::uint32_t first; };
inline constexpr std::array<Candidate,9> Candidates{{
    {SETTING_HARDCORE,6300},{SETTING_SEMI_HARDCORE,6340},
    {SETTING_SELF_CRAFTED,6343},{SETTING_ITEM_QUALITY_LEVEL,6346},
    {SETTING_SLOW_XP_GAIN,6349},{SETTING_VERY_SLOW_XP_GAIN,6352},
    {SETTING_QUEST_XP_ONLY,6355},{SETTING_IRON_MAN,6358},
    {SETTING_COST_OF_LIVING,6361}
}};
constexpr std::optional<std::uint32_t> ScreeningId(ChallengeModeSettings slot,std::uint32_t level)
{
    if(level!=60 && level!=70 && level!=80) return std::nullopt;
    for(auto const& c:Candidates)
        if(c.slot==slot) return c.first+(level-60)/10;
    return std::nullopt;
}
constexpr bool Unique()
{
    for(auto const& a:Candidates)
        for(auto const& b:Candidates)
            if(a.slot!=b.slot && a.first<=b.first+2 && b.first<=a.first+2) return false;
    for(auto const& rule:Rules)
        if(!ScreeningId(rule.slot,60)) return false;
    return true;
}
static_assert(Unique());
static_assert(ScreeningId(SETTING_HARDCORE,80)==6302);
static_assert(ScreeningId(SETTING_COST_OF_LIVING,80)==6363);
static_assert(!ScreeningId(HARDCORE_DEAD,60));
static_assert(!ScreeningId(SETTING_SLOW_XP_GAIN,59));

struct RaidCandidate { std::string_view key; std::uint32_t expansion,map,id; };
inline constexpr std::array<RaidCandidate,25> RaidCandidates{{
    {"molten-core",0,409,6310},
    {"blackwing-lair",0,469,6311},
    {"zulgurub",0,309,6312},
    {"ruins-of-ahnqiraj",0,509,6313},
    {"temple-of-ahnqiraj",0,531,6314},
    {"onyxia-vanilla",0,249,6315},
    {"naxxramas-vanilla",0,533,6316},
    {"karazhan",1,532,6317},
    {"hyjal",1,534,6318},
    {"magtheridons-lair",1,544,6319},
    {"serpentshrine-cavern",1,548,6320},
    {"tempest-keep-eye",1,550,6321},
    {"black-temple",1,564,6322},
    {"gruuls-lair",1,565,6323},
    {"zulaman",1,568,6324},
    {"sunwell-plateau",1,580,6325},
    {"onyxia-wotlk",2,249,6326},
    {"naxxramas-wotlk",2,533,6327},
    {"eye-of-eternity",2,616,6328},
    {"obsidian-sanctum",2,615,6329},
    {"ulduar",2,603,6330},
    {"trial-of-the-crusader",2,649,6331},
    {"vault-of-archavon",2,624,6332},
    {"icecrown-citadel",2,631,6333},
    {"ruby-sanctum",2,724,6334}
}};
constexpr std::optional<std::uint32_t> RaidScreeningId(std::string_view key,std::uint32_t expansion,std::uint32_t map)
{
    for(auto const& raid:RaidCandidates)
        if(raid.key==key && raid.expansion==expansion && raid.map==map) return raid.id;
    return std::nullopt;
}
constexpr bool UniqueRaidCandidates()
{
    for(std::size_t i=0;i<RaidCandidates.size();++i)
    {
        auto const& a=RaidCandidates[i];
        if(a.key.empty() || a.expansion>2 || !a.map || a.id!=6310+i) return false;
        for(std::size_t j=i+1;j<RaidCandidates.size();++j)
            if(a.key==RaidCandidates[j].key || a.id==RaidCandidates[j].id) return false;
        for(auto const& c:Candidates)
            if(a.id>=c.first && a.id<=c.first+2) return false;
    }
    return true;
}
static_assert(UniqueRaidCandidates());

// Protect the provisional dedicated catalogue from the generic isolated
// level-reward path. This is not final ID allocation or global award policy.
constexpr bool IsDedicatedCandidateId(std::uint32_t id)
{
    for (auto const& c:Candidates)
        if (id>=c.first && id-c.first<=2) return true;
    for (auto const& raid:RaidCandidates)
        if (id==raid.id) return true;
    return false;
}
// Read-only screening of effective legacy config, using the typed reward
// namespace rather than treating unrelated item/talent numbers as collisions.
constexpr bool ConfiguredDedicatedCollision(std::string_view key,std::uint32_t id)
{
    if (key.ends_with(".AchievementReward")) return IsDedicatedCandidateId(id);
    if (key.ends_with(".TitleRewards")) return MilestoneRewards::IsDedicatedCandidateTitle(id);
    return false;
}

inline bool HasGenericRewardCollision(RunSnapshot const& snapshot)
{
    for (auto const& entry:snapshot.Entries())
    {
        for (auto const& [level,id]:entry.parameters.achievements)
            if (IsDedicatedCandidateId(id)) return true;
        for (auto const& [level,id]:entry.parameters.titles)
            if (MilestoneRewards::IsDedicatedCandidateTitle(id)) return true;
    }
    return false;
}
static_assert(RaidScreeningId("onyxia-vanilla",0,249)==6315);
static_assert(RaidScreeningId("onyxia-wotlk",2,249)==6326);
static_assert(!RaidScreeningId("onyxia-vanilla",2,249));

// Candidate selection only: preserve the stronger natural completion policy.
template<std::size_t N,std::size_t M>
constexpr std::optional<std::uint32_t> InspectRaidCandidate(
    MilestoneRewards::ReviewedRaidCatalogue<N> const& catalogue,
    MilestoneRewards::RaidProofRequest request,
    std::array<RaidAchievementTiming::PersonalEncounter,M> const& events,
    RaidAchievementTiming::Verification lineage,
    RaidAchievementTiming::CompletionContext const& context,
    std::optional<RestoredRaid::HorsemenTransition> const& horsemen=std::nullopt)
{
    auto const& scope=request.scope;
    auto id=RaidScreeningId(scope.raidKey,scope.expansion,scope.mapId);
    if(!id || RaidAchievementTiming::InspectAtCompletion(catalogue,request,events,lineage,context,horsemen)
        !=RaidAchievementTiming::Decision::CandidateAtCompletion)
        return std::nullopt;
    return id;
}

// Candidate only: all evidence must refer to the same original run and event.
inline std::optional<std::uint32_t> InspectLevelCandidate(
    RuleSnapshot const& rule,std::uint32_t level,
    bool originalSnapshot,bool handlerCompatible,bool fullRestrictions,
    bool activeAtEvent,bool ordering,bool naturalLevelEvent,
    bool progressionPermitted,bool continuousQualification,
    bool priorAwardAbsenceVerified)
{
    auto id=ScreeningId(rule.slot,level);
    if(!id || !priorAwardAbsenceVerified ||
        AchievementDifficulty::InspectMilestone(rule,level,originalSnapshot,
            handlerCompatible,fullRestrictions,activeAtEvent,ordering,naturalLevelEvent,
            progressionPermitted,continuousQualification)!=AchievementDifficulty::Result::Eligible)
        return std::nullopt;
    return id;
}

// Structured transition composition; native provenance and run binding still
// require independent authentication. No persistence or grant authority.
inline std::optional<std::uint32_t> InspectObservedLevelCandidate(
    RuleSnapshot const& rule,NaturalLevelEvidence::Transition const& transition,
    std::uint32_t runGuid,std::uint64_t runOwnerEpoch,
    bool originalSnapshot,bool handlerCompatible,bool fullRestrictions,
    bool activeAtEvent,bool runEventBindingVerified,bool progressionPermissionVerified,
    bool continuousQualification,
    bool priorAwardAbsenceVerified)
{
    if(!runEventBindingVerified || !progressionPermissionVerified || transition.guid!=runGuid ||
        transition.ownerEpoch!=runOwnerEpoch ||
        NaturalLevelEvidence::Inspect(transition)!=NaturalLevelEvidence::Status::Candidate)
        return std::nullopt;
    return InspectLevelCandidate(rule,transition.observedLevel,originalSnapshot,
        handlerCompatible,fullRestrictions,activeAtEvent,transition.orderingVerified,
        true,progressionPermissionVerified,continuousQualification,priorAwardAbsenceVerified);
}
}
