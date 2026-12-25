#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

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
inline constexpr std::size_t MaxClassificationOverrides = 128;

// Stable persisted values, scoped to an exact NPC template and offer ID.
enum class OfferKind : std::uint8_t { Trainer = 1, Vendor = 2 };
struct ClassificationOverride
{
    OfferKind kind;
    std::uint32_t npcEntry;
    std::uint32_t offerId;
    Category category;
    std::string reason;

    constexpr auto Key() const { return std::tuple{kind, npcEntry, offerId}; }
    constexpr bool Valid() const
    {
        if (!npcEntry || !offerId || reason.empty() || reason.size() > 96)
            return false;
        // Deliberately narrow ASCII audit text, safe for the storage contract.
        bool hasText = false;
        for (char c : reason)
        {
            bool const alnum = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
            if (!alnum && c != ' ' && c != '-' && c != '_' && c != '.')
                return false;
            hasText |= alnum;
        }
        if (!hasText)
            return false;
        if (kind == OfferKind::Trainer)
        {
            // Never reclassify the established fixed cultural rite.
            if (npcEntry == 3690 && offerId == 90068)
                return false;
            return category == Category::Riding || category == Category::ClassTraining || category == Category::ProfessionTraining;
        }
        if (kind == OfferKind::Vendor)
            return category == Category::Mount || category == Category::Vendor;
        return false;
    }
    bool operator==(ClassificationOverride const&) const = default;
};

// Exact quarter steps, not floats. Default construction is intentionally
// neutral for internal storage validation. The approved preset is explicit;
// default construction is not an enrollment authorization.
struct Profile
{
    std::array<std::uint8_t, CategoryCount> quarters{4, 4, 4, 4, 4, 4, 4};
    // Revision 0 is the existing automatic-classification-only profile.
    // Positive revisions capture a complete reviewed, sorted override set.
    std::uint32_t classificationRevision = 0;
    std::vector<ClassificationOverride> overrides{};

    constexpr bool Valid() const
    {
        for (auto value : quarters)
            if (value < MinQuarters || value > MaxQuarters)
                return false;
        if (overrides.size() > MaxClassificationOverrides ||
            ((classificationRevision == 0) != overrides.empty()))
            return false;
        for (std::size_t i = 0; i < overrides.size(); ++i)
            if (!overrides[i].Valid() || (i && !(overrides[i-1].Key() < overrides[i].Key())))
                return false;
        return true;
    }

    constexpr std::optional<Category> FindOverride(OfferKind kind, std::uint32_t npc, std::uint32_t offer) const
    {
        auto const key = std::tuple{kind, npc, offer};
        for (auto const& entry : overrides)
            if (entry.Key() == key)
                return entry.category;
        return std::nullopt;
    }
};

inline constexpr std::string_view PresetName = "Cost of Living";
inline constexpr Profile ApprovedPreset{{10, 10, 12, 8, 6, 8, 8}};
static_assert(ApprovedPreset.Valid());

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
// rounded multi-bundle total. Owner approved quote times quantity; reject
// unrepresentable totals and the zero-bundle/positive aggregate mismatch.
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

// Core Trainer::Type values are adapted explicitly at the call site.
// Riding skill grants take precedence over the trainer's nominal type;
// ambiguous riding+profession grants and unknown mount offers need review.
// Pet-only training is excluded by the owner-approved scope.
enum class TrainerKind { Class, Mount, Tradeskill, Pet, Unknown };
struct TrainerClassification
{
    bool valid;
    std::optional<Category> category;
};
constexpr TrainerClassification ClassifyTrainer(TrainerKind kind, bool ridingSkillGrant, bool professionEvidence)
{
    if (kind == TrainerKind::Unknown || (ridingSkillGrant && professionEvidence))
        return {false, std::nullopt};
    if (ridingSkillGrant)
        return {true, Category::Riding};
    if (professionEvidence || kind == TrainerKind::Tradeskill)
        return {true, Category::ProfessionTraining};
    if (kind == TrainerKind::Class)
        return {true, Category::ClassTraining};
    if (kind == TrainerKind::Pet)
        return {true, std::nullopt};
    return {false, std::nullopt}; // Do not guess that every mount trainer spell grants riding.
}

