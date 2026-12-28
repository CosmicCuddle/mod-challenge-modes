#pragma once
#include "ChallengeRunSnapshot.h"
#include "ChallengeHardcoreRecoveryPolicy.h"

namespace NaxxChallenge
{
// A sentinel row distinguishes confirmed absence from a query error.
// Confirmed absence alone does not establish enrollment eligibility.
enum class LoadState { Unavailable, Absent, Invalid, Loaded };
enum class RuleStatus { Active, Failed, Completed };

struct StoredRuleState
{
    RuleStatus status;
    std::uint64_t endedAt;
    std::optional<std::uint8_t> deathLevel = std::nullopt;
    bool operator==(StoredRuleState const&) const = default;
};

struct StoredRun
{
    RunSnapshot snapshot;
    std::uint64_t activatedAt;
    std::map<ChallengeModeSettings, StoredRuleState> lifecycle;
    // Read-only diagnostic state until the verified delivery path is wired.
    HardcoreRecovery::State recoveryState = HardcoreRecovery::State::NotFailed;
    std::optional<HardcoreRecovery::RecoveryReceipt> recoveryReceipt = std::nullopt;
};

struct LoadResult
{
    LoadState state = LoadState::Unavailable;
    std::optional<StoredRun> run;
};

// Verify the exact initial domain image after an isolated enrollment.
// Not a transaction receipt, ownership proof, or full durable readback
// (the legacy mirror, marker, claims and original writer still need proof).
inline bool MatchesInitialStoredRun(RunSnapshot const& requested,std::uint64_t activatedAt,
    LoadResult const& loaded)
{
    if(!activatedAt || loaded.state!=LoadState::Loaded || !loaded.run) return false;
    auto const& run=*loaded.run;
    if(run.activatedAt!=activatedAt || !SameFrozenRunSnapshot(requested,run.snapshot) ||
        run.lifecycle.size()!=requested.Entries().size() ||
        run.recoveryState!=HardcoreRecovery::State::NotFailed || run.recoveryReceipt)
        return false;
    for(auto const& entry:requested.Entries())
    {
        auto const it=run.lifecycle.find(entry.slot);
        if(it==run.lifecycle.end() || it->second.status!=RuleStatus::Active ||
            it->second.endedAt || it->second.deathLevel) return false;
    }
    return true;
}
// Exact isolated Hardcore death domain transition. Only the selected
// Hardcore lifecycle may change. This is not proof of original writer
// ownership, a transaction receipt, or unchanged external entitlements.
inline bool MatchesHardcoreDeathTransition(StoredRun const& before,
    HardcoreRecovery::DeathEvidence death,LoadResult const& loaded)
{
    if(!before.activatedAt || !death.level || !death.diedAt ||
        death.diedAt<before.activatedAt || !before.snapshot.Find(SETTING_HARDCORE) ||
        before.recoveryState!=HardcoreRecovery::State::NotFailed || before.recoveryReceipt ||
        loaded.state!=LoadState::Loaded || !loaded.run)
        return false;
    auto const& after=*loaded.run;
    auto const expected=HardcoreRecovery::Evaluate(HardcoreRecovery::RuleLifecycle::Failed,
        death.diedAt,death,std::nullopt);
    if(after.activatedAt!=before.activatedAt ||
        !SameFrozenRunSnapshot(before.snapshot,after.snapshot) ||
        before.lifecycle.size()!=before.snapshot.Entries().size() ||
        after.lifecycle.size()!=before.lifecycle.size() ||
        after.recoveryState!=expected || after.recoveryReceipt)
        return false;
    for(auto const& entry:before.snapshot.Entries())
    {
        auto const original=before.lifecycle.find(entry.slot);
        auto const current=after.lifecycle.find(entry.slot);
        if(original==before.lifecycle.end() || current==after.lifecycle.end()) return false;
        if(entry.slot==SETTING_HARDCORE)
        {
            if(original->second!=StoredRuleState{RuleStatus::Active,0,std::nullopt} ||
                current->second!=StoredRuleState{RuleStatus::Failed,death.diedAt,death.level})
                return false;
        }
        else if(original->second!=current->second) return false;
    }
    return true;
}

// Exact domain postimage of the original completion request. This is NOT
// an owner token, commit receipt, claim proof or permission to release a lane.
inline bool MatchesCompletionTransition(StoredRun const& before,RuleMask completing,
    std::uint64_t endedAt,LoadResult const& loaded)
{
    if(!before.activatedAt || !completing || (completing & before.snapshot.Selected())!=completing ||
        endedAt<before.activatedAt || loaded.state!=LoadState::Loaded || !loaded.run)
        return false;
    auto const& after=*loaded.run;
    if(after.activatedAt!=before.activatedAt || !SameFrozenRunSnapshot(before.snapshot,after.snapshot) ||
        before.lifecycle.size()!=before.snapshot.Entries().size() ||
        after.lifecycle.size()!=before.lifecycle.size() ||
        before.recoveryState!=after.recoveryState || before.recoveryReceipt!=after.recoveryReceipt)
        return false;
    for(auto const& entry:before.snapshot.Entries())
    {
        auto const original=before.lifecycle.find(entry.slot);
        auto const current=after.lifecycle.find(entry.slot);
        if(original==before.lifecycle.end() || current==after.lifecycle.end()) return false;
        if(completing & Bit(entry.slot))
        {
            if(!entry.parameters.disableLevel ||
                original->second!=StoredRuleState{RuleStatus::Active,0,std::nullopt} ||
                current->second!=StoredRuleState{RuleStatus::Completed,endedAt,std::nullopt})
                return false;
        }
        else if(original->second!=current->second) return false;
    }
    return true;
}

// Exact read-only recovery offer image. Pricing remains outside the old
// isolated recovery preview scope. No receipt or resurrection authority.
inline bool SameRecoveryOfferRun(StoredRun const& original,StoredRun const& current)
{
    return original.activatedAt && original.activatedAt==current.activatedAt &&
        HardcoreRecovery::MayOffer(original.recoveryState) &&
        HardcoreRecovery::MayOffer(current.recoveryState) &&
        !original.recoveryReceipt && !current.recoveryReceipt &&
        SameRecoveryPreviewSnapshot(original.snapshot,current.snapshot) &&
        original.lifecycle==current.lifecycle;
}

}
