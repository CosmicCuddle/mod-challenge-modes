// Isolated unit_tests only. No synthetic reward or production registration.
// Core headers precede IntegrationTestFixture to avoid gMock name collisions.
#include "ScriptMgr.h"
#include "ScriptDefines/PlayerScript.h"
#include "Player.h"
#include "ReputationMgr.h"
#include "../../../../../modules/mod-challenge-modes/src/ChallengeUnbrokenSoulPolicy.h"
#include "IntegrationTestFixture.h"
#include <vector>

void NaxxChallengeRegisterTestHooks();

namespace
{
namespace B = NaxxChallenge::UnbrokenSoul;

class BoonObservationProbe final : public PlayerScript
{
public:
    BoonObservationProbe() : PlayerScript("BoonObservationProbe",
        {PLAYERHOOK_OBSERVED_XP_LEVEL_STEP, PLAYERHOOK_OBSERVED_DURABILITY_LOSS,
            PLAYERHOOK_OBSERVED_PRIMARY_REPUTATION, PLAYERHOOK_OBSERVED_XP_LEVEL_ATTEMPT}) {}

    Player const* observed = nullptr;
    uint32 xpCalls = 0, lossCalls = 0, repCalls = 0;
    uint32 source = 0, oldLevel = 0, newLevel = 0, cap = 0, required = 0;
    uint64 available = 0;
    struct AttemptObservation
    {
        Player const* player;
        uint64 attempt;
        uint32 source, oldLevel, requestedLevel, observedLevel, cap, phase, questId;
        bool selfIssued;
    };
    std::vector<AttemptObservation> attempts;
    double loss = 0;
    bool inventory = false;
    ReputationRewardContext rep{};
    uint32 faction = 0;
    bool incremental = false;
    float amount = 0;

    void OnPlayerObservedXPLevelStep(Player const* player, uint8 kind, uint8 oldValue,
        uint8 newValue, uint32 capValue, uint32 requiredXP, uint64 availableXP) override
    {
        ++xpCalls; observed=player; source=kind; oldLevel=oldValue; newLevel=newValue;
        cap=capValue; required=requiredXP; available=availableXP;
    }
    void OnPlayerObservedXPLevelAttempt(Player const* player, uint64 attempt, uint8 kind,
        uint8 oldValue, uint32 requested, uint8 observedValue, uint32 capValue,
        uint8 phase, uint32 questId, bool selfIssued) override
    {
        attempts.push_back({player,attempt,kind,oldValue,requested,observedValue,capValue,phase,questId,selfIssued});
    }
    void OnPlayerObservedDurabilityLoss(Player const* player, uint8 kind,
        double value, bool includeInventory) override
    {
        ++lossCalls; observed=player; source=kind; loss=value; inventory=includeInventory;
    }
    void OnPlayerObservedPrimaryReputation(Player const* player, ReputationRewardContext const& context,
        uint32 destination, bool isIncremental, float value) override
    {
        ++repCalls; observed=player; rep=context; faction=destination; incremental=isIncremental; amount=value;
    }
};

class MilestoneVetoProbe final : public PlayerScript
{
public:
    MilestoneVetoProbe() : PlayerScript("MilestoneVetoProbe", {PLAYERHOOK_ON_CAN_GIVE_LEVEL}) {}
    uint32 calls=0;
    bool OnPlayerCanGiveLevel(Player*, uint8) override { ++calls; return false; }
};

class NaxxChallengeBoonHookTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        NaxxChallengeRegisterTestHooks();
    }
    void TearDown() override
    {
        ScriptRegistry<PlayerScript>::Unload();
        IntegrationTestFixture::TearDown();
    }
};

TEST_F(NaxxChallengeBoonHookTest, XPObservationDispatchDoesNotChangeLevel)
{
    auto* player=CreateTestPlayer(1);
    auto* probe=new BoonObservationProbe();
    auto const initial=player->GetLevel();
    // Exercise actual dispatcher, not a real GiveXP event or entitlement.
    sScriptMgr->OnPlayerObservedXPLevelStep(player,XPSOURCE_QUEST,59,60,60,1000,1500);
    EXPECT_EQ(probe->xpCalls,1u);
    EXPECT_EQ(probe->observed,player);
    EXPECT_EQ(probe->source,static_cast<uint32>(XPSOURCE_QUEST));
    EXPECT_EQ(probe->oldLevel,59u);
    EXPECT_EQ(probe->newLevel,60u);
    EXPECT_EQ(probe->cap,60u);
    EXPECT_EQ(probe->required,1000u);
    EXPECT_EQ(probe->available,1500u);
    EXPECT_EQ(player->GetLevel(),initial);
}

TEST_F(NaxxChallengeBoonHookTest, NativeZeroDurabilityLossWrappersPreserveSource)
{
    auto* player=CreateTestPlayer(2);
    auto* probe=new BoonObservationProbe();
    // Invoke actual native wrappers with zero loss: no equipment change.
    player->DurabilityLossAll(0.0,false);
    EXPECT_EQ(probe->lossCalls,1u);
    EXPECT_EQ(probe->observed,player);
    EXPECT_EQ(probe->source,0u);
    EXPECT_DOUBLE_EQ(probe->loss,0.0);
    EXPECT_FALSE(probe->inventory);
    player->DurabilityLossAllWithSource(0.0,true,3);
    EXPECT_EQ(probe->lossCalls,2u);
    EXPECT_EQ(probe->source,3u);
    EXPECT_TRUE(probe->inventory);
}

