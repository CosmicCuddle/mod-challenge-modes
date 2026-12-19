#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace NaxxChallenge::CostOfLiving
{
// Stable internal category order; do not reorder once profiles are persisted.
enum class Category : std::uint8_t
{
    Riding, Mount, ClassTraining, ProfessionTraining, Vendor, Flight, Repair, Count
};
inline constexpr std::size_t CategoryCount = static_cast<std::size_t>(Category::Count);
inline constexpr std::uint8_t MinQuarters = 4;
inline constexpr std::uint8_t MaxQuarters = 20;

// Exact quarter steps, not floats. Default construction is intentionally
// neutral and is NOT a published preset or an enrollment authorization.
struct Profile
{
    std::array<std::uint8_t, CategoryCount> quarters{4, 4, 4, 4, 4, 4, 4};

    constexpr bool Valid() const
    {
        for (auto value : quarters)
            if (value < MinQuarters || value > MaxQuarters)
                return false;
        return true;
    }
};

// The caller supplies the existing effective, already discounted copper
// amount and a single classified category. Null profile means nonparticipant.
// Overflow is a refusal, never a capped or wrapped bargain. A positive
// discounted price cannot become free. Zero is preserved.
constexpr std::optional<std::uint32_t> EffectiveCopper(
    Profile const* profile, Category category, std::uint32_t copper, std::uint32_t maxCopper)
{
    auto const index = static_cast<std::size_t>(category);
    if (index >= CategoryCount || (profile && !profile->Valid()))
        return std::nullopt;
    auto const rate = profile ? profile->quarters[index] : MinQuarters;
    auto const scaled = std::uint64_t(copper) * rate / MinQuarters;
    if (scaled > maxCopper)
        return std::nullopt;
    return static_cast<std::uint32_t>(scaled);
}

// A vendor packet exposes a unit (BuyCount bundle) quote, not a separately
// rounded multi-bundle total. Use the same quote for the debit and reject
// unrepresentable totals. The final integration must explicitly review
// this rounding choice against the pricing contract.
constexpr std::optional<std::uint32_t> QuotedQuantityCopper(
    std::uint32_t bundleQuote, std::uint32_t quantity, std::uint32_t maxCopper)
{
    if (!quantity)
        return std::nullopt;
    auto const total = std::uint64_t(bundleQuote) * quantity;
    if (total > maxCopper)
        return std::nullopt;
    return static_cast<std::uint32_t>(total);
}

// Enrollment itself blocks guild funding, including a neutral 1x repair
// setting. Never silently convert a guild-funded request to personal debit.
constexpr bool RepairFundingAllowed(Profile const* profile, bool guildFunded)
{
    return !profile || (profile->Valid() && !guildFunded);
}
}
