#include "ChallengeSoulDisplayPolicy.h"
#include <cassert>
#include <iostream>

using namespace NaxxChallenge::UnbrokenSoul;
int main()
{
    unsigned cases=0;
    for (unsigned tier=0; tier<4; ++tier)
        for (unsigned mask=0; mask<8; ++mask)
        {
            Selection selection{SelectionStatus::Verified, static_cast<Tier>(tier)};
            DisplayObservation observation{true,true,true,{}};
            for (unsigned i=0; i<3; ++i)
                if (mask & (1u<<i))
                    observation.tiers[i]={1,0,1};
            auto const plan=PlanDisplay(selection,observation);
            if (mask >= (1u<<tier))
            {
                assert(plan.status==DisplayStatus::HoldForReview && !plan.removeMask && !plan.addSpell);
            }
            else
            {
                unsigned wanted=tier ? (1u<<(tier-1)) : 0;
                assert(plan.removeMask==(mask & ~wanted));
                assert(plan.addSpell==(wanted && !(mask & wanted) ? DisplaySpells[tier-1] : 0));
                assert(plan.status==(mask==wanted ? DisplayStatus::AlreadyCorrect : DisplayStatus::CandidateChange));
            }
            ++cases;
        }
    Selection earned{SelectionStatus::Verified,Tier::Level70};
    DisplayObservation observed{true,true,true,{{{1,0,1},{0,0,0},{0,0,0}}}};
    auto assertHold=[&](Selection s, DisplayObservation const& o)
    {
        auto p=PlanDisplay(s,o);
        assert(p.status==DisplayStatus::HoldForReview && !p.removeMask && !p.addSpell);
        ++cases;
    };
    assertHold({SelectionStatus::Invalid,Tier::Level70},observed);
    assertHold({SelectionStatus::HoldForReview,Tier::None},observed);
    assertHold({SelectionStatus::Verified,static_cast<Tier>(255)},observed);
    for (unsigned i=0; i<3; ++i)
    {
        auto bad=observed;
        if (i==0) bad.exactAssetsApprovedAndVerified=false;
        if (i==1) bad.stableLivingAttachment=false;
        if (i==2) bad.completeAuraObservation=false;
        assertHold(earned,bad);
    }
    for (auto a : {DisplayAura{1,1,1},DisplayAura{2,0,2},DisplayAura{1,0,2},DisplayAura{0,0,1},DisplayAura{1,0,0}})
    {
        auto bad=observed;
        bad.tiers[1]=a;
        assertHold(earned,bad);
    }
    auto plan=PlanDisplay(earned,observed);
    assert(plan.addSpell==90072 && plan.removeMask==1);
    observed.tiers[0]={0,0,0};
    observed.tiers[1]={1,0,1};
    plan=PlanDisplay(earned,observed);
    assert(plan.status==DisplayStatus::AlreadyCorrect && !plan.removeMask && !plan.addSpell);
    std::cout << "PASS " << cases << " Soul display combinations/refusals and idempotent tier transition; no native mutation\n";
}
