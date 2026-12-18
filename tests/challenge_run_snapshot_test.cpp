#include "ChallengeRunSnapshot.h"
#include <limits>
#include <iostream>

using namespace NaxxChallenge;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "FAIL line " << __LINE__ << ": " << #expr << '\n'; return 1; } } while (false)

int main()
{
    // Existing slots and all pairwise compatibility checks.
    for (auto const& a : Rules)
        for (auto const& b : Rules)
        {
            auto expected = a.slot == b.slot ? AddResult::Duplicate :
                ((a.conflicts & Bit(b.slot)) ? AddResult::Conflict : AddResult::Allowed);
            CHECK(CanAdd(Bit(a.slot), b.slot) == expected);
        }

    RuleParameters parameters;
    parameters.xpMultiplier = 0.5f;
    parameters.disableLevel = 60;
    parameters.itemRewardAmount = 2;
    parameters.items.emplace(60, 1234);
    RuleSnapshot slow{SETTING_SLOW_XP_GAIN, 1, parameters};
    RuleSnapshot hardcore{SETTING_HARDCORE, 1, {}};
    auto snapshot = RunSnapshot::Create({slow, hardcore});
    CHECK(snapshot.has_value());
    CHECK(snapshot->Entries().size() == 2);
    CHECK(snapshot->Entries()[0].slot == SETTING_HARDCORE);
    CHECK(snapshot->Selected() == (Bit(SETTING_HARDCORE) | Bit(SETTING_SLOW_XP_GAIN)));
    slow.parameters.xpMultiplier = 2.0f;
    slow.parameters.disableLevel = 70;
    slow.parameters.items[60] = 5678;
    auto const* captured = snapshot->Find(SETTING_SLOW_XP_GAIN);
    CHECK(captured && captured->parameters.xpMultiplier == 0.5f);
    CHECK(captured->parameters.disableLevel == 60);
    CHECK(captured->parameters.items.at(60) == 1234);
    CHECK(captured->parameters.itemRewardAmount == 2);
    CHECK(snapshot->Find(SETTING_IRON_MAN) == nullptr);

    CHECK(!RunSnapshot::Create({}));
    CHECK(!RunSnapshot::Create({hardcore, hardcore}));
    CHECK(!RunSnapshot::Create({hardcore, {SETTING_SEMI_HARDCORE, 1, {}}}));
    CHECK(!RunSnapshot::Create({slow, {SETTING_VERY_SLOW_XP_GAIN, 1, {}}}));
    CHECK(!RunSnapshot::Create({{SETTING_SELF_CRAFTED, 1, {}}, {SETTING_IRON_MAN, 1, {}}}));
    CHECK(!RunSnapshot::Create({{HARDCORE_DEAD, 1, {}}}));
    CHECK(!RunSnapshot::Create({{SETTING_HARDCORE, 999, {}}}));
    slow.parameters.xpMultiplier = -1;
    CHECK(!RunSnapshot::Create({slow}));
    slow.parameters.xpMultiplier = std::numeric_limits<float>::infinity();
    CHECK(!RunSnapshot::Create({slow}));
    slow.parameters.xpMultiplier = std::numeric_limits<float>::quiet_NaN();
    CHECK(!RunSnapshot::Create({slow}));
    std::cout << "PASS: registry pairs, snapshot ownership/order and invalid inputs\n";
}
