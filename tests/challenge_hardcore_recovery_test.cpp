#include "ChallengeHardcoreRecoveryPolicy.h"
#include "ChallengeHardcoreRecoveryDialog.h"
#include "ChallengeTarnishedSoulPolicy.h"
#include "ChallengeMilestoneRewardPolicy.h"
#include "ChallengeUnbrokenSoulPolicy.h"
#include "ChallengeLevelEvidenceRead.h"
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
    {
        PreviewDialog superseded;
        assert(superseded.Open());
        auto overview = superseded.MenuId();
        assert(superseded.Select(overview,ProceedOption,true,false)==DialogResult::ShowFinal);
        auto oldFinal = superseded.MenuId();
        // Any new healer interaction invalidates the prior offer even
        // if the new request is refused and no new menu is opened.
        superseded.Close();
        assert(!superseded.MenuId());
        assert(superseded.Select(oldFinal,ProceedOption,true,false)==DialogResult::Ignored);
        assert(superseded.Open());
        assert(superseded.MenuId()!=oldFinal);
        assert(superseded.Select(oldFinal,ProceedOption,true,false)==DialogResult::Ignored);
        assert(superseded.Stage()==DialogStage::Overview);
    }
    // A new Player/cache after relog cannot reuse an old offer ID.
    std::uint32_t retiredMenu=0;
    {
        PreviewDialog oldAttachment;
        assert(oldAttachment.Open());
        retiredMenu=oldAttachment.MenuId();
        assert(oldAttachment.Select(retiredMenu,ProceedOption,true,false)==DialogResult::ShowFinal);
        retiredMenu=oldAttachment.MenuId();
    }
    PreviewDialog newAttachment;
    assert(newAttachment.Open());
    assert(newAttachment.MenuId()!=retiredMenu);
    assert(newAttachment.Select(retiredMenu,ProceedOption,true,false)==DialogResult::Ignored);
    assert(newAttachment.Stage()==DialogStage::Overview);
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
    {
        using namespace NaxxChallenge::MilestoneRewards;
        using S = RaidProofStatus;
        RaidProofScope scope{"fixture-vanilla",1,0,249,2,14,101};
        RaidProofRequest request{scope,402,10,3,true,true};
        EncounterProof first{scope,402,0,10,50,true,true,true,RuleLifecycle::Active};
        EncounterProof second{scope,402,1,10,51,true,true,true,RuleLifecycle::Active};
        std::array pair{first,second};
        assert(InspectRaidProof(request,pair)==S::CandidateComplete);
        assert(InspectRaidProof(request,std::array{second})==S::Incomplete);
        assert(InspectRaidProof(request,std::array<EncounterProof,0>{})==S::Incomplete);
        auto changed=request; changed.reviewedCatalogue=false;
        assert(InspectRaidProof(changed,pair)==S::HoldForReview);
        changed=request; changed.verifiedLifecycleOrdering=false;
        assert(InspectRaidProof(changed,pair)==S::HoldForReview);
        changed=request; changed.requiredEncounterBits=0;
        assert(InspectRaidProof(changed,pair)==S::Invalid);
        changed=request; changed.scope.instanceGeneration=0;
        assert(InspectRaidProof(changed,pair)==S::Invalid);
        auto bad=second; bad.scope.expansion=2;
        assert(InspectRaidProof(request,std::array{first,bad})==S::Invalid);
        bad=second; bad.scope.difficulty=0;
        assert(InspectRaidProof(request,std::array{first,bad})==S::Invalid);
        bad=second; bad.scope.instanceId=15;
        assert(InspectRaidProof(request,std::array{first,bad})==S::Invalid);
        bad=second; bad.scope.instanceGeneration=102;
        assert(InspectRaidProof(request,std::array{first,bad})==S::Invalid);
        bad=second; bad.scope.mapId=533;
        assert(InspectRaidProof(request,std::array{first,bad})==S::Invalid);
        bad=second; bad.scope.catalogueRevision=2;
        assert(InspectRaidProof(request,std::array{first,bad})==S::Invalid);
        bad=second; bad.guid=403;
        assert(InspectRaidProof(request,std::array{first,bad})==S::Invalid);
        bad=second; bad.runActivatedAt=11;
        assert(InspectRaidProof(request,std::array{first,bad})==S::Invalid);
        bad=second; bad.encounterIndex=0;
        assert(InspectRaidProof(request,std::array{first,bad})==S::Invalid);
        bad=second; bad.encounterIndex=2;
        assert(InspectRaidProof(request,std::array{first,bad})==S::Invalid);
        bad=second; bad.encounterIndex=64;
        assert(InspectRaidProof(request,std::array{first,bad})==S::Invalid);
        bad=second; bad.orderedEvent=50;
        assert(InspectRaidProof(request,std::array{first,bad})==S::Invalid);
        assert(InspectRaidProof(request,std::array{second,first})==S::Invalid);
        bad=second; bad.verifiedLiveCompletion=false;
        assert(InspectRaidProof(request,std::array{first,bad})==S::HoldForReview);
        bad=second; bad.verifiedParticipation=false;
        assert(InspectRaidProof(request,std::array{first,bad})==S::HoldForReview);
        bad=second; bad.progressionPermitted=false;
        assert(InspectRaidProof(request,std::array{first,bad})==S::HoldForReview);
        bad=second; bad.hardcoreAtEvent=RuleLifecycle::Failed;
        assert(InspectRaidProof(request,std::array{first,bad})==S::Invalid);
        // The fixture is deliberately not a real Onyxia catalogue or a
        // decision about final-boss, full-clear or lockout requirements.
        changed=request; changed.requiredEncounterBits=std::uint64_t{1} << 63;
        bad=first; bad.encounterIndex=63;
        assert(InspectRaidProof(changed,std::array{bad})==S::CandidateComplete);
    }
    {
        using namespace NaxxChallenge::MilestoneRewards;
        EncounterCreditObservation e{249,2,0,14,1,100,31,0x80000000u,true,true,true};
        assert(IsCandidateEncounterCredit(e)); // actual and lookup difficulties may differ
        auto bad=e; bad.maskUpdated=false;
        assert(!IsCandidateEncounterCredit(bad));
        bad=e; bad.matchingRows=0;
        assert(!IsCandidateEncounterCredit(bad));
        bad=e; bad.matchingRows=2;
        assert(!IsCandidateEncounterCredit(bad));
        bad=e; bad.completedMask=1;
        assert(!IsCandidateEncounterCredit(bad));
        bad=e; bad.encounterIndex=32;
        assert(!IsCandidateEncounterCredit(bad));
        bad=e; bad.sourceInExactInstance=false;
        assert(!IsCandidateEncounterCredit(bad));
        bad=e; bad.isRaid=false;
        assert(!IsCandidateEncounterCredit(bad));
        bad=e; bad.instanceId=0;
        assert(!IsCandidateEncounterCredit(bad));
        bad=e; bad.encounterId=0;
        assert(!IsCandidateEncounterCredit(bad));
        bad=e; bad.mapId=0;
        assert(!IsCandidateEncounterCredit(bad));
        bad=e; bad.actualDifficulty=4;
        assert(!IsCandidateEncounterCredit(bad));
        bad=e; bad.creditDifficulty=4;
        assert(!IsCandidateEncounterCredit(bad));
    }
    std::cout << "PASS native encounter observation shape and duplicate/unchanged credit refusal\n";
    {
        using namespace NaxxChallenge::MilestoneRewards;
        using S = RaidProofStatus;
        RaidProofScope scope{"fixture-full-clear",1,0,249,2,14,101};
        RaidProofRequest request{scope,402,10,3,true,true};
        ReviewedRaidCatalogue<3> catalogue{"fixture-full-clear",1,0,249,2,true,
            {{{100,0,true},{200,1,true},{300,2,false}}}};
        IdentifiedEncounterProof first{{scope,402,0,10,50,true,true,true,RuleLifecycle::Active},100};
        IdentifiedEncounterProof second{{scope,402,1,10,51,true,true,true,RuleLifecycle::Active},200};
        std::array both{first,second};
        assert(InspectFullRaidClear(catalogue,request,both)==S::CandidateComplete);
        assert(InspectFullRaidClear(catalogue,request,std::array{second})==S::Incomplete);
        auto reduced=request; reduced.requiredEncounterBits=2;
        assert(InspectFullRaidClear(catalogue,reduced,std::array{second})==S::Invalid);
        auto wrong=second; wrong.encounterId=201;
        assert(InspectFullRaidClear(catalogue,request,std::array{first,wrong})==S::Invalid);
        wrong=second; wrong.encounterId=100;
        assert(InspectFullRaidClear(catalogue,request,std::array{first,wrong})==S::Invalid);
        wrong=second; wrong.proof.scope.instanceGeneration=102;
        assert(InspectFullRaidClear(catalogue,request,std::array{first,wrong})==S::Invalid);
        wrong=second; wrong.proof.verifiedParticipation=false;
        assert(InspectFullRaidClear(catalogue,request,std::array{first,wrong})==S::HoldForReview);
        wrong=second; wrong.encounterId=300; wrong.proof.encounterIndex=2;
        assert(InspectFullRaidClear(catalogue,request,std::array{first,wrong})==S::Invalid);
        auto bad=catalogue; bad.completeRosterReviewed=false;
        assert(InspectFullRaidClear(bad,request,both)==S::HoldForReview);
        bad=catalogue; bad.difficulty=0;
        assert(InspectFullRaidClear(bad,request,both)==S::Invalid);
        bad=catalogue; bad.encounters[2].encounterIndex=1;
        assert(InspectFullRaidClear(bad,request,both)==S::Invalid);
        bad=catalogue; bad.encounters[2].encounterId=200;
        assert(InspectFullRaidClear(bad,request,both)==S::Invalid);
        bad=catalogue; bad.encounters[2].encounterIndex=32;
        assert(InspectFullRaidClear(bad,request,both)==S::Invalid);
        bad=catalogue; bad.encounters[2].encounterId=0;
        assert(InspectFullRaidClear(bad,request,both)==S::Invalid);
        bad=catalogue; bad.encounters[0].required=false; bad.encounters[1].required=false;
        assert(InspectFullRaidClear(bad,request,both)==S::Invalid);
        // Optional encounter is a synthetic fixture only; no actual optional
        // boss, raid ID, DBC index or catalogue revision has been approved.
    }
    std::cout << "PASS full-clear catalogue coverage and final-boss shortcut refusal\n";
    {
        using namespace NaxxChallenge::MilestoneRewards;
        using S = AttemptJoinStatus;
        RaidProofScope scope{"fixture-attempt",1,0,409,0,14,101};
        EncounterAttemptIdentity attempt{scope,100,2,10};
        AttemptCompletion completion{attempt,30,60,true,true,false};
        AttemptParticipation participation{attempt,402,10,40,
            ParticipationSource::ReviewedEncounterParticipation,true};
        IdentifiedEncounterProof proof{{scope,402,2,10,60,true,true,true,RuleLifecycle::Active},100};
        assert(InspectAttemptParticipation(completion,participation,proof)==S::Candidate);
        for (auto source : {ParticipationSource::PresenceOnly,
            ParticipationSource::NativeRewardCandidate,ParticipationSource::CombatObservation})
        {
            auto p=participation; p.source=source;
            assert(InspectAttemptParticipation(completion,p,proof)==S::HoldForReview);
        }
        auto p=participation; p.attempt.attemptGeneration=11;
        assert(InspectAttemptParticipation(completion,p,proof)==S::Invalid);
        p=participation; p.attempt.scope.instanceGeneration=102;
        assert(InspectAttemptParticipation(completion,p,proof)==S::Invalid);
        p=participation; p.attempt.encounterId=200;
        assert(InspectAttemptParticipation(completion,p,proof)==S::Invalid);
        p=participation; p.guid=403;
        assert(InspectAttemptParticipation(completion,p,proof)==S::Invalid);
        p=participation; p.runActivatedAt=11;
        assert(InspectAttemptParticipation(completion,p,proof)==S::Invalid);
        p=participation; p.orderedEvent=29;
        assert(InspectAttemptParticipation(completion,p,proof)==S::Invalid);
        p.orderedEvent=61;
        assert(InspectAttemptParticipation(completion,p,proof)==S::Invalid);
        p.orderedEvent=30;
        assert(InspectAttemptParticipation(completion,p,proof)==S::HoldForReview);
        p.orderedEvent=60;
        assert(InspectAttemptParticipation(completion,p,proof)==S::HoldForReview);
        p=participation; p.verifiedSource=false;
        assert(InspectAttemptParticipation(completion,p,proof)==S::HoldForReview);
        auto c=completion; c.loadedOrRestored=true;
        assert(InspectAttemptParticipation(c,participation,proof)==S::HoldForReview);
        c=completion; c.acceptedLiveCompletion=false;
        assert(InspectAttemptParticipation(c,participation,proof)==S::HoldForReview);
        c=completion; c.verifiedOrdering=false;
        assert(InspectAttemptParticipation(c,participation,proof)==S::HoldForReview);
        c=completion; c.completedEvent=30;
        assert(InspectAttemptParticipation(c,participation,proof)==S::Invalid);
        auto q=proof; q.proof.hardcoreAtEvent=RuleLifecycle::Failed;
        assert(InspectAttemptParticipation(completion,participation,q)==S::Invalid);
        q=proof; q.proof.progressionPermitted=false;
        assert(InspectAttemptParticipation(completion,participation,q)==S::HoldForReview);
        q=proof; q.proof.orderedEvent=61;
        assert(InspectAttemptParticipation(completion,participation,q)==S::Invalid);
        q=proof; q.encounterId=200;
        assert(InspectAttemptParticipation(completion,participation,q)==S::Invalid);
    }
    std::cout << "PASS encounter attempt participation correlation and stale evidence refusal\n";
    {
        using namespace NaxxChallenge::MilestoneRewards;
        // Synthetic DBC bit intentionally differs from native script slot 8.
        EncounterCreditObservation observation{409,0,0,14,1,671,5,32,true,true,true};
        assert(IsMajordomoSurrenderCandidate(observation,12018,true,true,true));
        assert(!IsMajordomoSurrenderCandidate(observation,12019,true,true,true));
        assert(!IsMajordomoSurrenderCandidate(observation,12018,false,true,true));
        assert(!IsMajordomoSurrenderCandidate(observation,12018,true,false,true));
        assert(!IsMajordomoSurrenderCandidate(observation,12018,true,true,false));
        auto changed=observation; changed.encounterId=672;
        assert(!IsMajordomoSurrenderCandidate(changed,12018,true,true,true));
        changed=observation; changed.maskUpdated=false;
        assert(!IsMajordomoSurrenderCandidate(changed,12018,true,true,true));
        changed=observation; changed.mapId=469;
        assert(!IsMajordomoSurrenderCandidate(changed,12018,true,true,true));
        changed=observation; changed.matchingRows=2;
        assert(!IsMajordomoSurrenderCandidate(changed,12018,true,true,true));
        changed=observation; changed.completedMask=0;
        assert(!IsMajordomoSurrenderCandidate(changed,12018,true,true,true));
    }
    {
        using namespace NaxxChallenge::MilestoneRewards;
        using S = RaidProofStatus;
        RaidProofScope scope{"fixture-attempt-full-clear",1,0,409,0,14,101};
        RaidProofRequest request{scope,402,10,3,true,true};
        ReviewedRaidCatalogue<2> catalogue{"fixture-attempt-full-clear",1,0,409,0,true,
            {{{100,0,true},{200,1,true}}}};
        EncounterAttemptIdentity a{scope,100,0,10}, b{scope,200,1,11};
        AttemptBackedEncounterProof first{{a,30,60,true,true,false},
            {a,402,10,40,ParticipationSource::ReviewedEncounterParticipation,true},
            {{scope,402,0,10,60,true,true,true,RuleLifecycle::Active},100}};
        AttemptBackedEncounterProof second{{b,70,100,true,true,false},
            {b,402,10,80,ParticipationSource::ReviewedEncounterParticipation,true},
            {{scope,402,1,10,100,true,true,true,RuleLifecycle::Active},200}};
        assert(InspectAttemptBackedFullClear(catalogue,request,std::array{first,second})==S::CandidateComplete);
        assert(InspectAttemptBackedFullClear(catalogue,request,std::array{second})==S::Incomplete);
        auto wrong=second; wrong.participation.attempt.attemptGeneration=9;
        assert(InspectAttemptBackedFullClear(catalogue,request,std::array{first,wrong})==S::Invalid);
        wrong=second; wrong.participation.source=ParticipationSource::PresenceOnly;
        assert(InspectAttemptBackedFullClear(catalogue,request,std::array{first,wrong})==S::HoldForReview);
        wrong=second; wrong.completion.loadedOrRestored=true;
        assert(InspectAttemptBackedFullClear(catalogue,request,std::array{first,wrong})==S::HoldForReview);
        wrong=second; wrong.participation.guid=403;
        assert(InspectAttemptBackedFullClear(catalogue,request,std::array{first,wrong})==S::Invalid);
        wrong=second; wrong.identified.encounterId=100;
        assert(InspectAttemptBackedFullClear(catalogue,request,std::array{first,wrong})==S::Invalid);
        wrong=second; wrong.identified.proof.hardcoreAtEvent=RuleLifecycle::Failed;
        assert(InspectAttemptBackedFullClear(catalogue,request,std::array{first,wrong})==S::Invalid);
        auto subset=request; subset.requiredEncounterBits=2;
        assert(InspectAttemptBackedFullClear(catalogue,subset,std::array{second})==S::Invalid);
    }
    std::cout << "PASS Majordomo scripted credit and attempt-backed full-clear correlation\n";
    {
        using namespace NaxxChallenge::MilestoneRewards;
        TitleCollisionEvidence e{123,191,123,191,192,1,false,false,false};
        assert(PassesLoadedTitleCollisionScreen(e));
        auto x=e; x.loadedId=124;
        assert(!PassesLoadedTitleCollisionScreen(x));
        x=e; x.loadedBit=190;
        assert(!PassesLoadedTitleCollisionScreen(x));
        x=e; x.expectedBit=x.loadedBit=192;
        assert(!PassesLoadedTitleCollisionScreen(x));
        x=e; x.expectedBit=x.loadedBit=0;
        assert(!PassesLoadedTitleCollisionScreen(x));
        x=e; x.matchingLoadedBits=0;
        assert(!PassesLoadedTitleCollisionScreen(x));
        x=e; x.matchingLoadedBits=2;
        assert(!PassesLoadedTitleCollisionScreen(x));
        x=e; x.achievementRewardReference=true;
        assert(!PassesLoadedTitleCollisionScreen(x));
        x=e; x.questRewardReference=true;
        assert(!PassesLoadedTitleCollisionScreen(x));
        x=e; x.otherChallengeReference=true;
        assert(!PassesLoadedTitleCollisionScreen(x));
    }
    std::cout << "PASS dedicated title ID, bit capacity and loaded collision screen\n";
    {
        using namespace NaxxChallenge;
        namespace B = UnbrokenSoul;
        using S = B::SelectionStatus;
        using T = B::Tier;
        using L = HardcoreRecovery::RuleLifecycle;
        using namespace MilestoneRewards;
        assert((B::ApprovedBenefits(T::Level60)==B::Benefits{5,2,1}));
        assert((B::ApprovedBenefits(T::Level70)==B::Benefits{10,4,2}));
        assert((B::ApprovedBenefits(T::Level80)==B::Benefits{15,6,3}));
        assert(!B::ApprovedBenefits(static_cast<T>(99)));
        StoredRunContext active{402,"hardcore",10,L::Active,0,100};
        auto failed=active; failed.lifecycle=L::Failed; failed.endedAt=80;
        B::EarnedLevel sixty{{402,"hardcore",1,10,30},60,true};
        B::EarnedLevel seventy{{402,"hardcore",1,10,50},70,true};
        B::EarnedLevel eighty{{402,"hardcore",1,10,70},80,true};
        assert(B::SelectTier(active,1,true,std::array<B::EarnedLevel,0>{}).tier==T::None);
        assert(B::SelectTier(active,1,true,std::array{sixty}).tier==T::Level60);
        assert(B::SelectTier(failed,1,true,std::array{seventy,sixty}).tier==T::Level70);
        auto full=B::SelectTier(failed,1,true,std::array{eighty,sixty,seventy});
        assert(full.status==S::Verified && full.tier==T::Level80);
        auto wrong=eighty; wrong.identity.eventAt=81;
        assert(B::SelectTier(failed,1,true,std::array{wrong}).status==S::Invalid);
        wrong.identity.eventAt=80;
        assert(B::SelectTier(failed,1,true,std::array{wrong}).status==S::HoldForReview);
        wrong=eighty; wrong.verifiedEarnedEntitlement=false;
        assert(B::SelectTier(failed,1,true,std::array{sixty,wrong}).status==S::HoldForReview);
        wrong=eighty; wrong.identity.guid=403;
        assert(B::SelectTier(active,1,true,std::array{wrong}).status==S::Invalid);
        assert(B::SelectTier(active,1,true,std::array{sixty,sixty}).status==S::Invalid);
        assert(B::SelectTier(active,2,true,std::array{sixty}).status==S::HoldForReview);
        assert(B::SelectTier(active,1,false,std::array{sixty}).status==S::HoldForReview);
        LevelEvidence event{60,10,30,true,true,true,L::Active};
        assert(B::MayEarn(event,L::Active));
        assert(!B::MayEarn(event,L::Failed));
        event.level=59; assert(!B::MayEarn(event,L::Active));
        event.level=60; event.exactVerifiedLevelEvent=false;
        assert(!B::MayEarn(event,L::Active));
        assert(B::QuoteRepair(T::Level60,nullptr,false,100,10000)==98);
        assert(B::QuoteRepair(T::Level70,&CostOfLiving::ApprovedPreset,false,100,10000)==192);
        assert(B::QuoteRepair(T::Level80,&CostOfLiving::ApprovedPreset,false,100,10000)==188);
        assert(B::QuoteRepair(T::Level80,nullptr,false,1,10000)==1);
        assert(B::QuoteRepair(T::Level80,nullptr,false,0,10000)==0);
        assert(!B::QuoteRepair(T::Level80,&CostOfLiving::ApprovedPreset,true,100,10000));
        assert(B::QuoteRepair(T::Level80,nullptr,true,100,10000)==100);
        assert(!B::QuoteRepair(T::Level80,&CostOfLiving::ApprovedPreset,false,100,190));
        using D=B::DurabilitySource;
        assert(std::abs(*B::AdjustPercentageLoss(T::Level80,D::OrdinaryPercentage,0.25)-0.2125)<1e-10);
        for (auto source : {D::HardcoreRecovery,D::FixedPoints,D::ScriptedOrUnknown})
            assert(B::AdjustPercentageLoss(T::Level80,source,0.25)==0.25);
        assert(!B::AdjustPercentageLoss(T::Level80,D::OrdinaryPercentage,-0.1));
        assert(!B::AdjustPercentageLoss(T::Level80,D::OrdinaryPercentage,std::numeric_limits<double>::infinity()));
        using R=B::ReputationSource;
        B::ReputationContext ctx{R::Quest,true,true,true,false};
        assert(B::AdjustReputation(T::Level80,ctx,100.0f)==103.0f);
        assert(B::AdjustReputation(T::Level80,ctx,-100.0f)==-100.0f);
        assert(B::AdjustReputation(T::Level80,ctx,0.0f)==0.0f);
        auto rc=ctx; rc.allowedAfterIP=false;
        assert(!B::AdjustReputation(T::Level80,rc,100.0f));
        rc=ctx; rc.spillover=true;
        assert(B::AdjustReputation(T::Level80,rc,100.0f)==100.0f);
        rc=ctx; rc.incremental=false;
        assert(B::AdjustReputation(T::Level80,rc,100.0f)==100.0f);
        rc=ctx; rc.source=R::Administrative;
        assert(B::AdjustReputation(T::Level80,rc,100.0f)==100.0f);
        rc=ctx; rc.source=R::Creature;
        assert(B::AdjustReputation(T::Level60,rc,100.0f)==101.0f);
        assert(!B::AdjustReputation(T::Level80,ctx,std::numeric_limits<float>::max()));
    }
    {
        using namespace NaxxChallenge::UnbrokenSoul;
        using S = XPStepStatus;
        XPStepObservation step{0,59,60,60,1000,1500,true};
        assert(InspectXPStep(step)==S::Candidate);
        for (auto source : {1u,3u})
        {
            auto e=step; e.source=source;
            assert(InspectXPStep(e)==S::Candidate);
        }
        for (auto source : {2u,4u,255u,99u})
        {
            auto e=step; e.source=source;
            assert(InspectXPStep(e)==S::HoldForReview);
        }
        auto e=step; e.livingActiveHardcore=false;
        assert(InspectXPStep(e)==S::HoldForReview);
        e=step; e.oldLevel=58;
        assert(InspectXPStep(e)==S::Invalid);
        e=step; e.effectiveCap=59;
        assert(InspectXPStep(e)==S::Invalid);
        e=step; e.availableXP=999;
        assert(InspectXPStep(e)==S::Invalid);
        e=step; e.requiredXP=0;
        assert(InspectXPStep(e)==S::Invalid);
        e=step; e.oldLevel=58; e.newLevel=59;
        assert(InspectXPStep(e)==S::NotMilestone);
        e=step; e.oldLevel=69; e.newLevel=70; e.effectiveCap=70;
        assert(InspectXPStep(e)==S::Candidate);
        e.oldLevel=79; e.newLevel=80; e.effectiveCap=80;
        assert(InspectXPStep(e)==S::Candidate);
    }
    std::cout << "PASS isolated native XP step candidate source and cap validation\n";
    {
        using namespace NaxxChallenge::UnbrokenSoul;
        using namespace NaxxChallenge::MilestoneRewards;
        using S = LedgerStatus;
        using L = RuleLifecycle;
        StoredRunContext active{402,"hardcore",10,L::Active,0,100};
        auto failed=active; failed.lifecycle=L::Failed; failed.endedAt=80;
        LevelLedgerColumns empty{};
        LevelLedgerColumns sixty{402,60,1,std::string("hardcore"),10,30};
        LevelLedgerColumns seventy{402,70,1,std::string("hardcore"),10,50};
        LevelLedgerColumns eighty{402,80,1,std::string("hardcore"),10,70};
        assert(InspectLevelLedger(active,1,std::array{empty}).status==S::Empty);
        assert(InspectLevelLedger(active,1,std::array<LevelLedgerColumns,0>{}).status==S::Invalid);
        assert(InspectLevelLedger(active,1,std::array{empty,sixty}).status==S::Invalid);
        auto all=InspectLevelLedger(failed,1,std::array{sixty,seventy,eighty});
        assert(all.status==S::HoldForReview && all.count==3 && all.structurallyConsistentMask==7);
        assert(InspectLevelLedger(active,1,std::array{sixty,sixty}).status==S::Invalid);
        assert(InspectLevelLedger(active,1,std::array{sixty,seventy,eighty,sixty}).status==S::Invalid);
        auto bad=sixty; bad.guid.reset();
        assert(InspectLevelLedger(active,1,std::array{bad}).status==S::Invalid);
        bad=sixty; bad.reachedAt.reset();
        assert(InspectLevelLedger(active,1,std::array{bad}).status==S::Invalid);
        bad=sixty; bad.guid=403;
        assert(InspectLevelLedger(active,1,std::array{bad}).status==S::Invalid);
        bad=sixty; bad.ruleId="slow-xp";
        assert(InspectLevelLedger(active,1,std::array{bad}).status==S::Invalid);
        bad=sixty; bad.level=59;
        assert(InspectLevelLedger(active,1,std::array{bad}).status==S::Invalid);
        bad=sixty; bad.activatedAt=11;
        assert(InspectLevelLedger(active,1,std::array{bad}).status==S::Invalid);
        bad=sixty; bad.reachedAt=81;
        assert(InspectLevelLedger(failed,1,std::array{bad}).status==S::Invalid);
        bad=sixty; bad.reachedAt=80;
        auto boundary=InspectLevelLedger(failed,1,std::array{bad});
        assert(boundary.status==S::HoldForReview && boundary.structurallyConsistentMask==0);
        auto unknown=InspectLevelLedger(active,0,std::array{sixty});
        assert(unknown.status==S::HoldForReview && unknown.structurallyConsistentMask==0);
        assert(InspectLevelLedger(active,2,std::array{sixty}).structurallyConsistentMask==0);
        auto invalidRun=failed; invalidRun.endedAt=0;
        assert(InspectLevelLedger(invalidRun,1,std::array{empty}).status==S::Invalid);
    }
    std::cout << "PASS read-only Unbroken Soul ledger sentinel, lifecycle, identity and hold boundaries\n";
    {
        using namespace NaxxChallenge;
        using namespace UnbrokenSoul;
        auto const& profile=CostOfLiving::ApprovedPreset;
        assert((InspectRepairQuotes(&profile,false,100,200,10000)==std::array<uint32_t,3>{196,192,188}));
        assert((InspectRepairQuotes(nullptr,false,100,100,10000)==std::array<uint32_t,3>{98,96,94}));
        assert((InspectRepairQuotes(nullptr,true,100,100,10000)==std::array<uint32_t,3>{100,100,100}));
        assert((InspectRepairQuotes(nullptr,false,1,1,10000)==std::array<uint32_t,3>{1,1,1}));
        assert((InspectRepairQuotes(&profile,false,0,0,10000)==std::array<uint32_t,3>{0,0,0}));
        assert(!InspectRepairQuotes(&profile,false,100,400,10000));
        assert(!InspectRepairQuotes(&profile,false,100,100,10000));
        assert(!InspectRepairQuotes(&profile,true,100,200,10000));
        assert(!InspectRepairQuotes(&profile,false,100,200,190));
        // Exhaustive small-price neutral parity for each approved repair
        // multiplier, plus representative money-limit boundary cases.
        for (unsigned rate=4; rate<=20; ++rate)
        {
            CostOfLiving::Profile p;
            p.quarters[static_cast<std::size_t>(CostOfLiving::Category::Repair)]=rate;
            for (uint32_t copper=0; copper<=1000; ++copper)
                for (bool guild : {false,true})
                    assert(QuoteRepair(Tier::None,&p,guild,copper,10000)==
                        CostOfLiving::QuoteRepairCopper(&p,guild,copper,10000));
            for (auto copper : {2147483646u,2147483647u,4294967295u})
                assert(QuoteRepair(Tier::None,&p,false,copper,2147483646u)==
                    CostOfLiving::QuoteRepairCopper(&p,false,copper,2147483646u));
        }
        auto invalid=profile;
        invalid.quarters[static_cast<std::size_t>(CostOfLiving::Category::Repair)]=0;
        assert(!InspectRepairQuotes(&invalid,false,100,100,10000));
    }
    std::cout << "PASS repair shadow comparison and neutral Cost of Living quote parity\n";
    {
        using namespace NaxxChallenge::UnbrokenSoul;
        for (auto source : {1u,2u})
        {
            auto values=InspectDurabilityLoss(source,0.1);
            assert(values);
            assert(std::abs((*values)[0]-0.095)<1e-12);
            assert(std::abs((*values)[1]-0.09)<1e-12);
            assert(std::abs((*values)[2]-0.085)<1e-12);
        }
        for (auto source : {0u,3u,255u})
            assert((InspectDurabilityLoss(source,0.25)==std::array<double,3>{0.25,0.25,0.25}));
        assert((InspectDurabilityLoss(1,0)==std::array<double,3>{0,0,0}));
        assert(!InspectDurabilityLoss(1,-0.1));
        assert(!InspectDurabilityLoss(1,1.1));
        assert(!InspectDurabilityLoss(1,std::numeric_limits<double>::quiet_NaN()));
    }
    std::cout << "PASS native durability shadow source and unchanged healer/unknown loss\n";
    {
        using namespace NaxxChallenge::UnbrokenSoul;
        using R=ReputationSource;
        ReputationContext ctx{R::Quest,true,true,true,false};
        assert((InspectReputationGain(ctx,100)==std::array<float,3>{101,102,103}));
        ctx.source=R::Creature;
        assert((InspectReputationGain(ctx,100)==std::array<float,3>{101,102,103}));
        assert((InspectReputationGain(ctx,0)==std::array<float,3>{0,0,0}));
        assert((InspectReputationGain(ctx,-100)==std::array<float,3>{-100,-100,-100}));
        ctx.allowedAfterIP=false;
        assert(!InspectReputationGain(ctx,100));
        ctx.allowedAfterIP=true;
        ctx.spillover=true;
        assert((InspectReputationGain(ctx,100)==std::array<float,3>{100,100,100}));
        ctx.spillover=false;
        ctx.primary=false;
        assert((InspectReputationGain(ctx,100)==std::array<float,3>{100,100,100}));
        ctx.primary=true;
        ctx.incremental=false;
        assert((InspectReputationGain(ctx,100)==std::array<float,3>{100,100,100}));
        ctx.incremental=true;
        for (auto source : {R::Spell,R::Administrative,R::Unknown})
        {
            ctx.source=source;
            assert((InspectReputationGain(ctx,100)==std::array<float,3>{100,100,100}));
        }
        ctx.source=R::Quest;
        assert(!InspectReputationGain(ctx,std::numeric_limits<float>::max()));
        assert(!InspectReputationGain(ctx,std::numeric_limits<float>::infinity()));
    }
    std::cout << "PASS post-evaluation reputation shadow and neutral excluded sources\n";
    std::cout << "PASS approved Unbroken Soul retention, tier, repair, durability and reputation calculations\n";
    std::cout << "PASS scoped raid evidence, participant identity, replay and mixed-version refusal\n";
    std::cout << "PASS read-only milestone evidence identity, lifecycle, timestamp and raid classification\n";
    std::cout << "PASS new expansion milestone eligibility and Hardcore-only title revocation/replay policy\n";
    std::cout << "PASS Hardcore recovery threshold, durable identity, pending and delivered policy, exact nullable SQL receipt decoding\n";
}
