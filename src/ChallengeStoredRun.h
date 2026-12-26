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
}
