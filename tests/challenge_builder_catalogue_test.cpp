#include "ChallengeBuilderCatalogue.h"
#include <cassert>
#include <iostream>

using namespace NaxxChallenge;
using namespace NaxxChallenge::Builder;

int main()
{
    Catalogue c;
    auto hc = Bit(SETTING_HARDCORE), slow = Bit(SETTING_SLOW_XP_GAIN);
    auto cost = Bit(SETTING_COST_OF_LIVING);
    auto all = KnownRulesMask();
    assert(!ValidCatalogue(c));
    c.version = 7;
    assert(ValidCatalogue(c)); // empty release: no public choices
    assert(Inspect({7,hc,{}},c) == Status::Unpublished);
    c.installed = c.enabled = c.approved = c.published = hc | slow | cost;
    for (std::size_t i=0;i<c.permittedPrices.size();++i)
        c.permittedPrices[i] = RateBit(4) | RateBit(CostOfLiving::ApprovedPreset.quarters[i]);
    c.reviewedSelections[hc] = c.reviewedSelections[slow] = c.reviewedSelections[cost] = true;
    c.reviewedSelections[hc | slow] = true;
    assert(ValidCatalogue(c));
    assert(Inspect({7,hc,{}},c) == Status::Candidate);
    assert(Inspect({7,hc | slow,{}},c) == Status::Candidate);
    assert(Inspect({7,hc | cost,CostOfLiving::ApprovedPreset.quarters},c) == Status::CombinationNotReviewed);
    assert(Inspect({6,hc,{}},c) == Status::StaleVersion);
    assert(Inspect({8,hc,{}},c) == Status::StaleVersion);
    assert(Inspect({7,0,{}},c) == Status::InvalidSelection);
    assert(Inspect({7,1u<<8,{}},c) == Status::InvalidSelection);
    assert(Inspect({7,hc | Bit(SETTING_SEMI_HARDCORE),{}},c) == Status::InvalidSelection);
    assert(Inspect({7,Bit(SETTING_SELF_CRAFTED),{}},c) == Status::Unpublished);
    assert(Inspect({7,hc,CostOfLiving::ApprovedPreset.quarters},c) == Status::UnexpectedPricing);
    assert(Inspect({7,cost,{}},c) == Status::MissingPricing);
    assert(Inspect({7,cost,CostOfLiving::ApprovedPreset.quarters},c) == Status::Candidate);
    auto full=c;full.installed=full.enabled=full.approved=full.published=all;
    auto iron=Bit(SETTING_IRON_MAN);
    for(auto excluded:{SETTING_HARDCORE,SETTING_SEMI_HARDCORE,SETTING_SELF_CRAFTED,SETTING_ITEM_QUALITY_LEVEL})
    {
        auto mask=iron|Bit(excluded);
        assert(!ValidBuilderSelection(mask));
        assert(Inspect({7,mask,{}},full)==Status::InvalidSelection);
        auto invalid=full;invalid.reviewedSelections[mask]=true;
        assert(!ValidCatalogue(invalid));
    }
    assert(ValidSelection(iron|hc)); // Legacy registry is deliberately unchanged.
    unsigned tested=0;
    for (std::size_t i=0;i<c.permittedPrices.size();++i)
        for (unsigned q=0;q<256;++q)
        {
            auto rates=CostOfLiving::ApprovedPreset.quarters;
            rates[i]=static_cast<std::uint8_t>(q);
            assert((Inspect({7,cost,rates},c)==Status::Candidate) ==
                (q==4 || q==CostOfLiving::ApprovedPreset.quarters[i]));
            ++tested;
        }
    auto bad=c; bad.installed &= ~cost; assert(!ValidCatalogue(bad));
    bad=c; bad.enabled &= ~cost; assert(!ValidCatalogue(bad));
    bad=c; bad.approved &= ~cost; assert(!ValidCatalogue(bad));
    bad=c; bad.published |= (1u<<8); assert(!ValidCatalogue(bad));
    bad=c; bad.permittedPrices[0]=0; assert(!ValidCatalogue(bad));
    bad=c; bad.permittedPrices[0]|=1u<<17; assert(!ValidCatalogue(bad));
    bad=c; bad.reviewedSelections[0]=true; assert(!ValidCatalogue(bad));
    bad=c; bad.reviewedSelections[1u<<8]=true; assert(!ValidCatalogue(bad));
    bad=c; bad.reviewedSelections[Bit(SETTING_SELF_CRAFTED)]=true; assert(!ValidCatalogue(bad));
    bad=c; bad.published &= ~cost; assert(!ValidCatalogue(bad));
    bad=c; bad.installed=all; bad.enabled=all; bad.approved=all;
    assert(Inspect({7,Bit(SETTING_SELF_CRAFTED),{}},bad)==Status::Unpublished);
    std::cout << "PASS: " << tested << " published rate byte cases; version, publication, reviewed combinations and malformed catalogue refusal\n";
}
