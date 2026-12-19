#ifndef NAXXRAMAS_CHALLENGE_XP_POLICY_H
#define NAXXRAMAS_CHALLENGE_XP_POLICY_H
#include "ChallengeRunSnapshot.h"
#include <algorithm>
#include <limits>

namespace NaxxChallenge
{
// Isolated candidate policy, not a published rate configuration.
// A slow-mode ceiling is measured against the amount entering ordinary
// module hooks; positive rate modifiers cannot defeat that ceiling.
// Other frozen multipliers compose once; ordinary zero is irrevocable.
inline std::uint32_t FinalChallengeXP(RunSnapshot const& snapshot, RuleMask active,
    std::uint32_t base, std::uint32_t ordinary, bool questSource)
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
    double scaled = static_cast<double>(ordinary) * factor;
    if (hasSlow)
        scaled = std::min(scaled, static_cast<double>(base) * slowCeiling);
    return static_cast<std::uint32_t>(std::min(scaled,
        static_cast<double>(std::numeric_limits<std::uint32_t>::max())));
}
}
#endif
