#include "ChallengeBuilderSelectionCode.h"
#include <cassert>
#include <iostream>
#include <limits>

using namespace NaxxChallenge;
using namespace NaxxChallenge::Builder;
using namespace NaxxChallenge::Builder::Code;

int main()
{
    Catalogue c;
    c.version = 42;
    c.installed = c.enabled = c.approved = c.published = KnownRulesMask();
    c.permittedPrices.fill(AllowedRateBits);
    for (std::size_t i = 0; i < c.reviewedSelections.size(); ++i)
        c.reviewedSelections[i] = ValidBuilderSelection(static_cast<RuleMask>(i));
    assert(ValidCatalogue(c));
    auto hc = Bit(SETTING_HARDCORE), slow = Bit(SETTING_SLOW_XP_GAIN);
    auto cost = Bit(SETTING_COST_OF_LIVING);
    assert(Encode({42,hc|slow,{}},c) == "NXC1:42:hardcore,slow-xp:-");
    assert(Encode({42,cost,CostOfLiving::ApprovedPreset.quarters},c) ==
        "NXC1:42:cost-of-living:10,10,12,8,6,8,8");
    unsigned roundtrips = 0;
    for (std::size_t i = 0; i < c.reviewedSelections.size(); ++i)
    {
        Selection s{42,static_cast<RuleMask>(i),{}};
        if (s.selected & cost) s.pricing = CostOfLiving::ApprovedPreset.quarters;
        auto encoded = Encode(s,c);
        assert(bool(encoded) == c.reviewedSelections[i]);
        if (!encoded) continue;
        auto decoded = Decode(*encoded,c);
        assert(decoded.status == DecodeStatus::Candidate && decoded.selection);
        assert(decoded.selection->catalogueVersion == s.catalogueVersion);
        assert(decoded.selection->selected == s.selected);
        assert(decoded.selection->pricing == s.pricing);
        assert(Encode(*decoded.selection,c) == encoded);
        ++roundtrips;
    }
    for (std::size_t i=0;i<CostOfLiving::CategoryCount;++i)
        for (std::uint8_t q=4;q<=20;++q)
        {
            Selection s{42,cost,CostOfLiving::ApprovedPreset.quarters};
            (*s.pricing)[i]=q;
            auto code=Encode(s,c);
            assert(code);
            auto decoded=Decode(*code,c);
            assert(decoded.selection && decoded.selection->pricing == s.pricing);
        }
    auto fail = [&](std::string_view code, DecodeStatus expected)
    {
        auto result=Decode(code,c);
        assert(result.status==expected && !result.selection);
    };
    for (auto text : {"","NXC2:42:hardcore:-","nxc1:42:hardcore:-"," NXC1:42:hardcore:-"})
        fail(text, DecodeStatus::UnsupportedFormat);
    for (auto text : {"NXC1:42","NXC1::hardcore:-","NXC1:042:hardcore:-","NXC1:+42:hardcore:-",
        "NXC1:4294967296:hardcore:-","NXC1:42::-","NXC1:42:hardcore,:-",
        "NXC1:42:hardcore,hardcore:-","NXC1:42:unknown:-","NXC1:42:hardcore-dead:-",
        "NXC1:42:slow-xp,hardcore:-","NXC1:42:hardcore:- ","NXC1:42:hardcore:-:",
        "NXC1:42:cost-of-living:4,4,4,4,4,4","NXC1:42:cost-of-living:4,4,4,4,4,4,4,4",
        "NXC1:42:cost-of-living:04,4,4,4,4,4,4","NXC1:42:cost-of-living:4,4,4,4,4,4,256",
        "NXC1:42:cost-of-living:4.0,4,4,4,4,4,4","NXC1:42:hardcore:-\n"})
        fail(text, DecodeStatus::Malformed);
    for (auto text : {"NXC1:41:hardcore:-","NXC1:43:hardcore:-","NXC1:42:hardcore,semi-hardcore:-","NXC1:42:hardcore,iron-man:-","NXC1:42:semi-hardcore,iron-man:-","NXC1:42:item-quality,iron-man:-","NXC1:42:self-crafted,iron-man:-",
        "NXC1:42:cost-of-living:-","NXC1:42:hardcore:4,4,4,4,4,4,4",
        "NXC1:42:cost-of-living:3,4,4,4,4,4,4","NXC1:42:cost-of-living:21,4,4,4,4,4,4"})
        fail(text, DecodeStatus::Rejected);
    fail(std::string(MaxLength+1,'x'),DecodeStatus::Oversized);
    auto embedded=std::string("NXC1:42:hardcore:-") + '\0';
    fail(embedded,DecodeStatus::Malformed);
    auto restricted=c;
    restricted.reviewedSelections[hc|slow]=false;
    assert(Decode("NXC1:42:hardcore,slow-xp:-",restricted).policy == Status::CombinationNotReviewed);
    restricted.permittedPrices[0]=RateBit(4);
    assert(Decode("NXC1:42:cost-of-living:10,10,12,8,6,8,8",restricted).policy == Status::UnpublishedRate);
    auto empty=Catalogue{};
    empty.version=42;
    assert(Decode("NXC1:42:hardcore:-",empty).policy == Status::Unpublished);
    auto max=c;
    max.version=std::numeric_limits<std::uint32_t>::max();
    auto code=Encode({max.version,hc,{}},max);
    assert(code && Decode(*code,max).selection);
    std::cout << "PASS: " << roundtrips << " reviewed synthetic combinations, 119 pricing roundtrips, canonical and malformed code refusal; no activation\n";
}
