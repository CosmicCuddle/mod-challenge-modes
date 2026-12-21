#pragma once
#include "ChallengeBuilderCatalogue.h"

namespace NaxxChallenge::Builder::Difficulty
{
// Unapproved calibration revision 1, development review only.
// This is display metadata, never an eligibility or reward rule.
inline constexpr std::uint32_t DraftRevision = 1;
enum class Band { Mild, Medium, Tough, Extreme };
struct Estimate
{
    unsigned points;
    Band band;
};
constexpr Band Classify(unsigned points)
{
    return points >= 8 ? Band::Extreme : points >= 5 ? Band::Tough :
           points >= 3 ? Band::Medium : Band::Mild;
}

constexpr std::optional<unsigned> RulePoints(ChallengeModeSettings slot)
{
    switch (slot)
    {
        case SETTING_HARDCORE: return 8;
        case SETTING_SEMI_HARDCORE: return 5;
        case SETTING_SELF_CRAFTED: return 4;
        case SETTING_ITEM_QUALITY_LEVEL: return 3;
        case SETTING_SLOW_XP_GAIN: return 2;
        case SETTING_VERY_SLOW_XP_GAIN: return 4;
        case SETTING_QUEST_XP_ONLY: return 4;
        case SETTING_IRON_MAN: return 8;
        default: return std::nullopt; // Economic rule needs the exact selected profile.
    }
}

// Equal-category illustrative burden index, not measured realm spending.
// Base point reflects guild repair prohibition even when all rates are 1x.
// Each 14 extra quarters (aggregate +350 percentage points) adds one point.
constexpr std::optional<unsigned> PricePoints(Quarters const& rates)
{
    unsigned extra = 0;
    for (auto q : rates)
    {
        if (!RateBit(q)) return std::nullopt;
        extra += q - CostOfLiving::MinQuarters;
    }
    return 1 + (extra + 13) / 14;
}

constexpr std::optional<Estimate> InspectDraft(Selection const& s, Catalogue const& c)
{
    if (Builder::Inspect(s,c) != Status::Candidate)
        return std::nullopt;
    unsigned total = 0;
    for (auto const& rule : Rules)
        if (s.selected & Bit(rule.slot))
        {
            auto points = rule.slot == SETTING_COST_OF_LIVING
                ? (s.pricing ? PricePoints(*s.pricing) : std::nullopt)
                : RulePoints(rule.slot);
            if (!points) return std::nullopt;
            total += *points;
        }
    // All valid nonempty reviewed selections must contribute positive burden.
    if (!total) return std::nullopt;
    return Estimate{total,Classify(total)};
}
}
