#pragma once
#include "ChallengeRuleRegistry.h"

namespace NaxxChallenge::Builder::Copy
{
// Source-reviewed development copy, not installed-realm certification.
// Keep stable registry identifiers and gameplay handlers unchanged.
constexpr std::string_view Description(Rule const& rule)
{
    if (rule.handlerVersion != 1) return {};
    switch (rule.slot)
    {
        case SETTING_HARDCORE:
            return "Death ends the Hardcore run permanently. The approved design removes Hardcore-exclusive titles on death. Recovery design: a recorded death at level 11 or above may allow a deliberate Spirit Healer recovery outside Hardcore, retaining compatible challenges and earned boons, with cosmetic Tarnished Soul (no stat penalty). Planned Unbroken Soul milestones are levels 60, 70 and 80; recovery and permanent reward delivery are not active in this preview.";
        case SETTING_SEMI_HARDCORE:
            return "Being killed by a creature forfeits equipped gear and carried money. The penalty targets gear equipped at death, rather than all bag or bank inventory. Durable penalty handling and its gameplay acceptance remain subject to integration testing.";
        case SETTING_SELF_CRAFTED:
            return "Equipment must support a creator signature and identify your character as its creator. Items crafted by another character do not qualify. Starting equipment and other admission checks are resolved by the server.";
        case SETTING_ITEM_QUALITY_LEVEL:
            return "Only poor (grey) or normal (white) quality equipment may be equipped. This is an equipment restriction, not a blanket ban on obtaining higher-quality items.";
        case SETTING_SLOW_XP_GAIN:
            return "Earn experience at a reduced configured rate. The exact multiplier and any configured completion level must come from the server's reviewed configuration. Individual XP settings cannot bypass the active snapshot restriction.";
        case SETTING_VERY_SLOW_XP_GAIN:
            return "Earn experience under the Very Slow XP rule. Its configured multiplier and completion level require verified release values. It cannot be combined with Slow XP; Individual XP settings cannot bypass the active snapshot restriction.";
        case SETTING_QUEST_XP_ONLY:
            return "Character experience is restricted to quest and dungeon-finder quest XP sources. Creature kills do not award character XP under this rule; the existing pet XP path is preserved. Progression gates and other active XP restrictions still apply.";
        case SETTING_IRON_MAN:
            return "No resurrection while active, no talents, poor or normal equipment only, no enchantment application, restricted trade skills with existing class-skill exceptions, no potions, elixirs or flasks, restrictions on buff foods, and no group invitations or acceptance. Talent milestone rewards are incompatible while Iron Man applies. Actual reward settings and admission require server review.";
        case SETTING_COST_OF_LIVING:
            return "Seven independent multipliers apply to eligible riding, mounts, class and profession training, vendor purchases, flights and repairs. Only copper is scaled; pet-only and the established fixed-price Plainsrunning rite are excluded. Guild-funded repairs are blocked. Protected payments are not active in this preview.";
        default: return {};
    }
}
constexpr bool CoversRegistry()
{
    for (auto const& rule:Rules)
    {
        auto copy=Description(rule);
        if (copy.empty() || copy.size()>512) return false;
        for (unsigned char ch:copy)
            if(ch<32 || ch>126) return false;
    }
    return true;
}
static_assert(CoversRegistry(),"Review player copy for every supported handler revision");
}
