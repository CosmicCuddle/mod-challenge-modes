#include "ChallengeBuilderDifficultyDraft.h"
#include <cassert>
#include <iostream>

using namespace NaxxChallenge;
using namespace NaxxChallenge::Builder;
using namespace NaxxChallenge::Builder::Difficulty;

int main()
{
    Catalogue c;
    c.version = 42;
    c.installed = c.enabled = c.approved = c.published = KnownRulesMask();
    c.permittedPrices.fill(AllowedRateBits);
    for (std::size_t i=0;i<c.reviewedSelections.size();++i)
        c.reviewedSelections[i]=ValidSelection(static_cast<RuleMask>(i));

    assert(Classify(1)==Band::Mild && Classify(2)==Band::Mild);
    assert(Classify(3)==Band::Medium && Classify(4)==Band::Medium);
    assert(Classify(5)==Band::Tough && Classify(7)==Band::Tough && Classify(8)==Band::Extreme);
    Quarters neutral{4,4,4,4,4,4,4}, max{20,20,20,20,20,20,20};
    assert(PricePoints(neutral)==1);
    assert(PricePoints(CostOfLiving::ApprovedPreset.quarters)==4);
    assert(PricePoints(max)==9);
    static_assert(DraftRevision==2);
    auto peak=neutral;
    peak[0]=20;
    assert(PricePoints(peak)==5);
    auto cost=Bit(SETTING_COST_OF_LIVING);
    auto hc=Bit(SETTING_HARDCORE), slow=Bit(SETTING_SLOW_XP_GAIN);
    assert(InspectDraft({42,hc,{}},c)->band==Band::Extreme);
    assert(InspectDraft({42,slow|cost,CostOfLiving::ApprovedPreset.quarters},c)->points==5);
    auto iron=Bit(SETTING_IRON_MAN), quality=Bit(SETTING_ITEM_QUALITY_LEVEL);
    auto crafted=Bit(SETTING_SELF_CRAFTED), quest=Bit(SETTING_QUEST_XP_ONLY);
    auto verySlow=Bit(SETTING_VERY_SLOW_XP_GAIN), semi=Bit(SETTING_SEMI_HARDCORE);
    auto ironOnly=InspectDraft({42,iron,{}},c);
    assert(ironOnly && ironOnly->band==Band::Extreme);
    assert(InspectDraft({42,iron|quality,{}},c)->points==ironOnly->points);
    assert(InspectDraft({42,iron|hc,{}},c)->points==ironOnly->points);
    assert(InspectDraft({42,iron|semi,{}},c)->points==ironOnly->points);
    assert(InspectDraft({42,crafted|quality,{}},c)->burden.equipment==5);
    assert(InspectDraft({42,quest|slow,{}},c)->burden.experience==5);
    assert(InspectDraft({42,quest|verySlow,{}},c)->burden.experience==6);
    assert(InspectDraft({42,cost,peak},c)->band==Band::Tough);
    assert(InspectDraft({42,cost,max},c)->band==Band::Extreme);
    assert(!InspectDraft({41,hc,{}},c));
    assert(!InspectDraft({42,0,{}},c));
    assert(!InspectDraft({42,1u<<8,{}},c));
    assert(!InspectDraft({42,hc,neutral},c));
    assert(!InspectDraft({42,cost,{}},c));
    auto invalid=neutral;
    invalid[0]=3;
    assert(!PricePoints(invalid));
    invalid[0]=21;
    assert(!InspectDraft({42,cost,invalid},c));
    auto restricted=c;
    restricted.reviewedSelections[hc|slow]=false;
    assert(!InspectDraft({42,hc|slow,{}},restricted));
    restricted.permittedPrices[0]=RateBit(4);
    assert(!InspectDraft({42,cost,max},restricted));
    std::array<unsigned,4> counts{};
    unsigned valid=0, monotonic=0;
    for (std::size_t i=0;i<c.reviewedSelections.size();++i)
    {
        Selection s{42,static_cast<RuleMask>(i),{}};
        if(s.selected&cost)s.pricing=CostOfLiving::ApprovedPreset.quarters;
        auto estimate=InspectDraft(s,c);
        assert(bool(estimate)==c.reviewedSelections[i]);
        if(!estimate)continue;
        ++valid;
        ++counts[static_cast<unsigned>(estimate->band)];
        for(auto const& rule:Rules)
        {
            if(s.selected&Bit(rule.slot))continue;
            Selection more=s;
            more.selected|=Bit(rule.slot);
            if(more.selected&cost)more.pricing=CostOfLiving::ApprovedPreset.quarters;
            auto increased=InspectDraft(more,c);
            if(!increased)continue;
            assert(increased->points>=estimate->points);
            assert(increased->band>=estimate->band);
            ++monotonic;
        }
    }
    unsigned priceTransitions=0;
    for(std::size_t i=0;i<neutral.size();++i)
        for(unsigned q=4;q<20;++q)
            for(auto base:{neutral,CostOfLiving::ApprovedPreset.quarters,max})
            {
                base[i]=static_cast<std::uint8_t>(q);
                auto previous=PricePoints(base);
                ++base[i];
                auto next=PricePoints(base);
                assert(previous && next && *next>=*previous);
                ++priceTransitions;
            }
    std::cout<<"PASS: "<<valid<<" synthetic overlap-aware difficulty estimates, "<<monotonic<<" compatible additions, "<<priceTransitions<<" monotonic price transitions; distribution "
             <<counts[0]<<"/"<<counts[1]<<"/"<<counts[2]<<"/"<<counts[3]<<" (not a gameplay balance result)\n";
}
