#include <utility>
#include "ChallengeSelectionReview.h"
#include <array>
#include <cassert>
#include <iostream>

using namespace NaxxChallenge;
using namespace NaxxChallenge::SelectionReview;

int main()
{
    constexpr auto all = KnownRulesMask();
    constexpr Context fixture{LegacyRulesMask, LegacyRulesMask};
    constexpr Context every{all, all}; // synthetic, not an approved live catalogue
    constexpr std::array<std::string_view, 1> hc{"hardcore"};
    constexpr std::array<std::string_view, 1> cost{"cost-of-living"};
    static_assert(Inspect(hc, fixture).status == Status::Candidate);
    static_assert(Inspect(cost, fixture).status == Status::NotAvailable);
    static_assert(Inspect(hc, {all | (1u << 8), all}).status == Status::InvalidContext);
    assert(Inspect({}, every).status == Status::Empty);
    std::array<std::string_view, 10> tooMany{};
    assert(Inspect(tooMany, every).status == Status::TooMany);

    for (auto bad : {"", "Hardcore", "hardcore ", "8", "hardcore-dead", "unknown"})
    {
        std::array<std::string_view, 1> ids{bad};
        auto result = Inspect(ids, every);
        assert(result.status == Status::UnknownRule && result.candidate == 0);
    }

    // Exhaust every subset of the nine actual registry entries.
    std::size_t checked = 0;
    for (unsigned subset = 0; subset < (1u << Rules.size()); ++subset)
    {
        std::array<std::string_view, Rules.size()> ids{};
        std::size_t count = 0;
        RuleMask mask = 0;
        for (std::size_t i = 0; i < Rules.size(); ++i)
            if (subset & (1u << i))
            {
                ids[count++] = Rules[i].id;
                mask |= Bit(Rules[i].slot);
            }
        auto list = std::span(ids).first(count);
        auto result = Inspect(list, every);
        assert((result.status == Status::Candidate) == ValidSelection(mask));
        assert(result.candidate == (ValidSelection(mask) ? mask : 0));
        for (std::size_t i = 0; i < count / 2; ++i)
            std::swap(ids[i], ids[count - 1 - i]);
        auto reversed = Inspect(list, every);
        assert(reversed.status == result.status && reversed.candidate == result.candidate);
        auto restricted = Inspect(list, fixture);
        assert((restricted.status == Status::Candidate) ==
            (ValidSelection(mask) && !(mask & ~LegacyRulesMask)));
        if (restricted.status != Status::Candidate)
            assert(restricted.candidate == 0);
        ++checked;
    }
    for (auto const& rule : Rules)
    {
        auto bit = Bit(rule.slot);
        std::array<std::string_view, 1> ids{rule.id};
        std::array<std::string_view, 2> duplicate{rule.id, rule.id};
        assert(Inspect(duplicate, every).status == Status::DuplicateRule);
        assert(Inspect(ids, {all & ~bit, all}).status == Status::NotAvailable);
        assert(Inspect(ids, {all, all & ~bit}).status == Status::NotAvailable);
    }
    assert(Inspect(hc, {all, all | (1u << 31)}).status == Status::InvalidContext);
    std::cout << "PASS: " << checked << " registry subsets, order independence, duplicate and availability checks; no enrollment authority\n";
}
