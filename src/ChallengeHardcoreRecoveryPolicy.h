#ifndef NAXXRAMAS_CHALLENGE_HARDCORE_RECOVERY_POLICY_H
#define NAXXRAMAS_CHALLENGE_HARDCORE_RECOVERY_POLICY_H

#include <cstdint>
#include <optional>

namespace NaxxChallenge::HardcoreRecovery
{
// Independent policy only. Callers must establish exact durable identity and
// authoritative death facts; no current character level or legacy flag suffices.
struct DeathEvidence
{
    std::uint8_t level;
    std::uint64_t diedAt;
    bool operator==(DeathEvidence const&) const = default;
};

enum class RuleLifecycle { Absent, Active, Failed, Completed };
enum class RecoveryPhase { AcceptedPending, Delivered };

struct RecoveryReceipt
{
    DeathEvidence death;
    std::uint64_t acceptedAt;
    RecoveryPhase phase;
    std::optional<std::uint64_t> deliveredAt;
    bool operator==(RecoveryReceipt const&) const = default;
};

// Exact nullable SQL shape, including the joined row's GUID. Phase numbers
// are persisted explicitly; never cast them to the C++ enum.
struct ReceiptColumns
{
    std::optional<std::uint32_t> guid;
    std::optional<std::uint32_t> level;
    std::optional<std::uint64_t> diedAt, acceptedAt;
    std::optional<std::uint32_t> phase;
    std::optional<std::uint64_t> deliveredAt;
    bool operator==(ReceiptColumns const&) const = default;
};

struct DecodedReceipt
{
    bool valid;
    std::optional<RecoveryReceipt> receipt;
};

constexpr DecodedReceipt DecodeReceipt(std::uint32_t requestedGuid, ReceiptColumns const& row)
{
    if (!requestedGuid)
        return {false, {}};
    if (!row.guid)
        return {!row.level && !row.diedAt && !row.acceptedAt && !row.phase && !row.deliveredAt, {}};
    if (*row.guid != requestedGuid || !row.level || *row.level < 11 || *row.level > 255 ||
        !row.diedAt || !*row.diedAt || !row.acceptedAt || *row.acceptedAt < *row.diedAt || !row.phase)
        return {false, {}};
    if ((*row.phase == 1 && row.deliveredAt) ||
        (*row.phase == 2 && (!row.deliveredAt || *row.deliveredAt < *row.acceptedAt)) ||
        (*row.phase != 1 && *row.phase != 2))
        return {false, {}};
    return {true, RecoveryReceipt{
        {static_cast<std::uint8_t>(*row.level), *row.diedAt}, *row.acceptedAt,
        *row.phase == 1 ? RecoveryPhase::AcceptedPending : RecoveryPhase::Delivered, row.deliveredAt}};
}

enum class State
{
    NotFailed, Invalid, PermanentDeath, EligibleGhost, AcceptedPending, Recovered
};

constexpr State Evaluate(RuleLifecycle lifecycle, std::uint64_t endedAt,
    std::optional<DeathEvidence> death, std::optional<RecoveryReceipt> receipt)
{
    if (lifecycle != RuleLifecycle::Failed)
    {
        if (lifecycle != RuleLifecycle::Absent && lifecycle != RuleLifecycle::Active &&
            lifecycle != RuleLifecycle::Completed)
            return State::Invalid;
        return (death || receipt) ? State::Invalid : State::NotFailed;
    }
    if (!death || !death->level || !death->diedAt || death->diedAt != endedAt)
        return State::Invalid;
    if (death->level <= 10)
        return receipt ? State::Invalid : State::PermanentDeath;
    if (!receipt)
        return State::EligibleGhost;
    if (receipt->death.level != death->level || receipt->death.diedAt != death->diedAt ||
        receipt->acceptedAt < death->diedAt)
        return State::Invalid;
    switch (receipt->phase)
    {
        case RecoveryPhase::AcceptedPending:
            return receipt->deliveredAt ? State::Invalid : State::AcceptedPending;
        case RecoveryPhase::Delivered:
            return receipt->deliveredAt && *receipt->deliveredAt >= receipt->acceptedAt
                ? State::Recovered : State::Invalid;
    }
    return State::Invalid;
}

// Only explicit, eligible ghost confirmation may begin the later durable
// transition. No normal resurrection is unlocked by a pending acceptance.
constexpr bool MayOffer(State state) { return state == State::EligibleGhost; }
constexpr bool MayAccept(State state, bool explicitPlayerConfirmation, bool verifiedGhostAtSpiritHealer)
{
    return MayOffer(state) && explicitPlayerConfirmation && verifiedGhostAtSpiritHealer;
}
constexpr bool RecoveryRecorded(State state) { return state == State::Recovered; }
constexpr bool BlocksFailedHardcoreResurrection(State state) { return state != State::NotFailed && state != State::Recovered; }
// Never grants resurrection or rewards; all other challenge and native gates
// still apply. Failed lifecycle remains failed permanently, even if recovered.
}
#endif
