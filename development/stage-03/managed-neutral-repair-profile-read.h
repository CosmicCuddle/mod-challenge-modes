// CosmicCuddle — first protected repair, read-only candidate.
// For review against shared Core 44c7fb5. Not registered or activated.
// A successful profile read is NOT a writer token, quote or payment authority.
#pragma once

#include "ChallengeRunStorage.h"
#include "ManagedRepairProfileEvidence.h"
#include "ManagedNeutralRepairRead.h"
#include "Player.h"
#include "WorldSession.h"

namespace NaxxChallenge::ManagedNeutralRepair
{
using Acore::ManagedRepairProfileEvidence::Image;
using Acore::ManagedRepairProfileEvidence::Status;

// Independent schema and complete-history evidence is still required.
// Neither the native owner observation, configuration, an empty query result,
// nor this function establishes it. No production caller supplies it yet.
struct ReadPrerequisites
{
    bool stableReviewedSchema = false;
    bool completeOriginalRunAndSoulHistory = false;
};

inline Image Read(Player const* player, StoredRun const& expected,
    ReadPrerequisites const& proof)
{
    auto refused = [] { Image image; image.status = Status::Refused; return image; };
    auto const* entry = expected.snapshot.Find(SETTING_COST_OF_LIVING);
    if (!entry)
        return {}; // No substantive pricing profile from this provider.
    // Narrow first integration fixture: CoL alone, no present or historic HC.
    // Do not treat an HC run, even a failed one, as having neutral benefits.
    // Other approved combinations remain required for final release.
    if (!player || !player->GetGUID().IsPlayer() || !proof.stableReviewedSchema ||
        !proof.completeOriginalRunAndSoulHistory ||
        expected.snapshot.Selected() != Bit(SETTING_COST_OF_LIVING) ||
        !MatchesInitialStoredRun(expected.snapshot, expected.activatedAt,
            LoadResult{LoadState::Loaded, expected}) ||
        !entry->parameters.costOfLiving || !entry->parameters.costOfLiving->Valid())
        return refused();

    // Derive identity from the actual attached Player/session, not caller
    // supplied numbers or an asserted owner flag. The core verifies the
    // current callback, generation and exact retained reservation if any.
    auto const* session = player->GetSession();
    if (!session || !session->HasManagedRepairProfileOwner(player))
        return refused();
    auto const guid = player->GetGUID().GetCounter();
    auto const account = session->GetAccountId();
    if (!guid || !account)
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
    // A match verifies the expected durable image, not complete history.
    // Recheck the same owner after the synchronous fixed observation; no
    // result authorizes mutation or replaces the writer's effect-time check.
    if (!Reader::Matches(durable) || player->GetSession() != session ||
        player->GetGUID().GetCounter() != guid || session->GetAccountId() != account ||
        !session->HasManagedRepairProfileOwner(player))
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