TEST_F(NaxxChallengeBoonHookTest, ReputationObservationCarriesContextWithoutMutatingAmount)
{
    auto* player=CreateTestPlayer(3);
    auto* probe=new BoonObservationProbe();
    ReputationRewardContext context{ReputationRewardKind::Quest,123,72,true};
    float amount=100.0f;
    // Actual dispatcher only, not a real faction reward or IP evaluation.
    sScriptMgr->OnPlayerObservedPrimaryReputation(player,context,72,true,amount);
    EXPECT_EQ(probe->repCalls,1u);
    EXPECT_EQ(probe->observed,player);
    EXPECT_EQ(probe->rep.Kind,ReputationRewardKind::Quest);
    EXPECT_EQ(probe->rep.SourceId,123u);
    EXPECT_EQ(probe->rep.OriginalFaction,72u);
    EXPECT_TRUE(probe->rep.GreyQuest);
    EXPECT_EQ(probe->faction,72u);
    EXPECT_TRUE(probe->incremental);
    EXPECT_FLOAT_EQ(probe->amount,100.0f);
    EXPECT_FLOAT_EQ(amount,100.0f);
}

TEST_F(NaxxChallengeBoonHookTest, OrdinaryRepairDispatchRemainsNeutral)
{
    auto* player=CreateTestPlayer(4);
    uint32 copper=100;
    EXPECT_TRUE(sScriptMgr->OnPlayerFinalRepairPrice(player,nullptr,false,copper));
    EXPECT_EQ(copper,100u);
    EXPECT_TRUE(sScriptMgr->OnPlayerCanUseRepairFunding(player,true));
    EXPECT_TRUE(sScriptMgr->OnPlayerFinalRepairPrice(player,nullptr,true,copper));
    EXPECT_EQ(copper,100u);
}

#if defined(NAXX_CHALLENGE_LEVEL_OBSERVATION) && NAXX_CHALLENGE_LEVEL_OBSERVATION == 1
TEST_F(NaxxChallengeBoonHookTest, NativeVetoedMilestoneCarriesPairedQuestContext)
{
    auto* player=CreateTestPlayer(5);
    auto* probe=new BoonObservationProbe();
    auto* veto=new MilestoneVetoProbe();
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(60));
    // Seed only fixture fields; the level veto prevents native level writes,
    // level-data lookup, mail rewards and ordinary level-change callbacks.
    player->SetUInt32Value(UNIT_FIELD_LEVEL,59);
    player->SetUInt32Value(PLAYER_XP,900);
    player->SetUInt32Value(PLAYER_NEXT_LEVEL_XP,1000);
    ASSERT_TRUE(player->IsAlive());
    // Actual GiveXP loop, not a manual observer call.
    player->GiveXPWithSource(100,nullptr,1.0f,false,XPSOURCE_QUEST,12345,true);
    ASSERT_EQ(veto->calls,1u);
    ASSERT_EQ(probe->attempts.size(),2u);
    auto const& before=probe->attempts[0];
    auto const& after=probe->attempts[1];
    EXPECT_NE(before.attempt,0u);
    EXPECT_EQ(before.attempt,after.attempt);
    EXPECT_EQ(before.phase,0u);
    EXPECT_EQ(after.phase,2u);
    for(auto const& entry:probe->attempts)
    {
        EXPECT_EQ(entry.player,player);
        EXPECT_EQ(entry.source,static_cast<uint32>(XPSOURCE_QUEST));
        EXPECT_EQ(entry.oldLevel,59u);
        EXPECT_EQ(entry.requestedLevel,60u);
        EXPECT_EQ(entry.observedLevel,59u);
        EXPECT_EQ(entry.cap,60u);
        EXPECT_EQ(entry.questId,12345u);
        EXPECT_TRUE(entry.selfIssued);
    }
    EXPECT_EQ(probe->xpCalls,0u);
    EXPECT_EQ(player->GetLevel(),59u);
    EXPECT_EQ(player->GetUInt32Value(PLAYER_XP),999u);
    // Generic GiveLevel invokes the same veto but never emits XP evidence.
    player->GiveLevel(60);
    EXPECT_EQ(veto->calls,2u);
    EXPECT_EQ(probe->attempts.size(),2u);
    EXPECT_EQ(probe->xpCalls,0u);
    EXPECT_EQ(player->GetLevel(),59u);
}

TEST_F(NaxxChallengeBoonHookTest, NativeZeroXpAndCapDoNotEmitMilestoneAttempt)
{
    auto* player=CreateTestPlayer(6);
    auto* probe=new BoonObservationProbe();
    auto* veto=new MilestoneVetoProbe();
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(59));
    player->SetUInt32Value(UNIT_FIELD_LEVEL,59);
    player->SetUInt32Value(PLAYER_XP,900);
    player->SetUInt32Value(PLAYER_NEXT_LEVEL_XP,1000);
    ASSERT_TRUE(player->IsAlive());
    player->GiveXPWithSource(0,nullptr,1.0f,false,XPSOURCE_QUEST,12345,false);
    player->GiveXPWithSource(100,nullptr,1.0f,false,XPSOURCE_QUEST,12345,false);
    EXPECT_EQ(veto->calls,0u);
    EXPECT_TRUE(probe->attempts.empty());
    EXPECT_EQ(probe->xpCalls,0u);
    EXPECT_EQ(player->GetLevel(),59u);
    EXPECT_EQ(player->GetUInt32Value(PLAYER_XP),900u);
}
#endif
}
