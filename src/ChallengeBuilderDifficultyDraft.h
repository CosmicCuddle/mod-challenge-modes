#pragma once
#include "ChallengeBuilderCatalogue.h"
#include <algorithm>

namespace NaxxChallenge::Builder::Difficulty
{
// Unapproved calibration revision 2, development review only.
// Estimated burden metadata, never an eligibility or reward rule.
inline constexpr std::uint32_t DraftRevision = 2;
enum class Band { Mild, Medium, Tough, Extreme };
struct Burden
{
    unsigned death = 0;
    unsigned equipment = 0;
    unsigned experience = 0;
    unsigned economy = 0;
    unsigned other = 0; // Iron Man's additional restrictions
};
struct Estimate
{
    unsigned points;
    Band band;
    Burden burden;
};
constexpr Band Classify(unsigned points)
{
    return points >= 8 ? Band::Extreme : points >= 5 ? Band::Tough :
           points >= 3 ? Band::Medium : Band::Mild;
}

// Equal-category illustrative burden index, not measured realm spending.
// Include a separate peak floor so a single very expensive service is visible.
// Base point reflects guild repair prohibition even at 1x.
constexpr std::optional<unsigned> PricePoints(Quarters const& rates)
{
    unsigned extra = 0, peak = 0;
    for (auto q : rates)
    {
        if (!RateBit(q)) return std::nullopt;
        unsigned increase = q - CostOfLiving::MinQuarters;
        extra += increase;
        peak = std::max(peak,increase);
    }
    return 1 + std::max((extra + 13) / 14, (peak + 3) / 4);
}

// Keep the strongest burden in full; combine other independent axes at
// one third weight, rounded up. A redundant constraint adds no points.
constexpr unsigned CombinedPoints(Burden const& b)
{
    unsigned strongest = std::max({b.death,b.equipment,b.experience,b.economy,b.other});
    unsigned sum = b.death+b.equipment+b.experience+b.economy+b.other;
    return strongest + (sum-strongest+2)/3;
}

constexpr std::optional<Estimate> InspectDraft(Selection const& s, Catalogue const& c)
{
    if (Builder::Inspect(s,c) != Status::Candidate)
        return std::nullopt;
    auto has = [&](ChallengeModeSettings slot) { return bool(s.selected & Bit(slot)); };
    Burden b;
    bool iron = has(SETTING_IRON_MAN);
    if (has(SETTING_HARDCORE) || iron) b.death = 8;
    else if (has(SETTING_SEMI_HARDCORE)) b.death = 5;
    bool quality = has(SETTING_ITEM_QUALITY_LEVEL) || iron;
    bool crafted = has(SETTING_SELF_CRAFTED);
    b.equipment = crafted ? (quality ? 5 : 4) : (quality ? 3 : 0);
    unsigned rate = has(SETTING_VERY_SLOW_XP_GAIN) ? 4 : (has(SETTING_SLOW_XP_GAIN) ? 2 : 0);
    b.experience = has(SETTING_QUEST_XP_ONLY) ? 4 + rate/2 : rate;
    if (iron) b.other = 5;
    if (has(SETTING_COST_OF_LIVING))
    {
        auto price = s.pricing ? PricePoints(*s.pricing) : std::nullopt;
        if (!price) return std::nullopt;
        b.economy = *price;
    }
    unsigned total = CombinedPoints(b);
    if (!total) return std::nullopt;
    return Estimate{total,Classify(total),b};
}
}
