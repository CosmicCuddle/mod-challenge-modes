#include "ChallengeLevelLifecycleObservation.h"
#include "ChallengeNaturalLevelEvidence.h"
#include "ChallengeCandidateAchievementCatalogue.h"
#include <cassert>
#include <limits>
#include <cmath>
using namespace NaxxChallenge;
using namespace NaxxChallenge::AchievementDifficulty;
int main()
{
    // Exact 52 provisional achievements only, not intervening or adjacent IDs.
    unsigned dedicated=0;
    for (std::uint32_t id=6299;id<=6364;++id)
    {
        bool const expected=(id>=6300 && id<=6302) ||
            (id>=6310 && id<=6334) || (id>=6340 && id<=6363);
        assert(CandidateAchievementCatalogue::IsDedicatedCandidateId(id)==expected);
        dedicated+=expected;
    }
    assert(dedicated==52);
    {
        using namespace CandidateAchievementCatalogue;
        auto rule=RuleSnapshot{SETTING_HARDCORE,FindRule(SETTING_HARDCORE)->handlerVersion,{}};
        rule.parameters.achievements[60]=17;
        rule.parameters.titles[60]=17;
        rule.parameters.items[60]=6300;
        rule.parameters.talents[60]=178;
        auto snapshot=RunSnapshot::Create({rule}); assert(snapshot);
        assert(!HasGenericRewardCollision(*snapshot));
        for (std::uint32_t id=6299;id<=6364;++id)
        {
            rule.parameters.achievements[60]=id;
            auto s=RunSnapshot::Create({rule}); assert(s);
            assert(HasGenericRewardCollision(*s)==IsDedicatedCandidateId(id));
            assert(ConfiguredDedicatedCollision("Hardcore.AchievementReward",id)==IsDedicatedCandidateId(id));
            assert(!ConfiguredDedicatedCollision("Hardcore.ItemRewards",id));
            assert(!ConfiguredDedicatedCollision("Hardcore.TalentRewards",id));
        }
        rule.parameters.achievements[60]=17;
        for (std::uint32_t id=177;id<=181;++id)
        {
            rule.parameters.titles[60]=id;
            auto s=RunSnapshot::Create({rule}); assert(s);
            assert(HasGenericRewardCollision(*s)==MilestoneRewards::IsDedicatedCandidateTitle(id));
            assert(ConfiguredDedicatedCollision("Hardcore.TitleRewards",id)==MilestoneRewards::IsDedicatedCandidateTitle(id));
            assert(!ConfiguredDedicatedCollision("Hardcore.AchievementReward",id));
        }
        rule.parameters.titles[60]=17;
        auto other=RuleSnapshot{SETTING_SLOW_XP_GAIN,FindRule(SETTING_SLOW_XP_GAIN)->handlerVersion,{}};
        other.parameters.achievements[70]=6350;
        auto mixed=RunSnapshot::Create({rule,other}); assert(mixed);
        assert(HasGenericRewardCollision(*mixed));
    }
    assert(!CandidateAchievementCatalogue::IsDedicatedCandidateId(0));
    assert(!CandidateAchievementCatalogue::IsDedicatedCandidateId(std::numeric_limits<std::uint32_t>::max()));
    for (std::uint32_t id=177;id<=181;++id)
        assert(MilestoneRewards::IsDedicatedCandidateTitle(id)==(id>=178 && id<=180));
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
    for (unsigned level : {60u,70u,80u})
        for (unsigned cap : {0u,59u,60u,69u,70u,79u,80u,81u})
            for (unsigned mask=0;mask<4;++mask)
            {
                RuleSnapshot r{SETTING_SLOW_XP_GAIN,1,{}};
                r.parameters.disableLevel=cap;
                auto expected=cap && cap<level?Result::Ineligible:
                    mask==3?Result::Eligible:Result::Hold;
                assert(InspectMilestoneBoundary(r,level,mask&1,mask&2)==expected);
            }
    assert(InspectMilestoneBoundary({SETTING_SLOW_XP_GAIN,1,{}},59,true,true)==Result::Ineligible);
    for (auto const& def:Rules)
    {
        RuleSnapshot r{def.slot,def.handlerVersion,{}};
        if(def.slot==SETTING_COST_OF_LIVING) r.parameters.costOfLiving=CostOfLiving::ApprovedPreset;
        if(def.slot==SETTING_SLOW_XP_GAIN || def.slot==SETTING_VERY_SLOW_XP_GAIN) r.parameters.xpMultiplier=0.25f;
        for(unsigned mask=0;mask<256;++mask)
        {
            auto bit=[mask](unsigned i){return (mask&(1u<<i))!=0;};
            auto expected=mask==255?Result::Eligible:mask==251?Result::Ineligible:Result::Hold;
            assert(InspectMilestone(r,60,bit(0),bit(1),bit(2),bit(3),bit(4),bit(5),bit(6),bit(7))==expected);
        }
    }
    using CandidateAchievementCatalogue::ScreeningId;
    constexpr std::array<unsigned,9> expected{6300,6340,6343,6346,6349,6352,6355,6358,6361};
    for(std::size_t i=0;i<Rules.size();++i)
        for(unsigned level=1;level<=80;++level)
        {
            auto id=ScreeningId(Rules[i].slot,level);
            if(level==60 || level==70 || level==80)
                assert(id==expected[i]+(level-60)/10);
            else assert(!id);
        }
    assert(!ScreeningId(HARDCORE_DEAD,80));
    using namespace CandidateAchievementCatalogue;
    for(auto const& raid:RaidCandidates)
    {
        assert(RaidScreeningId(raid.key,raid.expansion,raid.map)==raid.id);
        assert(!RaidScreeningId(raid.key,raid.expansion,0));
        assert(!RaidScreeningId(raid.key,raid.expansion,raid.map+1));
        for(unsigned expansion=0;expansion<3;++expansion)
            if(expansion!=raid.expansion) assert(!RaidScreeningId(raid.key,expansion,raid.map));
        assert(!RaidScreeningId(raid.key,3,raid.map));
    }
    assert(!RaidScreeningId("unknown",0,409));
    assert(!RaidScreeningId("",0,409));
    for(auto const& def:Rules)
    {
        RuleSnapshot rule{def.slot,def.handlerVersion,{}};
        if(def.slot==SETTING_COST_OF_LIVING) rule.parameters.costOfLiving=CostOfLiving::ApprovedPreset;
        if(def.slot==SETTING_SLOW_XP_GAIN || def.slot==SETTING_VERY_SLOW_XP_GAIN) rule.parameters.xpMultiplier=.25f;
        for(unsigned level:{60u,70u,80u})
            for(unsigned mask=0;mask<512;++mask)
            {
                auto id=InspectLevelCandidate(rule,level,mask&1,mask&2,mask&4,mask&8,
                    mask&16,mask&32,mask&64,mask&128,mask&256);
                if(mask==511) assert(id==ScreeningId(def.slot,level) && id);
                else assert(!id);
            }
    }
    using namespace NaxxChallenge::NaturalLevelEvidence;
    for(unsigned level:{60u,70u,80u})
    {
        Transition t{42,level-1,level,level,level,1,1,2,2,Origin::ReviewedXP,true,true,true,true};
        assert(NaxxChallenge::NaturalLevelEvidence::Inspect(t)==Status::Candidate);
        auto b=t;b.origin=Origin::Administrative;assert(NaxxChallenge::NaturalLevelEvidence::Inspect(b)==Status::NotEligible);
        b=t;b.origin=Origin::Restoration;assert(NaxxChallenge::NaturalLevelEvidence::Inspect(b)==Status::NotEligible);
        b=t;b.origin=Origin::Unknown;assert(NaxxChallenge::NaturalLevelEvidence::Inspect(b)==Status::Hold);
        b=t;b.accepted=false;b.observedLevel=b.oldLevel;assert(NaxxChallenge::NaturalLevelEvidence::Inspect(b)==Status::NotEligible);
        b=t;b.observedOwnerEpoch++;assert(NaxxChallenge::NaturalLevelEvidence::Inspect(b)==Status::Hold);
        b=t;b.observedEvent++;assert(NaxxChallenge::NaturalLevelEvidence::Inspect(b)==Status::Hold);
        b=t;b.effectiveCap--;assert(NaxxChallenge::NaturalLevelEvidence::Inspect(b)==Status::Hold);
        b=t;b.observedLevel++;assert(NaxxChallenge::NaturalLevelEvidence::Inspect(b)==Status::Hold);
        b=t;b.requestedLevel++;assert(NaxxChallenge::NaturalLevelEvidence::Inspect(b)==Status::Invalid);
        for(unsigned mask=0;mask<8;++mask)
        {
            b=t;b.provenanceVerified=mask&1;b.orderingVerified=mask&2;b.uninterrupted=mask&4;
            assert(NaxxChallenge::NaturalLevelEvidence::Inspect(b)==(mask==7?Status::Candidate:Status::Hold));
        }
    }
    for(auto const& def:Rules)
    {
        RuleSnapshot rule{def.slot,def.handlerVersion,{}};
        if(def.slot==SETTING_COST_OF_LIVING) rule.parameters.costOfLiving=CostOfLiving::ApprovedPreset;
        if(def.slot==SETTING_SLOW_XP_GAIN || def.slot==SETTING_VERY_SLOW_XP_GAIN) rule.parameters.xpMultiplier=.25f;
        for(unsigned level:{60u,70u,80u})
        {
            Transition t{42,level-1,level,level,level,1,1,2,2,Origin::ReviewedXP,true,true,true,true};
            auto select=[&](Transition const& e,unsigned guid=42,unsigned epoch=1,bool binding=true,bool permission=true)
            {return InspectObservedLevelCandidate(rule,e,guid,epoch,true,true,true,true,binding,permission,true,true);};
            assert(select(t)==ScreeningId(def.slot,level) && select(t));
            assert(!select(t,43));assert(!select(t,42,2));assert(!select(t,42,1,false));assert(!select(t,42,1,true,false));
            auto b=t;b.origin=Origin::Administrative;assert(!select(b));
            b=t;b.observedEvent++;assert(!select(b));
            b=t;b.effectiveCap--;assert(!select(b));
            b=t;b.accepted=false;assert(!select(b));
        }
    }

    {
        namespace L=LevelLifecycleObservation;
        RuleSnapshot slow{SETTING_SLOW_XP_GAIN,FindRule(SETTING_SLOW_XP_GAIN)->handlerVersion,{}};
        slow.parameters.xpMultiplier=.5f; slow.parameters.disableLevel=60;
        auto snapshot=RunSnapshot::Create({slow}); assert(snapshot);
        L::Lifecycle before{},after{};
        std::size_t index=0;
        while(Rules[index].slot!=slow.slot) ++index;
        before[index]={L::State::Active,0,0};
        after=before;after[index]={L::State::Completed,2,0};
        L::Step start{1,42,1,59,60,59,60,123,false,true};
        auto end=start;end.observed=60;
        L::Trace trace;
        assert(trace.Begin(start,1,*snapshot,before));
        auto match=trace.Finish(end,1,1,*snapshot,after);
        assert(match && match->completedAtBoundary==Bit(slow.slot) && match->activeBefore==Bit(slow.slot));
        auto retained=trace.Retained(end,1,*snapshot,after);
        assert(retained && retained->completedAtBoundary==Bit(slow.slot));
        assert(!trace.Retained(end,1,*snapshot,after));
        assert(!trace.Finish(end,1,1,*snapshot,after));
        start.attempt=2;assert(!trace.Begin(start,1,*snapshot,before));
        L::Trace nested;assert(nested.Begin(start,1,*snapshot,before));
        assert(!nested.Begin(start,1,*snapshot,before));
        end.attempt=2;assert(!nested.Finish(end,1,1,*snapshot,after));
        L::Trace veto;assert(veto.Begin(start,1,*snapshot,before));
        assert(!veto.Finish(start,2,1,*snapshot,before));
        start.attempt=3;assert(veto.Begin(start,1,*snapshot,before));
        end.attempt=3;assert(veto.Finish(end,1,1,*snapshot,before));
        L::Trace changed;assert(changed.Begin(start,1,*snapshot,before));
        slow.parameters.xpMultiplier=.25f;
        auto different=RunSnapshot::Create({slow});assert(different);
        assert(!changed.Finish(end,1,1,*different,after));
        L::Trace failed;assert(failed.Begin(start,1,*snapshot,before));
        after[index]={L::State::Failed,2,60};
        assert(!failed.Finish(end,1,1,*snapshot,after));
        L::Trace wrong;assert(wrong.Begin(start,1,*snapshot,before));
        end.quest++;assert(!wrong.Finish(end,1,1,*snapshot,before));
        --end.quest;
        L::Trace reversed;assert(reversed.Begin(start,1,*snapshot,before));
        assert(reversed.Finish(end,1,1,*snapshot,before));
        auto returned=end;returned.observed=59;
        assert(!reversed.Retained(returned,1,*snapshot,before));
        L::Trace changedAtReturn;assert(changedAtReturn.Begin(start,1,*snapshot,before));
        assert(changedAtReturn.Finish(end,1,1,*snapshot,before));
        assert(!changedAtReturn.Retained(end,1,*different,before));
        L::Trace failedAtReturn;assert(failedAtReturn.Begin(start,1,*snapshot,before));
        assert(failedAtReturn.Finish(end,1,1,*snapshot,before));
        assert(!failedAtReturn.Retained(end,1,*snapshot,after));
        L::Trace noStep;assert(noStep.Begin(start,1,*snapshot,before));
        assert(!noStep.Finish(start,2,1,*snapshot,before));
        assert(!noStep.Retained(end,1,*snapshot,before));
    }
}