// Use item and taught-spell evidence rather than the vendor's name.
constexpr std::optional<Category> ClassifyVendor(bool mountItemTag, bool verifiedMountSpell, bool unresolvedEvidence)
{
    if (unresolvedEvidence || (mountItemTag && !verifiedMountSpell))
        return std::nullopt;
    return verifiedMountSpell ? Category::Mount : Category::Vendor;
}

// Each leg is a native effective discounted copper price. Freeze the
// complete route once; instant and normal flight must use the same sum.
// Owner approved checked sum of individually discounted/scaled legs.
inline std::optional<std::vector<std::uint32_t>> QuoteFlightRoute(
    Profile const& profile, std::vector<std::uint32_t> const& effectiveLegs, std::uint32_t cap)
{
    if (!profile.Valid() || effectiveLegs.empty())
        return std::nullopt;
    std::vector<std::uint32_t> quoted;
    quoted.reserve(effectiveLegs.size());
    std::uint64_t total = 0;
    for (auto leg : effectiveLegs)
    {
        auto const price = EffectiveCopper(&profile, Category::Flight, leg, cap);
        if (!price)
            return std::nullopt;
        total += *price;
        if (total > cap)
            return std::nullopt;
        quoted.push_back(*price);
    }
    return quoted;
}

// Enrollment itself blocks guild funding, including a neutral 1x repair
// setting. Never silently convert a guild-funded request to personal debit.
constexpr bool RepairFundingAllowed(Profile const* profile, bool guildFunded)
{
    return !profile || (profile->Valid() && !guildFunded);
}

constexpr std::optional<std::uint32_t> QuoteRepairCopper(
    Profile const* profile, bool guildFunded, std::uint32_t effectiveCopper, std::uint32_t cap)
{
    if (!RepairFundingAllowed(profile, guildFunded))
        return std::nullopt;
    return EffectiveCopper(profile, Category::Repair, effectiveCopper, cap);
}

// Isolated settlement classification, not a writer ABI or release authority.
// All evidence must be authenticated by the existing shared writer.
enum class SettlementState { Hold, ReadyForTerminalReview, TerminalConfirmed };
struct SettlementEvidence
{
    bool exactAttemptIntentReceipt, committedEffect, durableOwnerReconciliation;
    bool sameOrderedOwnerLane, openAttempt, exactTerminalReadback;
    bool positiveTerminalAck, conflictingOutcome;
};
constexpr SettlementState InspectSettlement(SettlementEvidence const& e)
{
    if (!e.exactAttemptIntentReceipt || !e.committedEffect ||
        !e.durableOwnerReconciliation || !e.sameOrderedOwnerLane || e.conflictingOutcome)
        return SettlementState::Hold;
    if (e.openAttempt)
        return (!e.exactTerminalReadback && !e.positiveTerminalAck)
            ? SettlementState::ReadyForTerminalReview : SettlementState::Hold;
    return e.exactTerminalReadback && e.positiveTerminalAck
        ? SettlementState::TerminalConfirmed : SettlementState::Hold;
}
static_assert(InspectSettlement({true,true,true,true,true,false,false,false}) == SettlementState::ReadyForTerminalReview);
static_assert(InspectSettlement({true,true,true,true,false,true,true,false}) == SettlementState::TerminalConfirmed);
static_assert(InspectSettlement({true,true,false,true,false,true,true,false}) == SettlementState::Hold);
static_assert(InspectSettlement({true,true,true,true,false,true,false,false}) == SettlementState::Hold);
static_assert(InspectSettlement({true,true,true,true,false,false,true,false}) == SettlementState::Hold);
static_assert(InspectSettlement({false,true,true,true,false,true,true,false}) == SettlementState::Hold);
static_assert(InspectSettlement({true,true,true,false,false,true,true,false}) == SettlementState::Hold);
static_assert(InspectSettlement({true,true,true,true,true,true,true,false}) == SettlementState::Hold);
static_assert(InspectSettlement({true,true,true,true,false,true,true,true}) == SettlementState::Hold);
static_assert(InspectSettlement({true,false,true,true,false,true,true,false}) == SettlementState::Hold);
}
