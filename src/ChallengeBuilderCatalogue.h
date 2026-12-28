#pragma once

#include "ChallengeSelectionReview.h"
#include "ChallengeCostOfLivingPolicy.h"

namespace NaxxChallenge::Builder
{
// Development contract for a versioned catalogue derived from the server.
// The masks are supplied by a trusted future release process, never by the
// public selection. No production manifest, scoring or publication is implied.
using Quarters = std::array<std::uint8_t, CostOfLiving::CategoryCount>;
using RateOptions = std::array<std::uint32_t, CostOfLiving::CategoryCount>;
inline constexpr std::uint32_t AllowedRateBits = (1u << 17) - 1;
constexpr std::uint32_t RateBit(std::uint32_t quarters)
{
    return quarters >= CostOfLiving::MinQuarters && quarters <= CostOfLiving::MaxQuarters
        ? 1u << (quarters - CostOfLiving::MinQuarters) : 0;
}

// Owner-approved Stage 2 overlap exclusions for NEW builder selections.
// Preserve the legacy registry and persisted snapshot validator unchanged.
constexpr RuleMask SelectionConflicts(Rule const& rule)
{
    constexpr auto iron = Bit(SETTING_IRON_MAN);
    constexpr auto overlap = Bit(SETTING_HARDCORE) | Bit(SETTING_SEMI_HARDCORE) |
        Bit(SETTING_SELF_CRAFTED) | Bit(SETTING_ITEM_QUALITY_LEVEL);
    return rule.conflicts | (rule.slot == SETTING_IRON_MAN ? overlap :
        ((Bit(rule.slot) & overlap) ? iron : 0));
}
constexpr bool ValidBuilderSelection(RuleMask mask)
{
    if (!ValidSelection(mask)) return false;
    for (auto const& rule : Rules)
        if ((mask & Bit(rule.slot)) && (mask & SelectionConflicts(rule))) return false;
    return true;
}

struct Catalogue
{
    std::uint32_t version = 0;
    RuleMask installed = 0, enabled = 0, approved = 0, published = 0;
    RateOptions permittedPrices{};
    // Explicitly reviewed complete selections, not merely pairwise conflicts.
    // Stable mask indexes include the reserved bit 8, which is always rejected.
    std::array<bool, 1u << 10> reviewedSelections{};
};

constexpr bool ValidCatalogue(Catalogue const& c)
{
    auto const known = KnownRulesMask();
    if (!c.version || ((c.installed | c.enabled | c.approved | c.published) & ~known) ||
        (c.published & ~(c.installed & c.enabled & c.approved)))
        return false;
    bool const pricing = (c.published & Bit(SETTING_COST_OF_LIVING)) != 0;
    for (auto bits : c.permittedPrices)
        if ((bits & ~AllowedRateBits) || (pricing ? bits == 0 : bits != 0))
            return false;
    for (std::size_t i = 0; i < c.reviewedSelections.size(); ++i)
        if (c.reviewedSelections[i] &&
            (!ValidBuilderSelection(static_cast<RuleMask>(i)) || (i & ~c.published)))
            return false;
    return true;
}

struct Selection
{
    std::uint32_t catalogueVersion;
    RuleMask selected;
    std::optional<Quarters> pricing;
};

enum class Status
{
    InvalidCatalogue, StaleVersion, InvalidSelection, Unpublished,
    CombinationNotReviewed, UnexpectedPricing, MissingPricing,
    UnpublishedRate, Candidate
};

constexpr Status Inspect(Selection const& s, Catalogue const& c)
{
    if (!ValidCatalogue(c))
        return Status::InvalidCatalogue;
    if (s.catalogueVersion != c.version)
        return Status::StaleVersion;
    if (!ValidBuilderSelection(s.selected))
        return Status::InvalidSelection;
    if (s.selected & ~c.published)
        return Status::Unpublished;
    if (s.selected >= c.reviewedSelections.size() || !c.reviewedSelections[s.selected])
        return Status::CombinationNotReviewed;
    bool const pricing = (s.selected & Bit(SETTING_COST_OF_LIVING)) != 0;
    if (pricing && !s.pricing)
        return Status::MissingPricing;
    if (!pricing && s.pricing)
        return Status::UnexpectedPricing;
    if (s.pricing)
        for (std::size_t i = 0; i < s.pricing->size(); ++i)
            if (!(RateBit((*s.pricing)[i]) & c.permittedPrices[i]))
                return Status::UnpublishedRate;
    // Still untrusted choice data. Server must independently resolve frozen
    // parameters, revalidate current character, admission and confirmation.
    return Status::Candidate;
}
}
