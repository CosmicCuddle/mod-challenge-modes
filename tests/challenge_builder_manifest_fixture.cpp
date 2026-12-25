#include "ChallengeBuilderManifest.h"
#include <cassert>
#include <iostream>
#include <sstream>

using namespace NaxxChallenge;
using namespace NaxxChallenge::Builder;

int main(int argc, char** argv)
{
    // Fixtures only. No installed configuration, database, or release access.
    if (argc != 2) return 2;
    std::string_view mode(argv[1]);
    Catalogue c;
    c.version = 42;
    if (mode == "synthetic")
    {
        c.installed = c.enabled = c.approved = c.published = KnownRulesMask();
        for (std::size_t i=0;i<c.permittedPrices.size();++i)
            c.permittedPrices[i] = RateBit(4) | RateBit(CostOfLiving::ApprovedPreset.quarters[i]);
        for (std::size_t i=0;i<c.reviewedSelections.size();++i)
            c.reviewedSelections[i] = ValidBuilderSelection(static_cast<RuleMask>(i));
        // Structurally compatible does not imply reviewed in real releases.
        c.reviewedSelections[Bit(SETTING_HARDCORE)|Bit(SETTING_SLOW_XP_GAIN)]=false;
    }
    else if (mode == "restricted")
    {
        c.installed = c.enabled = c.approved = KnownRulesMask();
        c.published = Bit(SETTING_HARDCORE);
        c.reviewedSelections[c.published] = true;
    }
    else if (mode != "empty" && mode != "vectors") return 2;

    Catalogue invalid = c;
    invalid.published |= 1u << 8;
    std::ostringstream rejected;
    assert(!Manifest::ExportDevelopment(rejected, invalid));
    assert(rejected.str().empty());

    if (mode == "vectors")
    {
        // Native expected outcomes for all 1024 masks and each individual
        // rate byte under the same synthetic catalogue used by JS tests.
        c.installed = c.enabled = c.approved = c.published = KnownRulesMask();
        for (std::size_t i=0;i<c.permittedPrices.size();++i)
            c.permittedPrices[i] = RateBit(4) | RateBit(CostOfLiving::ApprovedPreset.quarters[i]);
        for (std::size_t i=0;i<c.reviewedSelections.size();++i)
            c.reviewedSelections[i] = ValidBuilderSelection(static_cast<RuleMask>(i));
        c.reviewedSelections[Bit(SETTING_HARDCORE)|Bit(SETTING_SLOW_XP_GAIN)]=false;
        auto emit = [&](Selection const& s)
        {
            std::cout << "{\"ids\":";
            Manifest::WriteIds(std::cout,s.selected);
            std::cout << ",\"pricing\":";
            if (!s.pricing) std::cout << "null";
            else
            {
                std::cout << '[';
                for (std::size_t i=0;i<s.pricing->size();++i)
                {
                    if (i) std::cout << ',';
                    std::cout << unsigned((*s.pricing)[i]);
                }
                std::cout << ']';
            }
            // Unknown bits cannot be expressed by the public ID list.
            std::cout << ",\"unknownBits\":" << ((s.selected & ~KnownRulesMask()) ? "true" : "false")
                << ",\"code\":";
            auto code = Code::Encode(s,c);
            if (code) Manifest::WriteString(std::cout,*code);
            else std::cout << "null";
            std::cout << ",\"difficulty\":";
            auto d=Difficulty::InspectDraft(s,c);
            if (!d) std::cout << "null";
            else
            {
                constexpr std::array<std::string_view,4> bands{"Mild","Medium","Tough","Extreme"};
                auto const& a=d->burden;
                std::cout << "{\"points\":" << d->points << ",\"band\":";
                Manifest::WriteString(std::cout,bands[static_cast<unsigned>(d->band)]);
                std::cout << ",\"burden\":{\"death\":" << a.death << ",\"equipment\":" << a.equipment
                    << ",\"experience\":" << a.experience << ",\"economy\":" << a.economy
                    << ",\"other\":" << a.other << "}}";
            }
            std::cout << "}\n";
        };
        auto cost=Bit(SETTING_COST_OF_LIVING);
        for (unsigned i=0;i<c.reviewedSelections.size();++i)
        {
            Selection s{c.version,i,{}};
            if (i & cost) s.pricing=CostOfLiving::ApprovedPreset.quarters;
            emit(s);
        }
        for (std::size_t i=0;i<CostOfLiving::CategoryCount;++i)
            for (unsigned q=0;q<256;++q)
            {
                Selection s{c.version,cost,CostOfLiving::ApprovedPreset.quarters};
                (*s.pricing)[i]=static_cast<std::uint8_t>(q);
                emit(s);
            }
        return std::cout ? 0 : 1;
    }
    if (mode == "synthetic")
    {
        auto cost=Bit(SETTING_COST_OF_LIVING);
        std::array<Presets::Preset,4> presets{{
            {"frugal-adventurer","Frugal Adventurer",1,{42,cost|Bit(SETTING_SLOW_XP_GAIN),CostOfLiving::ApprovedPreset.quarters}},
            {"iron-economy","Iron Economy",1,{42,cost|Bit(SETTING_HARDCORE),CostOfLiving::ApprovedPreset.quarters}},
            {"long-road","Long Road",1,{42,cost|Bit(SETTING_QUEST_XP_ONLY),CostOfLiving::ApprovedPreset.quarters}},
            {"crafted-survival","Crafted Survival",1,{42,Bit(SETTING_SELF_CRAFTED)|Bit(SETTING_HARDCORE),{}}}
        }};
        assert(Presets::Valid(presets,c));
        auto bad=presets; bad[0].selection.catalogueVersion=41;
        assert(!Presets::Valid(bad,c));
        bad=presets; bad[0].id=bad[1].id; assert(!Presets::Valid(bad,c));
        bad=presets; bad[0].name=bad[1].name; assert(!Presets::Valid(bad,c));
        bad=presets; bad[0].revision=0; assert(!Presets::Valid(bad,c));
        bad=presets; bad[0].id="Bad Id"; assert(!Presets::Valid(bad,c));
        bad=presets; bad[0].name=" "; assert(!Presets::Valid(bad,c));
        bad=presets; bad[0].selection.selected=Bit(SETTING_HARDCORE)|Bit(SETTING_SLOW_XP_GAIN);
        bad[0].selection.pricing.reset(); assert(!Presets::Valid(bad,c));
        bad=presets; (*bad[0].selection.pricing)[0]=20; assert(!Presets::Valid(bad,c));
        std::ostringstream refused; assert(!Manifest::ExportDevelopment(refused,c,bad));
        assert(refused.str().empty());
        return Manifest::ExportDevelopment(std::cout,c,presets) ? 0 : 1;
    }
    return Manifest::ExportDevelopment(std::cout,c) ? 0 : 1;
}
