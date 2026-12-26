// CosmicCuddle — first protected repair, read-only candidate.
// For review against shared Core 839902a. Not registered, compiled or activated.
// A successful profile read is NOT a writer token, quote or payment authority.
#pragma once

#include "ChallengeRunStorage.h"
#include "ManagedRepairProfileEvidence.h"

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
    auto const& q = profile.quarters;
    // A single read verifies the complete expected durable profile, original
    // account/run identity, committed marker and absence of conflicting history.
    // The reviewed stable schema and complete historical coverage are separate
    // prerequisites, not inferred from COUNT, empty ledgers or this predicate.
    auto sql = StringFormat(
        "SELECT COUNT(*) FROM characters c JOIN naxx_challenge_run h ON h.guid=c.guid "
        "JOIN naxx_challenge_rule r ON r.guid=h.guid "
        "JOIN naxx_challenge_cost_profile p ON p.guid=h.guid AND p.rule_id=r.rule_id "
        "WHERE c.guid={} AND c.account={} AND h.activated_at={} AND h.schema_version={} "
        "AND r.rule_id='cost-of-living' AND r.handler_version={} AND r.status='active' "
        "AND r.ended_at IS NULL AND r.xp_multiplier_bits={} AND r.disable_level=0 "
        "AND r.item_reward_amount={} AND p.riding_quarters={} AND p.mount_quarters={} "
        "AND p.class_quarters={} AND p.profession_quarters={} AND p.vendor_quarters={} "
        "AND p.flight_quarters={} AND p.repair_quarters={} "
        "AND (SELECT COUNT(*) FROM naxx_challenge_rule WHERE guid=c.guid)=1 "
        "AND (SELECT COUNT(*) FROM character_settings WHERE guid=c.guid "
        "AND source='naxx-challenge-enrolled' AND data='1')=1 "
        "AND (SELECT COUNT(*) FROM character_settings WHERE guid=c.guid "
        "AND source='naxx-challenge-enrolled')=1 "
        "AND (SELECT COUNT(*) FROM naxx_challenge_cost_override WHERE guid=c.guid)={}",
        guid, account, expected.activatedAt, expected.snapshot.SchemaVersion(),
        entry->handlerVersion, std::bit_cast<std::uint32_t>(entry->parameters.xpMultiplier),
        entry->parameters.itemRewardAmount, unsigned(q[0]), unsigned(q[1]), unsigned(q[2]),
        unsigned(q[3]), unsigned(q[4]), unsigned(q[5]), unsigned(q[6]),
        profile.overrides.size());

    // Profile::Valid has already checked canonical ordering, exact keys,
    // bounds and narrow ASCII reason strings (no SQL quoting characters).
    for (auto const& o : profile.overrides)
        sql += StringFormat(
            " AND EXISTS (SELECT 1 FROM naxx_challenge_cost_override WHERE guid=c.guid "
            "AND revision={} AND entry_count={} AND offer_kind={} AND npc_entry={} "
            "AND offer_id={} AND category={} AND BINARY reason=BINARY '{}')",
            profile.classificationRevision, profile.overrides.size(), unsigned(o.kind),
            o.npcEntry, o.offerId, unsigned(o.category), o.reason);

    // No missing-table fallback: exact reviewed schema is mandatory before
    // constructing the data query. Uncertain history refuses, never zeroes a boon.
    for (auto table : {"naxx_challenge_milestone", "naxx_challenge_reward_claim",
        "naxx_challenge_hardcore_death", "naxx_challenge_hardcore_recovery",
        "naxx_challenge_level_evidence", "naxx_challenge_raid_evidence",
        "naxx_challenge_semi_pending", "naxx_challenge_semi_pending_item"})
        sql += StringFormat(" AND NOT EXISTS (SELECT 1 FROM {} WHERE guid=c.guid)", table);

    auto result = CharacterDatabase.Query(sql);
    if (!result || result->GetRowCount()!=1 || result->Fetch()[0].IsNull() ||
        result->Fetch()[0].Get<std::uint64_t>()!=1)
        return refused();

    Image image;
    image.status = Status::VerifiedNeutral;
    image.guid = guid;
    image.account = account;
    image.activatedAt = expected.activatedAt;
    image.schema = expected.snapshot.SchemaVersion();
    image.handler = entry->handlerVersion;
    image.classificationRevision = profile.classificationRevision;
    image.quarters = q;
    for (auto const& o : profile.overrides)
        image.overrides.push_back({static_cast<std::uint8_t>(o.kind), o.npcEntry,
            o.offerId, static_cast<std::uint8_t>(o.category), o.reason});
    return image;
}
}
