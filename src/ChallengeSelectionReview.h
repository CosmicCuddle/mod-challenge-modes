#ifndef NAXXRAMAS_CHALLENGE_SELECTION_REVIEW_H
#define NAXXRAMAS_CHALLENGE_SELECTION_REVIEW_H

#include "ChallengeRuleRegistry.h"
#include <span>

namespace NaxxChallenge::SelectionReview
{
// Internal, offline review only. These values are neither a public manifest
// nor a selection-code format. No Player, database, configuration loader,
// reward parameters or enrollment authority belongs to this component.
enum class Status
{
    InvalidContext,
    Empty,
    TooMany,
    UnknownRule,
    DuplicateRule,
    RegistryConflict,
    NotAvailable,
    Candidate
};

struct Context
{
    // Explicitly captured by a future trusted caller. Unknown or unsupported
    // bits are invalid rather than silently discarded. Availability is not
    // player eligibility and must never be inferred from the registry alone.
    RuleMask configured;
    RuleMask implemented;
};

struct Result
{
    Status status;
    RuleMask candidate = 0;
};

constexpr bool ValidContext(Context context)
{
    return ((context.configured | context.implemented) & ~KnownRulesMask()) == 0;
}

constexpr Result Inspect(std::span<std::string_view const> ids, Context context)
{
    if (!ValidContext(context))
        return {Status::InvalidContext};
    if (ids.empty())
        return {Status::Empty};
    if (ids.size() > Rules.size())
        return {Status::TooMany};

    RuleMask selected = 0;
    for (auto const id : ids)
    {
        auto const* rule = FindRule(id);
        if (!rule)
            return {Status::UnknownRule};
        auto const bit = Bit(rule->slot);
        if (selected & bit)
            return {Status::DuplicateRule};
        selected |= bit;
    }
    // One existing registry is the source of structural conflict rules.
    if (!ValidSelection(selected))
        return {Status::RegistryConflict};
    if (selected & ~(context.configured & context.implemented))
        return {Status::NotAvailable};
    // Candidate only: the native snapshot/asset validation, extra fixture
    // overlap checks, account/IP, lifecycle and final admission still apply.
    return {Status::Candidate, selected};
}
}
#endif
