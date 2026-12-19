#ifndef NAXXRAMAS_CHALLENGE_XP_POLICY_H
#define NAXXRAMAS_CHALLENGE_XP_POLICY_H
#include "ChallengeRunSnapshot.h"
#include <algorithm>
#include <limits>

namespace NaxxChallenge
{
// Pinned Individual XP script identity; server-wide modifiers remain in
// original order. This policy is isolated pending owner balance approval.
inline std::uint32_t GuardPersonalXP(RuleMask active, std::string_view modifier,
    std::uint32_t before, std::uint32_t after)
{
    if (modifier == "IndividualXP" &&
        (active & (Bit(SETTING_SLOW_XP_GAIN) | Bit(SETTING_VERY_SLOW_XP_GAIN))))
        return std::min(before, after);
    return after;
}

// Apply frozen rules once to the already-modified amount. Lower personal
// rates, Dynamic XP, AutoBalance and ordinary zero remain respected.
inline std::uint32_t FinalChallengeXP(RunSnapshot const& snapshot, RuleMask active,
    std::uint32_t ordinary, bool questSource)
{
    if (!ordinary || ((active & Bit(SETTING_QUEST_XP_ONLY)) && !questSource))
        return 0;
    double factor = 1.0;
    double slowCeiling = 1.0;
    bool hasSlow = false;
    for (auto const& entry : snapshot.Entries())
    {
        if (!(active & Bit(entry.slot)))
            continue;
        factor *= entry.parameters.xpMultiplier;
        if (entry.slot == SETTING_SLOW_XP_GAIN || entry.slot == SETTING_VERY_SLOW_XP_GAIN)
        {
            hasSlow = true;
            slowCeiling = std::min(1.0, static_cast<double>(entry.parameters.xpMultiplier));
        }
    }
    if (hasSlow)
        factor = std::min(factor, slowCeiling);
    return static_cast<std::uint32_t>(std::min(static_cast<double>(ordinary) * factor,
        static_cast<double>(std::numeric_limits<std::uint32_t>::max())));
}

}
#endif
