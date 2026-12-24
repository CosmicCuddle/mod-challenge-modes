#pragma once
#include "ChallengeAchievementDifficultyPolicy.h"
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
}
