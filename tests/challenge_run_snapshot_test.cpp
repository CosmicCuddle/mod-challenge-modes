#include "ChallengeRunSnapshot.h"
#include "ChallengeStoredRun.h"
#include "ChallengeRewardOperationPlan.h"
#include "ChallengeXPPolicy.h"
#include <limits>
#include <iostream>

using namespace NaxxChallenge;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "FAIL line " << __LINE__ << ": " << #expr << '\n'; return 1; } } while (false)

int main()
{
    // Existing slots and all pairwise compatibility checks.
    for (auto const& a : Rules)
        for (auto const& b : Rules)
        {
            auto expected = a.slot == b.slot ? AddResult::Duplicate :
                ((a.conflicts & Bit(b.slot)) ? AddResult::Conflict : AddResult::Allowed);
            CHECK(CanAdd(Bit(a.slot), b.slot) == expected);
        }

    // Exhaustive combinations of nine selectable rules, including the reserved death-marker gap.
    for (RuleMask mask = 0; mask <= KnownRulesMask(); ++mask)
    {
        std::vector<RuleSnapshot> entries;
        bool expected = mask != 0 && !(mask & ~KnownRulesMask());
        for (auto const& rule : Rules)
            if (mask & Bit(rule.slot))
            {
                RuleParameters parameters;
                if (rule.slot == SETTING_COST_OF_LIVING)
                    parameters.costOfLiving.emplace();
                entries.push_back({rule.slot, rule.handlerVersion, parameters});
                if (rule.conflicts & mask)
                    expected = false;
            }
        CHECK(ValidSelection(mask) == expected);
        // A list of known entries cannot represent the reserved mask bit.
        // Test raw invalid masks above, and construction only for representable masks.
        if (!(mask & ~KnownRulesMask()))
            CHECK(RunSnapshot::Create(entries).has_value() == expected);
    }
    CHECK(!ValidSelection(1u << 8));
    CHECK(!ValidSelection(Bit(SETTING_SLOW_XP_GAIN) | (1u << 31)));

    RuleParameters parameters;
    parameters.xpMultiplier = 0.5f;
    parameters.disableLevel = 60;
    parameters.itemRewardAmount = 2;
    parameters.items.emplace(60, 1234);
    RuleSnapshot slow{SETTING_SLOW_XP_GAIN, 1, parameters};
    RuleSnapshot hardcore{SETTING_HARDCORE, 1, {}};
    auto snapshot = RunSnapshot::Create({slow, hardcore});
    CHECK(snapshot.has_value());
    CHECK(snapshot->Entries().size() == 2);
    CHECK(snapshot->Entries()[0].slot == SETTING_HARDCORE);
    CHECK(snapshot->Selected() == (Bit(SETTING_HARDCORE) | Bit(SETTING_SLOW_XP_GAIN)));
    slow.parameters.xpMultiplier = 2.0f;
    slow.parameters.disableLevel = 70;
    slow.parameters.items[60] = 5678;
    auto const* captured = snapshot->Find(SETTING_SLOW_XP_GAIN);
    CHECK(captured && captured->parameters.xpMultiplier == 0.5f);
    CHECK(captured->parameters.disableLevel == 60);
    CHECK(captured->parameters.items.at(60) == 1234);
    CHECK(captured->parameters.itemRewardAmount == 2);
    CHECK(snapshot->Find(SETTING_IRON_MAN) == nullptr);

    CHECK(!RunSnapshot::Create({}));
    CHECK(!RunSnapshot::Create({hardcore, hardcore}));
    CHECK(!RunSnapshot::Create({hardcore, {SETTING_SEMI_HARDCORE, 1, {}}}));
    CHECK(!RunSnapshot::Create({slow, {SETTING_VERY_SLOW_XP_GAIN, 1, {}}}));
    CHECK(!RunSnapshot::Create({{SETTING_SELF_CRAFTED, 1, {}}, {SETTING_IRON_MAN, 1, {}}}));
    CHECK(!RunSnapshot::Create({{HARDCORE_DEAD, 1, {}}}));
    CHECK(!RunSnapshot::Create({{SETTING_HARDCORE, 999, {}}}));
    slow.parameters.xpMultiplier = -1;
    CHECK(!RunSnapshot::Create({slow}));
    slow.parameters.xpMultiplier = std::numeric_limits<float>::infinity();
    CHECK(!RunSnapshot::Create({slow}));
    slow.parameters.xpMultiplier = std::numeric_limits<float>::quiet_NaN();
    CHECK(!RunSnapshot::Create({slow}));
    RuleParameters half; half.xpMultiplier = 0.5f;
    RuleParameters quarter; quarter.xpMultiplier = 0.25f;
    auto composed = RunSnapshot::Create({{SETTING_SLOW_XP_GAIN, 1, half}, {SETTING_QUEST_XP_ONLY, 1, {}}});
    CHECK(composed);
    auto mask = composed->Selected();
    CHECK(GuardPersonalXP(mask, "IndividualXP", 100, 1000) == 100);
    CHECK(GuardPersonalXP(mask, "IndividualXP", 100, 40) == 40);
    CHECK(GuardPersonalXP(mask, "IndividualXP", 0, 1000) == 0);
    CHECK(GuardPersonalXP(mask, "spp_dynamic_xp_rate", 100, 300) == 300);
    CHECK(GuardPersonalXP(mask, "AutoBalance_PlayerScript", 300, 450) == 450);
    CHECK(GuardPersonalXP(0, "IndividualXP", 100, 1000) == 1000);
    // Dynamic x3, AutoBalance x1.5, personal x10 (clamped) then Slow x0.5.
    auto ordinary = GuardPersonalXP(mask, "IndividualXP", 450, 4500);
    CHECK(FinalChallengeXP(*composed, mask, ordinary, true) == 225);
    // Same result if the personal modifier runs before the server modifiers.
    ordinary = GuardPersonalXP(mask, "IndividualXP", 100, 1000) * 3 * 3 / 2;
    CHECK(FinalChallengeXP(*composed, mask, ordinary, true) == 225);
    CHECK(FinalChallengeXP(*composed, mask, 40, true) == 20);
    CHECK(FinalChallengeXP(*composed, mask, 0, true) == 0);
    CHECK(FinalChallengeXP(*composed, mask, 1000, false) == 0);
    CHECK(FinalChallengeXP(*composed, Bit(SETTING_SLOW_XP_GAIN), 100, false) == 50);
    CHECK(FinalChallengeXP(*composed, 0, 1000, true) == 1000);
    auto verySlow = RunSnapshot::Create({{SETTING_VERY_SLOW_XP_GAIN, 1, quarter}});
    CHECK(verySlow && FinalChallengeXP(*verySlow, verySlow->Selected(), 100, true) == 25);
    RuleParameters bonus; bonus.xpMultiplier = 2.0f;
    auto bonusCombo = RunSnapshot::Create({{SETTING_SLOW_XP_GAIN, 1, half}, {SETTING_HARDCORE, 1, bonus}});
    CHECK(bonusCombo && FinalChallengeXP(*bonusCombo, bonusCombo->Selected(), 100, true) == 50);
    auto bonusOnly = RunSnapshot::Create({{SETTING_HARDCORE, 1, bonus}});
    CHECK(bonusOnly && FinalChallengeXP(*bonusOnly, bonusOnly->Selected(), 100, true) == 200);
    CHECK(FinalChallengeXP(*bonusOnly, bonusOnly->Selected(), std::numeric_limits<std::uint32_t>::max(), true) == std::numeric_limits<std::uint32_t>::max());
    // Old snapshots keep their on-disk version; new immutable profiles cannot
    // appear on an unrelated rule or be inferred from current configuration.
    CHECK(snapshot->SchemaVersion() == RunSnapshot::LegacySchemaVersion);
    RuleParameters pricing;
    pricing.costOfLiving.emplace();
    pricing.costOfLiving->quarters = {10,10,12,8,6,8,8};
    auto priced = RunSnapshot::Create({{SETTING_COST_OF_LIVING,1,pricing}, hardcore});
    CHECK(priced && priced->SchemaVersion() == RunSnapshot::PricingSchemaVersion);
    pricing.costOfLiving->quarters[0] = 4;
    CHECK(priced->Find(SETTING_COST_OF_LIVING)->parameters.costOfLiving->quarters[0] == 10);
    CHECK(!RunSnapshot::Create({{SETTING_COST_OF_LIVING,1,{}}}));
    CHECK(!RunSnapshot::Create({{SETTING_HARDCORE,1,pricing}}));
    CHECK(!RunSnapshot::Create({{SETTING_COST_OF_LIVING,1,pricing},{SETTING_COST_OF_LIVING,1,pricing}}));
    pricing.costOfLiving->quarters[1] = 21;
    CHECK(!RunSnapshot::Create({{SETTING_COST_OF_LIVING,1,pricing}}));
    pricing.costOfLiving->quarters[1] = 10;
    pricing.talents.emplace(10,1);
    CHECK(!RunSnapshot::Create({{SETTING_COST_OF_LIVING,1,pricing}}));
    RuleParameters versioned;
    versioned.costOfLiving = CostOfLiving::ApprovedPreset;
    versioned.costOfLiving->classificationRevision = 1;
    versioned.costOfLiving->overrides = {{CostOfLiving::OfferKind::Vendor, 123, 456,
        CostOfLiving::Category::Mount, "Reviewed custom mount"}};
    auto frozen = RunSnapshot::Create({{SETTING_COST_OF_LIVING,1,versioned}, hardcore});
    CHECK(frozen && frozen->SchemaVersion() == RunSnapshot::OverrideSchemaVersion);
    versioned.costOfLiving->classificationRevision = 2;
    versioned.costOfLiving->overrides[0].category = CostOfLiving::Category::Vendor;
    CHECK(frozen->Find(SETTING_COST_OF_LIVING)->parameters.costOfLiving->classificationRevision == 1);
    CHECK(frozen->Find(SETTING_COST_OF_LIVING)->parameters.costOfLiving->FindOverride(CostOfLiving::OfferKind::Vendor, 123, 456) == CostOfLiving::Category::Mount);
    CHECK(priced->SchemaVersion() == RunSnapshot::PricingSchemaVersion);
    versioned.costOfLiving->classificationRevision = 0;
    CHECK(!RunSnapshot::Create({{SETTING_COST_OF_LIVING,1,versioned}}));
    // Recovery preview must not confirm the same rule mask with changed
    // frozen rewards, parameters or unrelated selection. Pricing remains
    // intentionally outside the isolated preview's supported scope.
    auto original = RunSnapshot::Create({{SETTING_SLOW_XP_GAIN,1,parameters}, hardcore});
    CHECK(original && SameRecoveryPreviewSnapshot(*snapshot,*original));
    auto compare = [&](RuleParameters p)
    {
        auto changed = RunSnapshot::Create({{SETTING_SLOW_XP_GAIN,1,p}, hardcore});
        return changed && SameRecoveryPreviewSnapshot(*snapshot,*changed);
    };
    auto modified = parameters; modified.xpMultiplier = 0.25f;
    CHECK(!compare(modified));
    modified = parameters; modified.disableLevel = 70;
    CHECK(!compare(modified));
    modified = parameters; modified.itemRewardAmount = 3;
    CHECK(!compare(modified));
    modified = parameters; modified.items[60] = 5678;
    CHECK(!compare(modified));
    modified = parameters; modified.titles[60] = 123;
    CHECK(!compare(modified));
    modified = parameters; modified.talents[60] = 1;
    CHECK(!compare(modified));
    modified = parameters; modified.achievements[60] = 456;
    CHECK(!compare(modified));
    CHECK(!SameRecoveryPreviewSnapshot(*snapshot,*bonusOnly));
    CHECK(!SameRecoveryPreviewSnapshot(*priced,*priced));
    RuleParameters positiveZero; positiveZero.xpMultiplier=0.0f;
    RuleParameters negativeZero; negativeZero.xpMultiplier=-0.0f;
    auto pos=RunSnapshot::Create({{SETTING_HARDCORE,1,positiveZero}});
    auto neg=RunSnapshot::Create({{SETTING_HARDCORE,1,negativeZero}});
    CHECK(pos && neg && !SameRecoveryPreviewSnapshot(*pos,*neg));
    // Initial domain readback: exact original snapshot and untouched
    // lifecycle required, even when all selected rule bits still match.
    StoredRun initial{*snapshot,100,{{SETTING_HARDCORE,{RuleStatus::Active,0}},
        {SETTING_SLOW_XP_GAIN,{RuleStatus::Active,0}}}};
    LoadResult loaded{LoadState::Loaded,initial};
    CHECK(MatchesInitialStoredRun(*snapshot,100,loaded));
    CHECK(!MatchesInitialStoredRun(*snapshot,0,loaded));
    CHECK(!MatchesInitialStoredRun(*snapshot,101,loaded));
    for(auto state:{LoadState::Unavailable,LoadState::Absent,LoadState::Invalid})
        CHECK(!MatchesInitialStoredRun(*snapshot,100,{state,initial}));
    CHECK(!MatchesInitialStoredRun(*snapshot,100,{LoadState::Loaded,{}}));
    auto altered=initial;
    altered.activatedAt=101;
    CHECK(!MatchesInitialStoredRun(*snapshot,100,{LoadState::Loaded,altered}));
    for(auto status:{RuleStatus::Completed,RuleStatus::Failed})
    {
        altered=initial;
        altered.lifecycle.at(SETTING_HARDCORE).status=status;
        CHECK(!MatchesInitialStoredRun(*snapshot,100,{LoadState::Loaded,altered}));
    }
    altered=initial;altered.lifecycle.at(SETTING_HARDCORE).endedAt=100;
    CHECK(!MatchesInitialStoredRun(*snapshot,100,{LoadState::Loaded,altered}));
    altered=initial;altered.lifecycle.at(SETTING_HARDCORE).deathLevel=11;
    CHECK(!MatchesInitialStoredRun(*snapshot,100,{LoadState::Loaded,altered}));
    altered=initial;altered.lifecycle.erase(SETTING_HARDCORE);
    CHECK(!MatchesInitialStoredRun(*snapshot,100,{LoadState::Loaded,altered}));
    altered=initial;altered.lifecycle.emplace(SETTING_IRON_MAN,StoredRuleState{RuleStatus::Active,0});
    CHECK(!MatchesInitialStoredRun(*snapshot,100,{LoadState::Loaded,altered}));
    altered=initial;altered.lifecycle.erase(SETTING_HARDCORE);
    altered.lifecycle.emplace(SETTING_IRON_MAN,StoredRuleState{RuleStatus::Active,0});
    CHECK(!MatchesInitialStoredRun(*snapshot,100,{LoadState::Loaded,altered}));
    altered=initial;altered.recoveryState=HardcoreRecovery::State::Recovered;
    CHECK(!MatchesInitialStoredRun(*snapshot,100,{LoadState::Loaded,altered}));
    altered=initial;altered.recoveryReceipt=HardcoreRecovery::RecoveryReceipt{};
    CHECK(!MatchesInitialStoredRun(*snapshot,100,{LoadState::Loaded,altered}));
    auto sameMask=parameters;sameMask.items[60]=5678;
    altered=initial;
    auto otherSnapshot=RunSnapshot::Create({hardcore,{SETTING_SLOW_XP_GAIN,1,sameMask}});
    CHECK(otherSnapshot && otherSnapshot->Selected()==snapshot->Selected());
    altered.snapshot=*otherSnapshot;
    CHECK(!MatchesInitialStoredRun(*snapshot,100,{LoadState::Loaded,altered}));
    sameMask=parameters;sameMask.xpMultiplier=.25f;
    otherSnapshot=RunSnapshot::Create({hardcore,{SETTING_SLOW_XP_GAIN,1,sameMask}});
    CHECK(otherSnapshot);
    altered.snapshot=*otherSnapshot;
    CHECK(!MatchesInitialStoredRun(*snapshot,100,{LoadState::Loaded,altered}));
    // Completion readback requires the entire original immutable snapshot,
    // exact transition and all unrelated lifecycle/recovery data unchanged.
    auto completionParameters=parameters;
    completionParameters.disableLevel=60;
    auto completionSnapshot=RunSnapshot::Create({hardcore,{SETTING_SLOW_XP_GAIN,1,completionParameters}});
    CHECK(completionSnapshot);
    auto completionBefore=initial;
    completionBefore.snapshot=*completionSnapshot;
    auto completionAfter=completionBefore;
    completionAfter.lifecycle.at(SETTING_SLOW_XP_GAIN)={RuleStatus::Completed,120};
    auto const completionMask=Bit(SETTING_SLOW_XP_GAIN);
    CHECK(MatchesCompletionTransition(completionBefore,completionMask,120,{LoadState::Loaded,completionAfter}));
    CHECK(!MatchesCompletionTransition(completionBefore,0,120,{LoadState::Loaded,completionAfter}));
    CHECK(!MatchesCompletionTransition(completionBefore,Bit(SETTING_IRON_MAN),120,{LoadState::Loaded,completionAfter}));
    CHECK(!MatchesCompletionTransition(completionBefore,completionMask,121,{LoadState::Loaded,completionAfter}));
    CHECK(!MatchesCompletionTransition(completionBefore,completionMask,99,{LoadState::Loaded,completionAfter}));
    CHECK(!MatchesCompletionTransition(completionBefore,completionMask,120,{LoadState::Unavailable,completionAfter}));
    CHECK(!MatchesCompletionTransition(completionBefore,completionMask,120,{LoadState::Loaded,{}}));
    CHECK(!MatchesCompletionTransition(completionAfter,completionMask,120,{LoadState::Loaded,completionAfter}));
    auto badCompletion=completionAfter;
    badCompletion.snapshot=*otherSnapshot;
    CHECK(!MatchesCompletionTransition(completionBefore,completionMask,120,{LoadState::Loaded,badCompletion}));
    badCompletion=completionAfter;badCompletion.lifecycle.at(SETTING_HARDCORE)={RuleStatus::Failed,120,10};
    CHECK(!MatchesCompletionTransition(completionBefore,completionMask,120,{LoadState::Loaded,badCompletion}));
    badCompletion=completionAfter;badCompletion.lifecycle.erase(SETTING_HARDCORE);
    CHECK(!MatchesCompletionTransition(completionBefore,completionMask,120,{LoadState::Loaded,badCompletion}));
    badCompletion=completionAfter;badCompletion.recoveryState=HardcoreRecovery::State::Recovered;
    CHECK(!MatchesCompletionTransition(completionBefore,completionMask,120,{LoadState::Loaded,badCompletion}));
    badCompletion=completionAfter;badCompletion.recoveryReceipt=HardcoreRecovery::RecoveryReceipt{};
    CHECK(!MatchesCompletionTransition(completionBefore,completionMask,120,{LoadState::Loaded,badCompletion}));
    // Death readback permits only the original active HC rule to fail.
    // Both approved level boundaries retain their existing recovery semantics.
    auto deathBefore=initial;
    deathBefore.lifecycle.at(SETTING_SLOW_XP_GAIN)={RuleStatus::Completed,110};
    for(auto level:{1u,10u,11u,60u,80u})
    {
        HardcoreRecovery::DeathEvidence death{static_cast<std::uint8_t>(level),120};
        auto deathAfter=deathBefore;
        deathAfter.lifecycle.at(SETTING_HARDCORE)={RuleStatus::Failed,120,death.level};
        deathAfter.recoveryState=level<=10?HardcoreRecovery::State::PermanentDeath:HardcoreRecovery::State::EligibleGhost;
        LoadResult readback{LoadState::Loaded,deathAfter};
        CHECK(MatchesHardcoreDeathTransition(deathBefore,death,readback));
        for(auto state:{LoadState::Absent,LoadState::Invalid,LoadState::Unavailable})
            CHECK(!MatchesHardcoreDeathTransition(deathBefore,death,{state,deathAfter}));
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,death,{LoadState::Loaded,{}}));
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,{0,120},readback));
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,{death.level,0},readback));
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,{death.level,99},readback));
        CHECK(!MatchesHardcoreDeathTransition(deathAfter,death,readback));
        auto wrong=deathAfter;
        wrong.snapshot=*otherSnapshot;
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,death,{LoadState::Loaded,wrong}));
        wrong=deathAfter;wrong.activatedAt=101;
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,death,{LoadState::Loaded,wrong}));
        wrong=deathAfter;wrong.lifecycle.at(SETTING_HARDCORE).endedAt=121;
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,death,{LoadState::Loaded,wrong}));
        wrong=deathAfter;wrong.lifecycle.at(SETTING_HARDCORE).deathLevel=2;
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,death,{LoadState::Loaded,wrong}));
        wrong=deathAfter;wrong.lifecycle.at(SETTING_SLOW_XP_GAIN)={RuleStatus::Active,0};
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,death,{LoadState::Loaded,wrong}));
        wrong=deathAfter;wrong.lifecycle.at(SETTING_SLOW_XP_GAIN).endedAt=111;
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,death,{LoadState::Loaded,wrong}));
        wrong=deathAfter;wrong.lifecycle.erase(SETTING_SLOW_XP_GAIN);
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,death,{LoadState::Loaded,wrong}));
        wrong=deathAfter;wrong.lifecycle.emplace(SETTING_IRON_MAN,StoredRuleState{RuleStatus::Active,0});
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,death,{LoadState::Loaded,wrong}));
        wrong=deathAfter;wrong.recoveryState=HardcoreRecovery::State::Recovered;
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,death,{LoadState::Loaded,wrong}));
        wrong=deathAfter;wrong.recoveryReceipt=HardcoreRecovery::RecoveryReceipt{};
        CHECK(!MatchesHardcoreDeathTransition(deathBefore,death,{LoadState::Loaded,wrong}));
    }
    // A death during the activation second is not automatically invalid.
    auto immediate=initial;
    immediate.lifecycle.at(SETTING_HARDCORE)={RuleStatus::Failed,100,1};
    immediate.recoveryState=HardcoreRecovery::State::PermanentDeath;
    CHECK(MatchesHardcoreDeathTransition(initial,{1,100},{LoadState::Loaded,immediate}));
    auto offeredRun=initial;
    offeredRun.lifecycle.at(SETTING_HARDCORE)={RuleStatus::Failed,120,11};
    offeredRun.recoveryState=HardcoreRecovery::State::EligibleGhost;
    CHECK(SameRecoveryOfferRun(offeredRun,offeredRun));
    auto drift=offeredRun;
    drift.snapshot=*otherSnapshot;
    CHECK(!SameRecoveryOfferRun(offeredRun,drift));
    drift=offeredRun;drift.lifecycle.at(SETTING_SLOW_XP_GAIN)={RuleStatus::Completed,121};
    CHECK(!SameRecoveryOfferRun(offeredRun,drift));
    drift=offeredRun;drift.lifecycle.at(SETTING_HARDCORE).endedAt=121;
    CHECK(!SameRecoveryOfferRun(offeredRun,drift));
    drift=offeredRun;drift.activatedAt=101;
    CHECK(!SameRecoveryOfferRun(offeredRun,drift));
    drift=offeredRun;drift.recoveryState=HardcoreRecovery::State::AcceptedPending;
    CHECK(!SameRecoveryOfferRun(offeredRun,drift));
    drift=offeredRun;drift.recoveryReceipt=HardcoreRecovery::RecoveryReceipt{};
    CHECK(!SameRecoveryOfferRun(offeredRun,drift));
    CHECK(!SameRecoveryOfferRun(initial,initial));
    // Typed plans are domain preparation and exact readback only.
    namespace RP=RewardOperationPlan;
    auto rewardParameters=parameters;
    rewardParameters.titles[10]=12;
    rewardParameters.talents[20]=1;
    rewardParameters.achievements[60]=456;
    rewardParameters.titles[61]=13; // beyond frozen completion threshold
    auto rewardSnapshot=RunSnapshot::Create({hardcore,{SETTING_SLOW_XP_GAIN,1,rewardParameters}});
    CHECK(rewardSnapshot);
    auto rewardRun=initial;
    rewardRun.snapshot=*rewardSnapshot;
    RP::Key titleKey{SETTING_SLOW_XP_GAIN,10,RP::Kind::Title};
    RP::Key talentKey{SETTING_SLOW_XP_GAIN,20,RP::Kind::Talent};
    RP::Key achievementKey{SETTING_SLOW_XP_GAIN,60,RP::Kind::Achievement};
    RP::Key itemKey{SETTING_SLOW_XP_GAIN,60,RP::Kind::Item};
    RP::Ledger prior{{titleKey,{12,110}}};
    auto batch=RP::BuildNonItemBatch(rewardRun,prior,60,20,120);
    CHECK(batch && batch->insert.size()==1 && batch->insert.contains(talentKey));
    CHECK(!batch->insert.contains(itemKey) && !batch->insert.contains(achievementKey));
    auto earned=prior;earned.insert(batch->insert.begin(),batch->insert.end());
    CHECK(RP::MatchesNonItemPostimage(*batch,{LoadState::Loaded,rewardRun},earned));
    CHECK(!RP::MatchesNonItemPostimage(*batch,{LoadState::Loaded,rewardRun},prior));
    auto wrongLedger=earned;wrongLedger.at(titleKey).claimedAt=120;
    CHECK(!RP::MatchesNonItemPostimage(*batch,{LoadState::Loaded,rewardRun},wrongLedger));
    wrongLedger=earned;wrongLedger.emplace(itemKey,RP::Claim{1234,120});
    CHECK(!RP::MatchesNonItemPostimage(*batch,{LoadState::Loaded,rewardRun},wrongLedger));
    auto all=RP::BuildNonItemBatch(rewardRun,earned,61,61,121);
    CHECK(all && all->insert.size()==1 && all->insert.contains(achievementKey));
    auto failed=rewardRun;failed.lifecycle.at(SETTING_SLOW_XP_GAIN)={RuleStatus::Completed,122};
    CHECK(!RP::MatchesNonItemPostimage(*all,{LoadState::Loaded,failed},earned));
    earned.insert(all->insert.begin(),all->insert.end());
    auto waiting=RP::BuildCompletion(rewardRun,earned,60,60,122,false);
    CHECK(waiting && waiting->due==Bit(SETTING_SLOW_XP_GAIN) && waiting->waitingClaims==waiting->due);
    CHECK(!RP::MatchesCompletionPostimage(*waiting,{LoadState::Loaded,failed},earned));
    earned.emplace(itemKey,RP::Claim{1234,121});
    auto complete=RP::BuildCompletion(rewardRun,earned,60,60,122,false);
    CHECK(complete && complete->due==Bit(SETTING_SLOW_XP_GAIN) && !complete->waitingClaims);
    CHECK(RP::MatchesCompletionPostimage(*complete,{LoadState::Loaded,failed},earned));
    auto early=RP::BuildCompletion(rewardRun,earned,60,60,122,true);
    CHECK(early && !early->due);
    auto notDurable=RP::BuildCompletion(rewardRun,earned,60,59,122,false);
    CHECK(notDurable && !notDurable->due);
    CHECK(!RP::BuildNonItemBatch(rewardRun,earned,0,60,122));
    wrongLedger=earned;wrongLedger.at(titleKey).value=99;
    CHECK(!RP::BuildNonItemBatch(rewardRun,wrongLedger,60,60,122));
    wrongLedger=earned;wrongLedger.at(titleKey).claimedAt=99;
    CHECK(!RP::BuildCompletion(rewardRun,wrongLedger,60,60,122,false));
    wrongLedger=earned;wrongLedger.erase(itemKey);
    CHECK(!RP::MatchesCompletionPostimage(*complete,{LoadState::Loaded,failed},wrongLedger));
    auto repeated=RP::BuildNonItemBatch(failed,earned,60,60,123);
    CHECK(repeated && repeated->insert.empty());
    std::cout << "PASS: typed generic claim and completion domain plans\n";
    std::cout << "PASS: exact original recovery offer image and drift refusal\n";
    std::cout << "PASS: exact Hardcore death readback, unrelated lifecycle preservation and recovery boundary\n";
    std::cout << "PASS: exact initial stored run readback and lifecycle refusal\n";
    std::cout << "PASS: exact recovery preview snapshot and unsupported pricing refusal\n";
    std::cout << "PASS: registry, snapshot ownership, invalid inputs, final XP composition and anti-bypass ceiling\n";
}
