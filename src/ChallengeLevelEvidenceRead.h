#ifndef NAXXRAMAS_CHALLENGE_LEVEL_EVIDENCE_READ_H
#define NAXXRAMAS_CHALLENGE_LEVEL_EVIDENCE_READ_H

#include "ChallengeUnbrokenSoulPolicy.h"
#include <span>
#include <string>

namespace NaxxChallenge::UnbrokenSoul
{
// Diagnostic only. Even structurally consistent rows cannot be converted
// into verified earned entitlements: no source or durable writer evidence.
struct LevelLedgerColumns
{
    std::optional<std::uint32_t> guid, level, revision;
    std::optional<std::string> ruleId;
    std::optional<std::uint64_t> activatedAt, reachedAt;
};
enum class LedgerStatus { Unavailable, Invalid, Empty, HoldForReview };
struct LedgerRead
{
    LedgerStatus status = LedgerStatus::Unavailable;
    std::uint8_t count = 0;
    std::uint8_t structurallyConsistentMask = 0;
};
inline LedgerRead InspectLevelLedger(MilestoneRewards::StoredRunContext const& run,
    std::uint32_t reviewedRevision, std::span<LevelLedgerColumns const> rows)
{
    using namespace MilestoneRewards;
    using S = LedgerStatus;
    if (!run.guid || run.guid > UINT32_MAX || run.ruleId != "hardcore" ||
        !run.activatedAt || run.observedAt < run.activatedAt ||
        (run.lifecycle != RuleLifecycle::Active && run.lifecycle != RuleLifecycle::Failed) ||
        (run.lifecycle == RuleLifecycle::Active && run.endedAt) ||
        (run.lifecycle == RuleLifecycle::Failed &&
            (!run.endedAt || run.endedAt < run.activatedAt || run.endedAt > run.observedAt)) ||
        rows.empty() || rows.size() > 3)
        return {S::Invalid};
    unsigned seen=0, consistent=0;
    for (auto const& row : rows)
    {
        if (!row.guid)
        {
            if (rows.size()==1 && !row.level && !row.revision && !row.ruleId &&
                !row.activatedAt && !row.reachedAt)
                return {S::Empty};
            return {S::Invalid};
        }
        if (!row.level || !row.revision || !row.ruleId || !row.activatedAt || !row.reachedAt)
            return {S::Invalid};
        auto const status = InspectStoredLevel(run,
            {*row.guid,*row.ruleId,*row.revision,*row.activatedAt,*row.reachedAt},
            *row.level,reviewedRevision);
        if (status == StoredEvidenceStatus::Invalid)
            return {S::Invalid};
        auto const bit=1u << ((*row.level-60)/10);
        if (seen & bit)
            return {S::Invalid};
        seen |= bit;
        if (status == StoredEvidenceStatus::StructurallyConsistent)
            consistent |= bit;
    }
    // Nonempty data always held, even if every row matches structure.
    return {S::HoldForReview,static_cast<std::uint8_t>(rows.size()),static_cast<std::uint8_t>(consistent)};
}
}
#endif
