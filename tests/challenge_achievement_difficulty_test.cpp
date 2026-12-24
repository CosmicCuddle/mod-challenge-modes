#include "ChallengeAchievementDifficultyPolicy.h"
#include <cassert>
#include <limits>
#include <cmath>
using namespace NaxxChallenge;
using namespace NaxxChallenge::AchievementDifficulty;
int main()
{
    for (auto slot : {SETTING_SLOW_XP_GAIN,SETTING_VERY_SLOW_XP_GAIN})
    {
        RuleSnapshot r{slot,1,{}};
        float limit=slot==SETTING_SLOW_XP_GAIN?0.5f:0.25f;
        r.parameters.xpMultiplier=limit;
        assert(Inspect(r,true,true,true)==Result::Eligible);
        r.parameters.xpMultiplier=std::nextafter(limit,1.0f);
        assert(Inspect(r,true,true,true)==Result::Ineligible);
        r.parameters.xpMultiplier=std::nextafter(limit,0.0f);
        assert(Inspect(r,true,true,true)==Result::Eligible);
        for(float invalid : {-1.0f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()})
        {
            r.parameters.xpMultiplier=invalid;
            assert(Inspect(r,true,true,true)==Result::Hold);
        }
    }
    RuleSnapshot economy{SETTING_COST_OF_LIVING,1,{}};
    economy.parameters.costOfLiving=CostOfLiving::ApprovedPreset;
    assert(Inspect(economy,true,true,true)==Result::Eligible);
    for(std::size_t i=0;i<CostOfLiving::CategoryCount;++i)
    {
        economy.parameters.costOfLiving=CostOfLiving::ApprovedPreset;
        --economy.parameters.costOfLiving->quarters[i];
        assert(Inspect(economy,true,true,true)==Result::Ineligible);
        economy.parameters.costOfLiving=CostOfLiving::ApprovedPreset;
        ++economy.parameters.costOfLiving->quarters[i];
        assert(Inspect(economy,true,true,true)==Result::Eligible);
    }
    economy.parameters.costOfLiving.reset();
    assert(Inspect(economy,true,true,true)==Result::Hold);
    for(auto const& def:Rules)
    {
        RuleSnapshot r{def.slot,def.handlerVersion,{}};
        if(def.slot==SETTING_COST_OF_LIVING) r.parameters.costOfLiving=CostOfLiving::ApprovedPreset;
        if(def.slot==SETTING_SLOW_XP_GAIN || def.slot==SETTING_VERY_SLOW_XP_GAIN) r.parameters.xpMultiplier=0.25f;
        for(unsigned mask=0;mask<8;++mask)
        {
            auto expected=(mask&3)!=3?Result::Hold:(mask&4)?Result::Eligible:Result::Ineligible;
            assert(Inspect(r,mask&1,mask&2,mask&4)==expected);
        }
        ++r.handlerVersion;
        assert(Inspect(r,true,true,true)==Result::Hold);
    }
    assert(Inspect({HARDCORE_DEAD,1,{}},true,true,true)==Result::Hold);
}
