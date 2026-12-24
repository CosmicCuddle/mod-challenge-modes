#pragma once
#include "ChallengeRunSnapshot.h"

namespace NaxxChallenge::AchievementDifficulty
{
enum class Result { Hold, Ineligible, Eligible };
// Full restrictions must be independently verified against the actual
// handler and original immutable snapshot. No grant or runtime authority.
inline Result Inspect(RuleSnapshot const& rule, bool verifiedOriginalSnapshot,
    bool verifiedHandlerCompatibility, bool fullRestrictionsVerified)
{
    auto def=FindRule(rule.slot);
    if (!def || rule.handlerVersion!=def->handlerVersion ||
        !verifiedOriginalSnapshot || !verifiedHandlerCompatibility)
        return Result::Hold;
    auto const& p=rule.parameters;
    if (!std::isfinite(p.xpMultiplier) || p.xpMultiplier<0 ||
        ((rule.slot==SETTING_COST_OF_LIVING)!=p.costOfLiving.has_value()))
        return Result::Hold;
    if (!fullRestrictionsVerified) return Result::Ineligible;
    switch (rule.slot)
    {
        case SETTING_SLOW_XP_GAIN:
            return p.xpMultiplier<=0.5f ? Result::Eligible : Result::Ineligible;
        case SETTING_VERY_SLOW_XP_GAIN:
            return p.xpMultiplier<=0.25f ? Result::Eligible : Result::Ineligible;
        case SETTING_COST_OF_LIVING:
            if (!p.costOfLiving->Valid()) return Result::Hold;
            for (std::size_t i=0;i<CostOfLiving::CategoryCount;++i)
                if (p.costOfLiving->quarters[i]<CostOfLiving::ApprovedPreset.quarters[i])
                    return Result::Ineligible;
            return Result::Eligible;
        case SETTING_HARDCORE:
        case SETTING_SEMI_HARDCORE:
        case SETTING_SELF_CRAFTED:
        case SETTING_ITEM_QUALITY_LEVEL:
        case SETTING_QUEST_XP_ONLY:
        case SETTING_IRON_MAN:
            return Result::Eligible;
        default: return Result::Hold;
    }
}

// Completion boundary only. Equal-level completion requires exact ordering;
// this does not authenticate a level event or authorize an achievement.
inline Result InspectMilestoneBoundary(RuleSnapshot const& rule, std::uint32_t level,
    bool activeAtEventVerified, bool orderingVerified)
{
    if (level!=60 && level!=70 && level!=80)
        return Result::Ineligible;
    if (rule.parameters.disableLevel && rule.parameters.disableLevel<level)
        return Result::Ineligible;
    if (!activeAtEventVerified || !orderingVerified)
        return Result::Hold;
    return Result::Eligible;
}
}
