#ifndef NAXXRAMAS_CHALLENGE_RUN_SNAPSHOT_H
#define NAXXRAMAS_CHALLENGE_RUN_SNAPSHOT_H

#include "ChallengeRuleRegistry.h"
#include "ChallengeCostOfLivingPolicy.h"
#include <cmath>
#include <bit>
#include <map>
#include <optional>
#include <vector>
#include <utility>

namespace NaxxChallenge
{
// Version 1 is an internal legacy snapshot format, not a public selection code.
// Runtime lifecycle and reward claim state are deliberately separate.
using MilestoneMap = std::map<std::uint8_t, std::uint32_t>;

struct RuleParameters
{
    float xpMultiplier = 1.0f;
    std::uint32_t disableLevel = 0;
    std::uint32_t itemRewardAmount = 1;
    MilestoneMap titles, talents, items, achievements;
    std::optional<CostOfLiving::Profile> costOfLiving;
};

struct RuleSnapshot
{
    ChallengeModeSettings slot;
    std::uint32_t handlerVersion;
    RuleParameters parameters;
};

class RunSnapshot
{
public:
    static constexpr std::uint32_t LegacySchemaVersion = 1;
    static constexpr std::uint32_t PricingSchemaVersion = 2;
    static constexpr std::uint32_t OverrideSchemaVersion = 3;
    [[nodiscard]] std::uint32_t SchemaVersion() const
    {
        auto const* pricing = Find(SETTING_COST_OF_LIVING);
        if (!pricing)
            return LegacySchemaVersion;
        return pricing->parameters.costOfLiving->classificationRevision ? OverrideSchemaVersion : PricingSchemaVersion;
    }

    // Inputs are copied, validated against the supported catalogue and ordered
    // by stable slot; the resulting value exposes no mutable rule references.
    static std::optional<RunSnapshot> Create(std::vector<RuleSnapshot> rules)
    {
        if (rules.empty() || rules.size() > Rules.size())
            return std::nullopt;

        RuleMask mask = 0;
        for (auto const& entry : rules)
        {
            auto const* definition = FindRule(entry.slot);
            if (!definition || entry.handlerVersion != definition->handlerVersion ||
                CanAdd(mask, entry.slot) != AddResult::Allowed ||
                !std::isfinite(entry.parameters.xpMultiplier) ||
                entry.parameters.xpMultiplier < 0 ||
                ((entry.slot == SETTING_COST_OF_LIVING) != entry.parameters.costOfLiving.has_value()) ||
                (entry.parameters.costOfLiving && !entry.parameters.costOfLiving->Valid()) ||
                (entry.slot == SETTING_COST_OF_LIVING && (entry.parameters.xpMultiplier != 1.0f ||
                    entry.parameters.disableLevel || !entry.parameters.titles.empty() || !entry.parameters.talents.empty() ||
                    !entry.parameters.items.empty() || !entry.parameters.achievements.empty())))
                return std::nullopt;
            mask |= Bit(entry.slot);
        }

        if (!ValidSelection(mask))
            return std::nullopt;

        std::vector<RuleSnapshot> ordered;
        ordered.reserve(rules.size());
        for (auto const& definition : Rules)
            for (auto& entry : rules)
                if (entry.slot == definition.slot)
                    ordered.push_back(std::move(entry));

        return RunSnapshot(mask, std::move(ordered));
    }

    [[nodiscard]] RuleMask Selected() const { return _mask; }
    [[nodiscard]] std::vector<RuleSnapshot> const& Entries() const { return _rules; }
    [[nodiscard]] RuleSnapshot const* Find(ChallengeModeSettings slot) const
    {
        for (auto const& entry : _rules)
            if (entry.slot == slot)
                return &entry;
        return nullptr;
    }

private:
    RunSnapshot(RuleMask mask, std::vector<RuleSnapshot> rules)
        : _mask(mask), _rules(std::move(rules)) {}

    RuleMask _mask;
    std::vector<RuleSnapshot> _rules;
};

// Exact immutable parameter equality, shared by isolated lifecycle and selection review.
inline bool SameFrozenRunSnapshot(RunSnapshot const& a,RunSnapshot const& b)
{
    if(a.Selected()!=b.Selected() || a.SchemaVersion()!=b.SchemaVersion() ||
       a.Entries().size()!=b.Entries().size()) return false;
    for(std::size_t i=0;i<a.Entries().size();++i)
    {
        auto const& x=a.Entries()[i]; auto const& y=b.Entries()[i];
        auto const& p=x.parameters; auto const& q=y.parameters;
        if(x.slot!=y.slot || x.handlerVersion!=y.handlerVersion ||
            std::bit_cast<std::uint32_t>(p.xpMultiplier)!=std::bit_cast<std::uint32_t>(q.xpMultiplier) ||
            p.disableLevel!=q.disableLevel || p.itemRewardAmount!=q.itemRewardAmount ||
            p.titles!=q.titles || p.talents!=q.talents || p.items!=q.items || p.achievements!=q.achievements ||
            p.costOfLiving.has_value()!=q.costOfLiving.has_value()) return false;
        if(p.costOfLiving && (p.costOfLiving->quarters!=q.costOfLiving->quarters ||
            p.costOfLiving->classificationRevision!=q.costOfLiving->classificationRevision ||
            p.costOfLiving->overrides!=q.costOfLiving->overrides)) return false;
    }
    return true;
}

// The staff-only recovery preview supports nonpricing snapshots only.
// Compare exact frozen values, not just selected bits. Any unexpected
// pricing profile is held for future integrated review.
inline bool SameRecoveryPreviewSnapshot(RunSnapshot const& a, RunSnapshot const& b)
{
    if (a.Selected() != b.Selected() || a.SchemaVersion() != b.SchemaVersion() ||
        a.Entries().size() != b.Entries().size())
        return false;
    for (std::size_t i = 0; i < a.Entries().size(); ++i)
    {
        auto const& x = a.Entries()[i];
        auto const& y = b.Entries()[i];
        auto const& p = x.parameters;
        auto const& q = y.parameters;
        if (x.slot != y.slot || x.handlerVersion != y.handlerVersion ||
            std::bit_cast<std::uint32_t>(p.xpMultiplier) != std::bit_cast<std::uint32_t>(q.xpMultiplier) ||
            p.disableLevel != q.disableLevel || p.itemRewardAmount != q.itemRewardAmount ||
            p.titles != q.titles || p.talents != q.talents || p.items != q.items ||
            p.achievements != q.achievements || p.costOfLiving || q.costOfLiving)
            return false;
    }
    return true;
}

}
#endif
