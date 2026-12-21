#ifndef NAXXRAMAS_CHALLENGE_ALPHA_SCOPE_H
#define NAXXRAMAS_CHALLENGE_ALPHA_SCOPE_H

#include "ChallengeRunSnapshot.h"

namespace NaxxChallenge::Alpha
{
// Branch-local test boundary, not a production policy or new catalogue.
// Keep all original mode IDs and full development implementations intact.
inline constexpr RuleMask Allowed = Bit(SETTING_SELF_CRAFTED) |
    Bit(SETTING_ITEM_QUALITY_LEVEL) | Bit(SETTING_SLOW_XP_GAIN) |
    Bit(SETTING_VERY_SLOW_XP_GAIN) | Bit(SETTING_QUEST_XP_ONLY);

constexpr bool AllowsSelection(RuleMask mask)
{
    return ValidSelection(mask) && !(mask & ~Allowed);
}
inline bool AllowsSnapshot(RunSnapshot const& snapshot)
{
    if (!AllowsSelection(snapshot.Selected()) ||
        snapshot.SchemaVersion() != RunSnapshot::LegacySchemaVersion)
        return false;
    for (auto const& rule : snapshot.Entries())
    {
        auto const& p=rule.parameters;
        if (!p.titles.empty() || !p.talents.empty() || !p.items.empty() ||
            !p.achievements.empty() || p.costOfLiving)
            return false;
    }
    return true;
}
// Existing zero settings are not enrollment. Loaded snapshots require
// original marker and staff attachment; no implicit migration or repair.
constexpr bool AllowsAdmission(bool readySchema, bool readSucceeded,
    bool hasRun, bool marker, bool emptyLegacy, bool verifiedStaff,
    bool validRestrictedRun, bool clearPaymentFence)
{
    if (!readySchema || !readSucceeded || !clearPaymentFence)
        return false;
    if (!hasRun)
        return !marker && emptyLegacy;
    return marker && verifiedStaff && validRestrictedRun;
}
}
#endif
