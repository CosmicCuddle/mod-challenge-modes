// CosmicCuddle — first protected repair, read-only candidate.
// For review against shared Core 536fb7f. Not registered or activated.
// A successful profile read is NOT a writer token, quote or payment authority.
#pragma once

#include "ChallengeRunStorage.h"
#include "ManagedRepairProfileEvidence.h"
#include "ManagedNeutralRepairRead.h"

namespace NaxxChallenge::ManagedNeutralRepair
{
using Acore::ManagedRepairProfileEvidence::Image;
using Acore::ManagedRepairProfileEvidence::Status;

// The existing shared owner path must independently establish these facts.
// Neither configuration, an empty query result, nor this function establishes
// them. No production caller currently supplies them.
struct ReadPrerequisites
{
    bool exactOwnerContext = false;
    bool stableReviewedSchema = false;
    bool completeOriginalRunAndSoulHistory = false;
};

inline Image Read(std::uint32_t guid, std::uint32_t account,
    StoredRun const& expected, ReadPrerequisites const& proof)
{
    auto refused = [] { Image image; image.status = Status::Refused; return image; };
    auto const* entry = expected.snapshot.Find(SETTING_COST_OF_LIVING);
    if (!entry)
        return {}; // No substantive pricing profile from this provider.
    // Narrow first integration fixture: CoL alone, no present or historic HC.
    // Do not treat an HC run, even a failed one, as having neutral benefits.
    // Other approved combinations remain required for final release.
    if (!guid || !account || !proof.exactOwnerContext || !proof.stableReviewedSchema ||
        !proof.completeOriginalRunAndSoulHistory ||
        expected.snapshot.Selected() != Bit(SETTING_COST_OF_LIVING) ||
        !MatchesInitialStoredRun(expected.snapshot, expected.activatedAt,
            LoadResult{LoadState::Loaded, expected}) ||
        !entry->parameters.costOfLiving || !entry->parameters.costOfLiving->Valid())
        return refused();

    auto const& profile = *entry->parameters.costOfLiving;
    using Reader = Acore::CharacterWriteOrdering::ManagedNeutralRepairRead;
    Reader::Expected durable;
    durable.guid = guid;
    durable.account = account;
    durable.activatedAt = expected.activatedAt;
    durable.schema = expected.snapshot.SchemaVersion();
    durable.handler = entry->handlerVersion;
    durable.classificationRevision = profile.classificationRevision;
    durable.xpMultiplierBits = std::bit_cast<std::uint32_t>(entry->parameters.xpMultiplier);
    durable.itemRewardAmount = entry->parameters.itemRewardAmount;
    durable.quarters = profile.quarters;
    for (auto const& o : profile.overrides)
        durable.overrides.push_back({static_cast<std::uint8_t>(o.kind), o.npcEntry,
            o.offerId, static_cast<std::uint8_t>(o.category), o.reason});

    // The fixed core reader alone owns its reviewed read-observation
    // accounting and metadata preflight. No public raw SQL exemption.
    // A match verifies the expected durable image, not the independent
    // owner or complete-history prerequisites above.
    if (!Reader::Matches(durable))
        return refused();

    Image image;
    image.status = Status::VerifiedNeutral;
    image.guid = guid;
    image.account = account;
    image.activatedAt = expected.activatedAt;
    image.schema = expected.snapshot.SchemaVersion();
    image.handler = entry->handlerVersion;
    image.classificationRevision = profile.classificationRevision;
    image.quarters = durable.quarters;
    for (auto const& o : durable.overrides)
        image.overrides.push_back({o.kind, o.npcEntry, o.offer, o.category, o.reason});
    return image;
}
}
