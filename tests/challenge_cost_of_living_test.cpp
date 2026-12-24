#include "ChallengeCostOfLivingPolicy.h"
#include <cstdint>
#include <iostream>
#include <limits>

using namespace NaxxChallenge::CostOfLiving;
#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " << #x << '\n'; return 1; } } while(false)

int main()
{
    constexpr std::uint32_t cap = std::numeric_limits<std::int32_t>::max();
    Profile draft = ApprovedPreset;
    CHECK(PresetName == "Cost of Living");
    CHECK((draft.quarters == std::array<std::uint8_t, CategoryCount>{10, 10, 12, 8, 6, 8, 8}));
    CHECK(draft.Valid());
    for (std::size_t i = 0; i < CategoryCount; ++i)
    {
        auto cat = static_cast<Category>(i);
        CHECK(EffectiveCopper(nullptr, cat, 100, cap) == 100);
        CHECK(EffectiveCopper(&draft, cat, 100, cap) == 25u * draft.quarters[i]);
        CHECK(EffectiveCopper(&draft, cat, 0, cap) == 0);
        CHECK(EffectiveCopper(&draft, cat, 1, cap).value() >= 1);
        for (unsigned rate = MinQuarters; rate <= MaxQuarters; ++rate)
        {
            Profile p;
            p.quarters[i] = rate;
            CHECK(p.Valid());
            CHECK(EffectiveCopper(&p, cat, 7, cap) == 7u * rate / 4);
            CHECK(EffectiveCopper(&p, cat, 123, cap) == 123u * rate / 4);
            auto other = static_cast<Category>((i+1)%CategoryCount);
            CHECK(EffectiveCopper(&p, other, 123, cap) == 123);
        }
    }
    CHECK(EffectiveCopper(&draft, Category::Flight, 800000, cap) == 1600000);
    CHECK(!EffectiveCopper(&draft, Category::ClassTraining, cap, cap));
    CHECK(!EffectiveCopper(nullptr, Category::Vendor, cap+1u, cap));
    CHECK(!EffectiveCopper(&draft, Category::Count, 1, cap));
    Profile invalid; invalid.quarters[0] = 3;
    CHECK(!invalid.Valid());
    CHECK(!EffectiveCopper(&invalid, Category::Repair, 100, cap));
    invalid.quarters[0] = 21;
    CHECK(!invalid.Valid());
    CHECK(!EffectiveCopper(&invalid, Category::Riding, 0, cap));
    CHECK(QuotedQuantityCopper(7, 3, cap) == 21);
    CHECK(QuotedQuantityCopper(0, 3, cap) == 0);
    CHECK(!QuotedQuantityCopper(7, 0, cap));
    CHECK(!QuotedQuantityCopper(cap, 2, cap));
    CHECK(RepairFundingAllowed(nullptr, true));
    CHECK(RepairFundingAllowed(&draft, false));
    CHECK(!RepairFundingAllowed(&draft, true));
    Profile neutral;
    CHECK(!RepairFundingAllowed(&neutral, true));
    CHECK(!RepairFundingAllowed(&invalid, false));
    CHECK(QuoteRepairCopper(nullptr, true, 7, cap) == 7);
    CHECK(QuoteRepairCopper(&draft, false, 7, cap) == 14);
    CHECK(QuoteRepairCopper(&neutral, false, 7, cap) == 7);
    CHECK(QuoteRepairCopper(&draft, false, 0, cap) == 0);
    CHECK(!QuoteRepairCopper(&draft, true, 7, cap));
    CHECK(!QuoteRepairCopper(&neutral, true, 0, cap));
    CHECK(!QuoteRepairCopper(&invalid, false, 7, cap));
    CHECK(!QuoteRepairCopper(&draft, false, cap, cap));
    CHECK(ClassifyTrainer(TrainerKind::Mount, true, false).category == Category::Riding);
    CHECK(ClassifyTrainer(TrainerKind::Class, true, false).category == Category::Riding);
    CHECK(ClassifyTrainer(TrainerKind::Class, false, false).category == Category::ClassTraining);
    CHECK(ClassifyTrainer(TrainerKind::Class, false, true).category == Category::ProfessionTraining);
    CHECK(ClassifyTrainer(TrainerKind::Tradeskill, false, false).category == Category::ProfessionTraining);
    CHECK(!ClassifyTrainer(TrainerKind::Class, true, true).valid);
    CHECK(!ClassifyTrainer(TrainerKind::Mount, false, false).valid);
    CHECK(!ClassifyTrainer(TrainerKind::Unknown, false, false).valid);
    CHECK(ClassifyTrainer(TrainerKind::Pet, false, false).valid);
    CHECK(!ClassifyTrainer(TrainerKind::Pet, false, false).category);
    CHECK(ClassifyVendor(false, false, false) == Category::Vendor);
    CHECK(ClassifyVendor(true, true, false) == Category::Mount);
    CHECK(ClassifyVendor(false, true, false) == Category::Mount);
    CHECK(!ClassifyVendor(true, false, false));
    CHECK(!ClassifyVendor(false, false, true));
    CHECK(!ClassifyVendor(true, true, true));
    CHECK(EffectiveCopper(&draft, *ClassifyVendor(true, true, false), 7, cap) == 17);
    CHECK(EffectiveCopper(&draft, *ClassifyVendor(false, false, false), 7, cap) == 10);
    CHECK(QuotedQuantityCopper(17, 3, cap) == 51);
    CHECK(QuotedQuantityCopper(10, 3, cap) == 30);
    // Positive copper is scaled independently of the untouched extended
    // currency requirements; token-only native price stays zero.
    CHECK(EffectiveCopper(&draft, Category::Vendor, 0, cap) == 0);
    CHECK(EffectiveCopper(&draft, Category::Vendor, 101, cap) == 151);
    CHECK(QuotedQuantityCopper(151, 3, cap) == 453);
    auto const flight = QuoteFlightRoute(draft, {7, 0, 13}, cap);
    CHECK(flight && flight->size() == 3);
    CHECK((*flight)[0] == 14 && (*flight)[1] == 0 && (*flight)[2] == 26);
    CHECK(QuoteFlightRoute(neutral, {7, 0, 13}, cap) == (std::vector<std::uint32_t>{7, 0, 13}));
    CHECK(!QuoteFlightRoute(draft, {}, cap));
    CHECK(!QuoteFlightRoute(invalid, {1}, cap));
    CHECK(!QuoteFlightRoute(draft, {cap}, cap));
    CHECK(!QuoteFlightRoute(draft, {cap / 2, 2}, cap));
    Profile quarter;
    quarter.quarters[static_cast<std::size_t>(Category::Flight)] = 5;
    CHECK(QuoteFlightRoute(quarter, {3, 3}, cap) == (std::vector<std::uint32_t>{3, 3}));
    // Both display and charge paths consume the final effective copper, not
    // the original base cost. Refunds use the resulting actual debit.
    CHECK(EffectiveCopper(&draft, Category::ClassTraining, 85, cap) == 255);
    Profile revised = draft;
    revised.classificationRevision = 7;
    revised.overrides = {
        {OfferKind::Trainer, 101, 200, Category::Riding, "Reviewed custom riding wrapper"},
        {OfferKind::Vendor, 101, 200, Category::Mount, "Reviewed custom mount item"}
    };
    CHECK(revised.Valid());
    CHECK(!draft.FindOverride(OfferKind::Trainer, 101, 200));
    CHECK(revised.FindOverride(OfferKind::Trainer, 101, 200) == Category::Riding);
    CHECK(revised.FindOverride(OfferKind::Vendor, 101, 200) == Category::Mount);
    CHECK(!revised.FindOverride(OfferKind::Vendor, 102, 200));
    CHECK(!revised.FindOverride(OfferKind::Vendor, 101, 201));
    auto malformed = revised;
    malformed.classificationRevision = 0;
    CHECK(!malformed.Valid());
    malformed = revised; malformed.overrides.clear();
    CHECK(!malformed.Valid());
    malformed = revised; malformed.overrides.push_back(malformed.overrides.back());
    CHECK(!malformed.Valid());
    malformed = revised; std::swap(malformed.overrides[0], malformed.overrides[1]);
    CHECK(!malformed.Valid());
    malformed = revised; malformed.overrides[0].npcEntry = 0;
    CHECK(!malformed.Valid());
    malformed = revised; malformed.overrides[0].offerId = 0;
    CHECK(!malformed.Valid());
    malformed = revised; malformed.overrides[0].category = Category::Vendor;
    CHECK(!malformed.Valid());
    malformed = revised; malformed.overrides[1].category = Category::Repair;
    CHECK(!malformed.Valid());
    malformed = revised; malformed.overrides[0].npcEntry = 3690; malformed.overrides[0].offerId = 90068;
    CHECK(!malformed.Valid());
    malformed = revised; malformed.overrides[0].reason = " ";
    CHECK(!malformed.Valid());
    malformed = revised; malformed.overrides[0].reason = "unreviewed' SQL";
    CHECK(!malformed.Valid());
    malformed = revised; malformed.overrides[0].reason = std::string(97, 'a');
    CHECK(!malformed.Valid());
    malformed = revised; malformed.overrides[0].kind = static_cast<OfferKind>(99);
    CHECK(!malformed.Valid());
    malformed = revised; malformed.overrides.resize(MaxClassificationOverrides + 1, malformed.overrides.front());
    CHECK(!malformed.Valid());
    // Exhaustive truth table: only two exact evidence combinations may
    // escape Hold. This tests classification, not authentication or release.
    unsigned held=0, ready=0, confirmed=0;
    for (unsigned mask=0; mask<256; ++mask)
    {
        auto bit=[mask](unsigned n){return (mask & (1u<<n)) != 0;};
        SettlementEvidence evidence{bit(0),bit(1),bit(2),bit(3),bit(4),bit(5),bit(6),bit(7)};
        auto state=InspectSettlement(evidence);
        auto expected=mask==31 ? SettlementState::ReadyForTerminalReview :
            mask==111 ? SettlementState::TerminalConfirmed : SettlementState::Hold;
        CHECK(state==expected);
        held += state==SettlementState::Hold;
        ready += state==SettlementState::ReadyForTerminalReview;
        confirmed += state==SettlementState::TerminalConfirmed;
    }
    CHECK(held==254 && ready==1 && confirmed==1);
    std::cout << "PASS: all 256 settlement evidence combinations; 254 held, one ready, one confirmed\n";
    std::cout << "PASS: seven independent pricing categories, 17 quarter rates, exact copper, quantity, overflow and repair funding\n";
}
