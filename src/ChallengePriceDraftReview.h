#include <utility>
#pragma once

#include "ChallengeCostOfLivingPolicy.h"
#include <span>

namespace NaxxChallenge::SelectionReview
{
// Internal draft preview, not a wire format or permission to enroll.
// Accept wide integer quarters to reject bad values before narrowing.
// Classification overrides and reward configuration remain server-owned.
struct DraftRate
{
    CostOfLiving::Category category;
    std::uint32_t quarters;
};

enum class PriceDraftStatus
{
    Disabled,
    UnexpectedRates,
    MissingRates,
    UnknownCategory,
    DuplicateCategory,
    InvalidRate,
    Candidate
};

struct PriceDraftResult
{
    PriceDraftStatus status;
    std::optional<CostOfLiving::Profile> profile{};
};

constexpr PriceDraftResult InspectPriceDraft(bool selected, std::span<DraftRate const> rates)
{
    using namespace CostOfLiving;
    if (!selected)
        return {rates.empty() ? PriceDraftStatus::Disabled : PriceDraftStatus::UnexpectedRates};
    if (rates.size() != CategoryCount)
        return {PriceDraftStatus::MissingRates};

    Profile candidate;
    std::array<bool, CategoryCount> seen{};
    for (auto const& rate : rates)
    {
        auto const index = static_cast<std::size_t>(rate.category);
        if (index >= CategoryCount)
            return {PriceDraftStatus::UnknownCategory};
        if (seen[index])
            return {PriceDraftStatus::DuplicateCategory};
        if (rate.quarters < MinQuarters || rate.quarters > MaxQuarters)
            return {PriceDraftStatus::InvalidRate};
        seen[index] = true;
        candidate.quarters[index] = static_cast<std::uint8_t>(rate.quarters);
    }
    if (!candidate.Valid())
        return {PriceDraftStatus::InvalidRate};
    return {PriceDraftStatus::Candidate, std::move(candidate)};
}

// Preview a hypothetical discounted unit price through the same native
// rounding policy. No actual vendor quote, payment, or entitlement.
constexpr std::optional<std::uint32_t> PreviewCopper(
    PriceDraftResult const& draft, CostOfLiving::Category category,
    std::uint32_t discountedCopper, std::uint32_t cap)
{
    if (draft.status == PriceDraftStatus::Disabled && !draft.profile)
        return CostOfLiving::EffectiveCopper(nullptr, category, discountedCopper, cap);
    if (draft.status != PriceDraftStatus::Candidate || !draft.profile)
        return std::nullopt;
    return CostOfLiving::EffectiveCopper(&*draft.profile, category, discountedCopper, cap);
}
}
