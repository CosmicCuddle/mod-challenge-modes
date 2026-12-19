// Core headers must precede IntegrationTestFixture, which imports testing::Field and Optional.
#include "ScriptMgr.h"
#include "ScriptDefines/PlayerScript.h"
#include "../../../../../modules/mod-challenge-modes/src/ChallengeRuleRegistry.h"
#include "IntegrationTestFixture.h"

void NaxxChallengeRegisterTestHooks();
bool NaxxChallengeSeedTestSnapshot(Player*, uint32 selected, uint32 failed, uint32 completed);

namespace
{
using NaxxChallenge::Bit;
class PersonalXPFixture : public PlayerScript
{
public:
    PersonalXPFixture() : PlayerScript("IndividualXP", { PLAYERHOOK_ON_GIVE_EXP }) {}
    void OnPlayerGiveXP(Player*, uint32& amount, Unit*, uint8) override { amount *= 10; }
};
class NaxxChallengeHookTest : public IntegrationTestFixture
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

TEST_F(NaxxChallengeHookTest, OrdinaryAndComposedExperience)
{
    auto* ordinary = CreateTestPlayer(1);
    auto* enrolled = CreateTestPlayer(2);
    new PersonalXPFixture();
    ASSERT_TRUE(NaxxChallengeSeedTestSnapshot(enrolled,
        Bit(SETTING_SLOW_XP_GAIN) | Bit(SETTING_QUEST_XP_ONLY), 0, 0));
    uint32 xp = 100;
    sScriptMgr->OnPlayerGiveXP(ordinary, xp, nullptr, XPSOURCE_QUEST);
    EXPECT_EQ(xp, 1000u);
    xp = 100;
    sScriptMgr->OnPlayerGiveXP(enrolled, xp, nullptr, XPSOURCE_QUEST);
    EXPECT_EQ(xp, 50u);
    xp = 100;
    sScriptMgr->OnPlayerGiveXP(enrolled, xp, nullptr, XPSOURCE_QUEST_DF);
    EXPECT_EQ(xp, 50u);
    xp = 100;
    sScriptMgr->OnPlayerGiveXP(enrolled, xp, nullptr, XPSOURCE_KILL);
    EXPECT_EQ(xp, 0u);
}

TEST_F(NaxxChallengeHookTest, FailedHardcorePreservesOtherActiveRules)
{
    auto* player = CreateTestPlayer(3);
    auto const hc = Bit(SETTING_HARDCORE);
    auto const slow = Bit(SETTING_SLOW_XP_GAIN);
    ASSERT_TRUE(NaxxChallengeSeedTestSnapshot(player, hc | slow, hc, 0));
    EXPECT_FALSE(sScriptMgr->OnPlayerCanResurrect(player));
    EXPECT_TRUE(player->IsAutomatedMaintenanceBlocked());
    uint32 xp = 100;
    sScriptMgr->OnPlayerGiveXP(player, xp, nullptr, XPSOURCE_QUEST);
    EXPECT_EQ(xp, 50u);
}

TEST_F(NaxxChallengeHookTest, HardcoreAndIronManVetoes)
{
    auto* player = CreateTestPlayer(4);
    EXPECT_TRUE(sScriptMgr->OnPlayerCanResurrect(player));
    EXPECT_FALSE(player->IsAutomatedMaintenanceBlocked());
    ASSERT_TRUE(NaxxChallengeSeedTestSnapshot(player, Bit(SETTING_HARDCORE), 0, 0));
    EXPECT_FALSE(sScriptMgr->OnPlayerCanResurrect(player));
    EXPECT_TRUE(player->IsAutomatedMaintenanceBlocked());
    ASSERT_TRUE(NaxxChallengeSeedTestSnapshot(player, Bit(SETTING_HARDCORE), 0, Bit(SETTING_HARDCORE)));
    EXPECT_TRUE(sScriptMgr->OnPlayerCanResurrect(player));
    EXPECT_FALSE(player->IsAutomatedMaintenanceBlocked());
    ASSERT_TRUE(NaxxChallengeSeedTestSnapshot(player, Bit(SETTING_IRON_MAN), 0, 0));
    EXPECT_FALSE(sScriptMgr->OnPlayerCanResurrect(player));
    EXPECT_FALSE(sScriptMgr->OnPlayerCanLearnTalent(player, nullptr, 0));
    uint32 points = 10;
    sScriptMgr->OnPlayerCalculateTalentsPoints(player, points);
    EXPECT_EQ(points, 0u);
}

TEST_F(NaxxChallengeHookTest, CompletedRulesDoNotRestrictOrdinaryXp)
{
    auto* player = CreateTestPlayer(5);
    auto const slow = Bit(SETTING_SLOW_XP_GAIN);
    ASSERT_TRUE(NaxxChallengeSeedTestSnapshot(player, slow, 0, slow));
    new PersonalXPFixture();
    uint32 xp = 100;
    sScriptMgr->OnPlayerGiveXP(player, xp, nullptr, XPSOURCE_QUEST);
    EXPECT_EQ(xp, 1000u);
    EXPECT_FALSE(player->IsAutomatedMaintenanceBlocked());
}
}
