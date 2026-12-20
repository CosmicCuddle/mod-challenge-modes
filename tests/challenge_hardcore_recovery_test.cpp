#include "ChallengeHardcoreRecoveryPolicy.h"
#include "ChallengeHardcoreRecoveryDialog.h"
#include "ChallengeTarnishedSoulPolicy.h"
#include "ChallengeMilestoneRewardPolicy.h"
#include <cassert>
#include <iostream>
using namespace NaxxChallenge::HardcoreRecovery;

int main()
{
    constexpr auto dead = RuleLifecycle::Failed;
    constexpr DeathEvidence ten{10, 100};
    constexpr DeathEvidence eleven{11, 100};
    assert(Evaluate(dead, 100, ten, {}) == State::PermanentDeath);
    assert(Evaluate(dead, 100, eleven, {}) == State::EligibleGhost);
    for (unsigned level = 1; level <= 255; ++level)
        assert(MayOffer(Evaluate(dead, 100, DeathEvidence{static_cast<std::uint8_t>(level),100},{})) == (level >= 11));
    assert(Evaluate(dead, 100, {}, {}) == State::Invalid);
    assert(Evaluate(dead, 100, DeathEvidence{0,100}, {}) == State::Invalid);
    assert(Evaluate(dead, 100, DeathEvidence{11,0}, {}) == State::Invalid);
    assert(Evaluate(dead, 101, eleven, {}) == State::Invalid);
    assert(Evaluate(RuleLifecycle::Active, 0, {}, {}) == State::NotFailed);
    assert(Evaluate(RuleLifecycle::Active, 0, eleven, {}) == State::Invalid);
    assert(Evaluate(RuleLifecycle::Completed, 100, {}, {}) == State::NotFailed);
    assert(Evaluate(RuleLifecycle::Absent, 0, {}, {}) == State::NotFailed);
    assert(Evaluate(static_cast<RuleLifecycle>(99), 0, {}, {}) == State::Invalid);
    assert(!MayAccept(State::EligibleGhost, false, true));
    assert(!MayAccept(State::EligibleGhost, true, false));
    assert(MayAccept(State::EligibleGhost, true, true));
    assert(!MayAccept(State::PermanentDeath, true, true));
    RecoveryReceipt pending{eleven,101,RecoveryPhase::AcceptedPending,{}};
    assert(Evaluate(dead,100,eleven,pending) == State::AcceptedPending);
    assert(BlocksFailedHardcoreResurrection(State::AcceptedPending));
    assert(!MayAccept(State::AcceptedPending,true,true));
    assert(!RecoveryRecorded(State::AcceptedPending));
    assert(Evaluate(dead,100,ten,pending) == State::Invalid);
    assert(Evaluate(dead,100,DeathEvidence{12,100},pending) == State::Invalid);
    assert(Evaluate(dead,101,DeathEvidence{11,101},pending) == State::Invalid);
    auto invalid = pending;
    invalid.acceptedAt=99;
    assert(Evaluate(dead,100,eleven,invalid) == State::Invalid);
    invalid=pending; invalid.deliveredAt=102;
    assert(Evaluate(dead,100,eleven,invalid) == State::Invalid);
    auto delivered=pending; delivered.phase=RecoveryPhase::Delivered;
    assert(Evaluate(dead,100,eleven,delivered) == State::Invalid);
    delivered.deliveredAt=100;
    assert(Evaluate(dead,100,eleven,delivered) == State::Invalid);
    delivered.deliveredAt=102;
    assert(Evaluate(dead,100,eleven,delivered) == State::Recovered);
    assert(!MayAccept(State::Recovered,true,true));
    assert(RecoveryRecorded(State::Recovered));
    assert(!BlocksFailedHardcoreResurrection(State::Recovered));
    assert(BlocksFailedHardcoreResurrection(State::Invalid));
    assert(BlocksFailedHardcoreResurrection(State::PermanentDeath));
    assert(BlocksFailedHardcoreResurrection(State::EligibleGhost));
    assert(Evaluate(RuleLifecycle::Completed,100,eleven,delivered) == State::Invalid);
    invalid=pending; invalid.phase=static_cast<RecoveryPhase>(99);
    assert(Evaluate(dead,100,eleven,invalid) == State::Invalid);
    ReceiptColumns row{};
    assert(DecodeReceipt(402,row).valid && !DecodeReceipt(402,row).receipt);
    assert(!DecodeReceipt(0,row).valid);
    row.level=11;
    assert(!DecodeReceipt(402,row).valid); // partial LEFT JOIN
    row={402,11,100,101,1,{}};
    assert(DecodeReceipt(402,row).valid);
    assert(DecodeReceipt(402,row).receipt == pending);
    assert(!DecodeReceipt(403,row).valid);
    auto corrupt=row; corrupt.level=256;
    assert(!DecodeReceipt(402,corrupt).valid);
    corrupt=row; corrupt.level=10;
    assert(!DecodeReceipt(402,corrupt).valid);
    corrupt=row; corrupt.diedAt={};
    assert(!DecodeReceipt(402,corrupt).valid);
    corrupt=row; corrupt.acceptedAt=99;
    assert(!DecodeReceipt(402,corrupt).valid);
    corrupt=row; corrupt.phase=0;
    assert(!DecodeReceipt(402,corrupt).valid);
    corrupt=row; corrupt.deliveredAt=102;
    assert(!DecodeReceipt(402,corrupt).valid);
    row.phase=2;
    assert(!DecodeReceipt(402,row).valid);
    row.deliveredAt=102;
    assert(DecodeReceipt(402,row).valid && DecodeReceipt(402,row).receipt == delivered);
    assert(Evaluate(dead,100,DeathEvidence{12,100},DecodeReceipt(402,row).receipt) == State::Invalid);
    assert(Evaluate(RuleLifecycle::Absent,0,{},DecodeReceipt(402,row).receipt) == State::Invalid);
    PreviewDialog preview;
    assert(!preview.MenuId());
    assert(preview.Select(MenuPrefix | 1, ProceedOption, true, false) == DialogResult::Ignored);
    assert(preview.Open());
    auto first=preview.MenuId();
    assert(IsReservedSelection(first, ProceedOption));
    assert(!IsReservedSelection(first, 123));
    assert(preview.Stage() == DialogStage::Overview);
    assert(preview.Select(first,ProceedOption,true,false) == DialogResult::ShowFinal);
    auto second=preview.MenuId();
    assert(first != second && preview.Stage() == DialogStage::Final);
    assert(preview.Select(first,ProceedOption,true,false) == DialogResult::Ignored);
    assert(preview.MenuId() == second);
    assert(preview.Select(second,ProceedOption,true,false) == DialogResult::ConfirmedPreview);
    assert(!preview.MenuId());
    assert(preview.Select(second,ProceedOption,true,false) == DialogResult::Ignored);
    assert(preview.Open());
    assert(preview.Select(preview.MenuId(),CancelOption,true,false) == DialogResult::Closed);
    assert(preview.Open());
    assert(preview.Select(preview.MenuId(),ProceedOption,false,false) == DialogResult::Closed);
    assert(preview.Open());
    assert(preview.Select(preview.MenuId(),ProceedOption,true,true) == DialogResult::Closed);
    assert(preview.Open());
    assert(preview.Select(preview.MenuId(),123,true,false) == DialogResult::Closed);
    assert(preview.Open());
    first=preview.MenuId();
    assert(preview.Open());
    assert(preview.Select(first,ProceedOption,true,false) == DialogResult::Ignored);
    MarkObservation mark{true,true,true,0,0,0};
    assert(PlanMark(State::Recovered,mark) == MarkAction::ApplyOnce);
    assert(PlanMark(State::AcceptedPending,mark) == MarkAction::None);
    assert(PlanMark(State::EligibleGhost,mark) == MarkAction::None);
    assert(PlanMark(State::Invalid,mark) == MarkAction::HoldForReview);
    mark.stableLivingAttachment=false;
    assert(PlanMark(State::Recovered,mark) == MarkAction::None);
    mark.stableLivingAttachment=true;
    mark.approvedExactAssets=false;
    assert(PlanMark(State::Recovered,mark) == MarkAction::HoldForReview);
    mark.approvedExactAssets=true; mark.nativeShapeValid=false;
    assert(PlanMark(State::Recovered,mark) == MarkAction::HoldForReview);
    mark.nativeShapeValid=true; mark.selfApplications=1; mark.selfStacks=1;
    assert(PlanMark(State::Recovered,mark) == MarkAction::Keep);
    assert(PlanMark(State::EligibleGhost,mark) == MarkAction::HoldForReview);
    mark.selfStacks=2;
    assert(PlanMark(State::Recovered,mark) == MarkAction::HoldForReview);
    mark.selfStacks=1; mark.selfApplications=2;
    assert(PlanMark(State::Recovered,mark) == MarkAction::HoldForReview);
    mark.selfApplications=1; mark.otherApplications=1;
    assert(PlanMark(State::Recovered,mark) == MarkAction::HoldForReview);
    std::cout << "PASS cosmetic mark receipt and nonstacking reconciliation policy\n";
    std::cout << "PASS two-step recovery preview, stale/duplicate/cancel and malformed selection refusal\n";
    {
        using namespace NaxxChallenge::MilestoneRewards;
        for (unsigned level=0;level<=255;++level)
        {
            LevelEvidence levelProof{level,10,20,true,true,true,RuleLifecycle::Active};
            assert(MayRecordLevel(levelProof) == (level==60 || level==70 || level==80));
        }
        LevelEvidence levelProof{60,10,20,true,true,true,RuleLifecycle::Active};
        assert(MayRecordLevel(levelProof));
        levelProof.exactVerifiedLevelEvent=false;
        assert(!MayRecordLevel(levelProof)); // no current-level backfill
        levelProof.exactVerifiedLevelEvent=true; levelProof.progressionPermitsMilestone=false;
        assert(!MayRecordLevel(levelProof));
        levelProof.progressionPermitsMilestone=true; levelProof.continuouslyQualified=false;
        assert(!MayRecordLevel(levelProof));
        levelProof.continuouslyQualified=true; levelProof.reachedAt=9;
        assert(!MayRecordLevel(levelProof));
        levelProof.reachedAt=20; levelProof.lifecycleAtEvent=RuleLifecycle::Failed;
        assert(!MayRecordLevel(levelProof));
        levelProof.lifecycleAtEvent=RuleLifecycle::Completed;
        assert(!MayRecordLevel(levelProof));
        TitleEvidence title{true,true,true,true,false,RuleLifecycle::Active};
        assert(PlanTitle(title)==TitleAction::Grant);
        title.currentlyOwned=true;
        assert(PlanTitle(title)==TitleAction::Keep);
        title.hardcore=RuleLifecycle::Failed;
        assert(PlanTitle(title)==TitleAction::Revoke);
        title.currentlyOwned=false;
        assert(PlanTitle(title)==TitleAction::LeaveUntouched); // no replay grant
        title.earnedClaim=false; title.currentlyOwned=true;
        assert(PlanTitle(title)==TitleAction::Revoke); // exclusive leaked title
        title.hardcoreOnly=false;
        assert(PlanTitle(title)==TitleAction::LeaveUntouched);
        title.hardcoreOnly=true; title.exclusiveReviewedIdentity=false;
        assert(PlanTitle(title)==TitleAction::HoldForReview);
        title.exclusiveReviewedIdentity=true; title.durableStateVerified=false;
        assert(PlanTitle(title)==TitleAction::HoldForReview);
        title.durableStateVerified=true; title.hardcore=RuleLifecycle::Completed;
        assert(PlanTitle(title)==TitleAction::HoldForReview);
        title.hardcore=RuleLifecycle::Active; title.earnedClaim=false;
        assert(PlanTitle(title)==TitleAction::HoldForReview);
    }
    {
        using namespace NaxxChallenge::MilestoneRewards;
        using Status = StoredEvidenceStatus;
        StoredRunContext run{402,"hardcore",10,RuleLifecycle::Active,0,100};
        StoredEventIdentity row{402,"hardcore",1,10,20};
        assert(InspectStoredLevel(run,row,60,1)==Status::StructurallyConsistent);
        assert(InspectStoredLevel(run,row,70,1)==Status::StructurallyConsistent);
        assert(InspectStoredLevel(run,row,80,1)==Status::StructurallyConsistent);
        assert(InspectStoredLevel(run,row,59,1)==Status::Invalid);
        assert(InspectStoredLevel(run,row,60,0)==Status::HoldForReview);
        assert(InspectStoredLevel(run,row,60,2)==Status::HoldForReview);
        auto bad=row; bad.guid=403;
        assert(InspectStoredLevel(run,bad,60,1)==Status::Invalid);
        bad=row; bad.ruleId="ironman";
        assert(InspectStoredLevel(run,bad,60,1)==Status::Invalid);
        bad=row; bad.runActivatedAt=9;
        assert(InspectStoredLevel(run,bad,60,1)==Status::Invalid);
        bad=row; bad.catalogueRevision=0;
        assert(InspectStoredLevel(run,bad,60,1)==Status::Invalid);
        bad=row; bad.catalogueRevision=UINT64_C(4294967296);
        assert(InspectStoredLevel(run,bad,60,1)==Status::Invalid);
        bad=row; bad.eventAt=9;
        assert(InspectStoredLevel(run,bad,60,1)==Status::Invalid);
        bad.eventAt=10;
        assert(InspectStoredLevel(run,bad,60,1)==Status::HoldForReview);
        bad.eventAt=101;
        assert(InspectStoredLevel(run,bad,60,1)==Status::Invalid);
        run.endedAt=30;
        assert(InspectStoredLevel(run,row,60,1)==Status::Invalid);
        run.lifecycle=RuleLifecycle::Failed;
        assert(InspectStoredLevel(run,row,60,1)==Status::StructurallyConsistent);
        bad=row; bad.eventAt=30;
        assert(InspectStoredLevel(run,bad,60,1)==Status::HoldForReview);
        bad.eventAt=31;
        assert(InspectStoredLevel(run,bad,60,1)==Status::Invalid);
        run.lifecycle=RuleLifecycle::Completed;
        assert(InspectStoredLevel(run,row,60,1)==Status::StructurallyConsistent);
        run.lifecycle=RuleLifecycle::Absent;
        assert(InspectStoredLevel(run,row,60,1)==Status::Invalid);
        run.lifecycle=RuleLifecycle::Active; run.endedAt=0;
        StoredRaidIdentity raid{"fixture-raid",0,{}};
        assert(InspectStoredRaid(run,row,raid,1,"fixture-raid",0)==Status::Invalid);
        raid.evidenceDigest[31]=1;
        assert(InspectStoredRaid(run,row,raid,1,"fixture-raid",0)==Status::StructurallyConsistent);
        assert(InspectStoredRaid(run,row,raid,1,"",0)==Status::HoldForReview);
        assert(InspectStoredRaid(run,row,raid,1,"other",0)==Status::HoldForReview);
        assert(InspectStoredRaid(run,row,raid,1,"fixture-raid",1)==Status::HoldForReview);
        raid.expansion=3;
        assert(InspectStoredRaid(run,row,raid,1,"fixture-raid",0)==Status::Invalid);
        raid.expansion=0; raid.raidKey="";
        assert(InspectStoredRaid(run,row,raid,1,"fixture-raid",0)==Status::Invalid);
        raid.raidKey="fixture-raid"; run.ruleId="ironman"; row.ruleId="ironman";
        assert(InspectStoredRaid(run,row,raid,1,"fixture-raid",0)==Status::Invalid);
        // Structural consistency never certifies historical XP, raid attendance,
        // independent digest evidence, entitlement, or reward delivery.
    }
    std::cout << "PASS read-only milestone evidence identity, lifecycle, timestamp and raid classification\n";
    std::cout << "PASS new expansion milestone eligibility and Hardcore-only title revocation/replay policy\n";
    std::cout << "PASS Hardcore recovery threshold, durable identity, pending and delivered policy, exact nullable SQL receipt decoding\n";
}
