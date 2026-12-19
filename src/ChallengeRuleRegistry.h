#ifndef NAXXRAMAS_CHALLENGE_RULE_REGISTRY_H
#define NAXXRAMAS_CHALLENGE_RULE_REGISTRY_H

#include <array>
#include <cstdint>
#include <string_view>

// Persisted legacy slots: do not renumber or repurpose.
enum ChallengeModeSettings
{
    SETTING_HARDCORE           = 0,
    SETTING_SEMI_HARDCORE      = 1,
    SETTING_SELF_CRAFTED       = 2,
    SETTING_ITEM_QUALITY_LEVEL = 3,
    SETTING_SLOW_XP_GAIN       = 4,
    SETTING_VERY_SLOW_XP_GAIN  = 5,
    SETTING_QUEST_XP_ONLY      = 6,
    SETTING_IRON_MAN           = 7,
    HARDCORE_DEAD              = 8,
    SETTING_COST_OF_LIVING     = 9
};

namespace NaxxChallenge
{
using RuleMask = std::uint32_t;
constexpr RuleMask Bit(ChallengeModeSettings id)
{
    return ((id >= SETTING_HARDCORE && id <= SETTING_IRON_MAN) || id == SETTING_COST_OF_LIVING)
        ? RuleMask{1} << static_cast<unsigned>(id) : 0;
}

struct Rule
{
    ChallengeModeSettings slot;
    std::string_view id;
    std::string_view configPrefix;
    std::string_view category;
    std::string_view description;
    RuleMask conflicts;
    std::uint32_t handlerVersion;
};

// Internal catalogue only: not a published manifest or approval of new combinations.
// Preserve upstream exclusions. Additional Iron Man overlap review and the
// Quest XP Only / reduced XP ordering decision remain outstanding.
inline constexpr std::size_t LegacyRuleCount = 8;
inline constexpr bool IsLegacyRule(ChallengeModeSettings slot) { return slot >= SETTING_HARDCORE && slot <= SETTING_IRON_MAN; }
inline constexpr RuleMask LegacyRulesMask = 255;
inline constexpr RuleMask SupportedRulesMask = LegacyRulesMask | Bit(SETTING_COST_OF_LIVING);
inline constexpr std::array<Rule, 9> Rules{{
    {SETTING_HARDCORE, "hardcore", "Hardcore", "death", "Permanent death", Bit(SETTING_SEMI_HARDCORE), 1},
    {SETTING_SEMI_HARDCORE, "semi-hardcore", "SemiHardcore", "death", "Death forfeits worn equipment and carried gold", Bit(SETTING_HARDCORE), 1},
    {SETTING_SELF_CRAFTED, "self-crafted", "SelfCrafted", "equipment", "Self-crafted equipment restriction", Bit(SETTING_IRON_MAN), 1},
    {SETTING_ITEM_QUALITY_LEVEL, "item-quality", "ItemQualityLevel", "equipment", "Normal or poor equipment quality restriction", 0, 1},
    {SETTING_SLOW_XP_GAIN, "slow-xp", "SlowXpGain", "experience", "Reduced experience rate", Bit(SETTING_VERY_SLOW_XP_GAIN), 1},
    {SETTING_VERY_SLOW_XP_GAIN, "very-slow-xp", "VerySlowXpGain", "experience", "Further reduced experience rate", Bit(SETTING_SLOW_XP_GAIN), 1},
    {SETTING_QUEST_XP_ONLY, "quest-xp-only", "QuestXpOnly", "experience", "Quest experience restriction", 0, 1},
    {SETTING_IRON_MAN, "iron-man", "IronMan", "multiple", "Existing Iron Man ruleset", Bit(SETTING_SELF_CRAFTED), 1},
    {SETTING_COST_OF_LIVING, "cost-of-living", "CostOfLiving", "economy", "Increased NPC service and purchase costs", 0, 1}
}};

constexpr Rule const* FindRule(ChallengeModeSettings id)
{
    for (auto const& rule : Rules)
        if (rule.slot == id)
            return &rule;
    return nullptr;
}

constexpr Rule const* FindRule(std::string_view id)
{
    for (auto const& rule : Rules)
        if (rule.id == id)
            return &rule;
    return nullptr;
}

constexpr bool ValidRegistry()
{
    for (std::size_t i = 0; i < Rules.size(); ++i)
    {
        auto const& a = Rules[i];
        if (static_cast<std::size_t>(a.slot) != (i < LegacyRuleCount ? i : i + 1) || !Bit(a.slot) ||
            a.id.empty() || a.configPrefix.empty() || a.handlerVersion == 0 ||
            (a.conflicts & Bit(a.slot)) || (a.conflicts & ~SupportedRulesMask))
            return false;
        for (std::size_t j = 0; j < Rules.size(); ++j)
        {
            auto const& b = Rules[j];
            if (i != j && (a.id == b.id || a.configPrefix == b.configPrefix))
                return false;
            if (bool(a.conflicts & Bit(b.slot)) != bool(b.conflicts & Bit(a.slot)))
                return false;
        }
    }
    return true;
}

constexpr RuleMask KnownRulesMask()
{
    RuleMask mask = 0;
    for (auto const& rule : Rules)
        mask |= Bit(rule.slot);
    return mask;
}

constexpr bool ValidSelection(RuleMask mask)
{
    if (!mask || (mask & ~KnownRulesMask()))
        return false;
    for (auto const& rule : Rules)
        if ((mask & Bit(rule.slot)) && (mask & rule.conflicts))
            return false;
    return true;
}

enum class AddResult { Allowed, Unknown, Duplicate, Conflict };

constexpr AddResult CanAdd(RuleMask active, ChallengeModeSettings id)
{
    auto const* rule = FindRule(id);
    if (!rule || (active & ~SupportedRulesMask))
        return AddResult::Unknown;
    if (active & Bit(id))
        return AddResult::Duplicate;
    if (active & rule->conflicts)
        return AddResult::Conflict;
    return AddResult::Allowed;
}

static_assert(ValidRegistry(), "Legacy catalogue IDs and conflicts must remain stable");
static_assert(FindRule(HARDCORE_DEAD) == nullptr, "Death marker is not selectable");
static_assert(CanAdd(Bit(SETTING_HARDCORE), SETTING_SEMI_HARDCORE) == AddResult::Conflict);
static_assert(CanAdd(Bit(SETTING_VERY_SLOW_XP_GAIN), SETTING_SLOW_XP_GAIN) == AddResult::Conflict);
static_assert(CanAdd(Bit(SETTING_SELF_CRAFTED), SETTING_IRON_MAN) == AddResult::Conflict);
static_assert(CanAdd(Bit(SETTING_HARDCORE), SETTING_HARDCORE) == AddResult::Duplicate);
static_assert(CanAdd(0, HARDCORE_DEAD) == AddResult::Unknown);
static_assert(CanAdd(Bit(SETTING_HARDCORE), SETTING_SELF_CRAFTED) == AddResult::Allowed);
}

#endif
