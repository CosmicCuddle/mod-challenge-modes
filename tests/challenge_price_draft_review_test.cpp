#include "ChallengePriceDraftReview.h"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <limits>

using namespace NaxxChallenge::CostOfLiving;
using namespace NaxxChallenge::SelectionReview;

int main()
{
    constexpr auto cap = std::numeric_limits<std::uint32_t>::max();
    std::array<DraftRate, CategoryCount> rates{};
    for (std::size_t i = 0; i < rates.size(); ++i)
        rates[i] = {static_cast<Category>(i), ApprovedPreset.quarters[i]};

    auto original = InspectPriceDraft(true, rates);
    assert(original.status == PriceDraftStatus::Candidate && original.profile);
    assert(original.profile->quarters == ApprovedPreset.quarters);
    assert(original.profile->classificationRevision == 0 && original.profile->overrides.empty());
    std::reverse(rates.begin(), rates.end());
    auto reordered = InspectPriceDraft(true, rates);
    assert(reordered.status == PriceDraftStatus::Candidate && reordered.profile);
    assert(reordered.profile->quarters == original.profile->quarters);
    std::reverse(rates.begin(), rates.end());

    unsigned cases = 0;
    for (std::size_t i = 0; i < rates.size(); ++i)
        for (std::uint32_t q = MinQuarters; q <= MaxQuarters; ++q)
        {
            auto input = rates;
            input[i].quarters = q;
            auto result = InspectPriceDraft(true, input);
            assert(result.status == PriceDraftStatus::Candidate && result.profile);
            for (std::size_t j = 0; j < input.size(); ++j)
            {
                auto cat = static_cast<Category>(j);
                assert(result.profile->quarters[j] == input[j].quarters);
                assert(PreviewCopper(result, cat, 103, cap) == 103u * input[j].quarters / MinQuarters);
                assert(PreviewCopper(result, cat, 0, cap) == 0);
            }
            ++cases;
        }

    auto disabled = InspectPriceDraft(false, {});
    assert(disabled.status == PriceDraftStatus::Disabled && !disabled.profile);
    assert(PreviewCopper(disabled, Category::Repair, 103, cap) == 103);
    auto badDisabled = InspectPriceDraft(false, rates);
    assert(badDisabled.status == PriceDraftStatus::UnexpectedRates && !badDisabled.profile);
    assert(!PreviewCopper(badDisabled, Category::Repair, 103, cap));
    auto missing = InspectPriceDraft(true, std::span(rates).first(6));
    assert(missing.status == PriceDraftStatus::MissingRates && !missing.profile);
    std::array<DraftRate, CategoryCount + 1> excess{};
    assert(InspectPriceDraft(true, excess).status == PriceDraftStatus::MissingRates);
    auto duplicate = rates;
    duplicate[6].category = duplicate[0].category;
    assert(InspectPriceDraft(true, duplicate).status == PriceDraftStatus::DuplicateCategory);
    auto unknown = rates;
    unknown[0].category = Category::Count;
    assert(InspectPriceDraft(true, unknown).status == PriceDraftStatus::UnknownCategory);
    for (auto q : {0u, 3u, 21u, 260u, cap})
    {
        auto invalid = rates;
        invalid[0].quarters = q;
        auto result = InspectPriceDraft(true, invalid);
        assert(result.status == PriceDraftStatus::InvalidRate && !result.profile);
        assert(!PreviewCopper(result, Category::Riding, 100, cap));
    }
    assert(!PreviewCopper(original, Category::Riding, cap, cap));
    assert(!PreviewCopper(original, Category::Count, 100, cap));
    assert(!RepairFundingAllowed(&*original.profile, true));
    assert(RepairFundingAllowed(nullptr, true));
    std::cout << "PASS: " << cases << " independent draft rate cases, preview parity, disabled/malformed profiles and overflow refusal\n";
}
