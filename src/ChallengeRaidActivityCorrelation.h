#ifndef NAXX_CHALLENGE_RAID_ACTIVITY_CORRELATION_H
#define NAXX_CHALLENGE_RAID_ACTIVITY_CORRELATION_H
#include "ChallengeRestoredRaidCaptureReview.h"

// Diagnostic correlation only: a later credit GUID is not proof of a
// registered hostile target, actual role, attachment, or legitimate activity.
namespace NaxxChallenge::RaidActivityCorrelation
{
using namespace RaidMapLifetime;
using RestoredRaidCapture::Status;
struct Window
{
    std::uint64_t start{}, credit{}, done{}, creature{};
    std::uint32_t entry{};
    std::uint64_t startRegistered{},creditRegistered{};
    std::uint32_t spawn{};
    bool spawnMatch{};
    std::uint64_t life{};
};
struct Report
{
    Status status{Status::Unsupported};
    std::array<std::uint64_t,15> directCandidates{};
    std::uint64_t unresolved{};
    std::array<std::uint64_t,15> registeredCandidates{};
    std::array<std::uint64_t,15> nativeSpawnCandidates{};
    std::array<std::uint64_t,15> lifeCandidates{};
};

// Only source-reviewed native ObjectData slots in restored IP40b101f4.
// State IDs, encounter bits and ObjectData keys are distinct namespaces.
// Missing mapping means unresolved; never infer a key from a boss state.
constexpr std::optional<std::uint32_t> RegistrationSlot(Identity const& id, std::uint32_t encounter)
{
    if (id.difficulty!=2) return std::nullopt;
    if (id.mapId==249 && encounter==895) return 0u;
    if (id.mapId!=533) return std::nullopt;
    switch(encounter)
    {
        case 1007: return 104u;
        case 1008: return 105u;
        case 1010: return 100u;
        case 1013: return 103u;
        case 1014: return 110u;
        case 1015: return 111u;
        default: return std::nullopt;
    }
}

inline Report Inspect(Summary const& s,Capture const& c,ActivityCapture const& a)
{
    auto const review=RestoredRaidCapture::Inspect(s,c);
    auto fail=[](Status status){Report result;result.status=status;return result;};
    if (review.status!=Status::Reviewed) return fail(review.status);
    if (a.incomplete || a.count>ActivityLimit || a.seen!=a.count)
        return fail(Status::Incomplete);

    std::array<Window,15> windows{};
    for (std::size_t i=0;i<c.count;++i)
    {
        auto const& row=c.records[i];
        auto const& d=row.detail;
        auto const* binding=RestoredRaidCapture::Find(s.identity,d);
        if (!binding) return fail(Status::Inconsistent);
        auto& w=windows[binding->credit.bit];
        if (d.kind==Kind::AcceptedState)
        {
            if (d.newState==1) w=Window{row.stamp.event,0,0,0,0,d.registeredGuid,0,0,false,0};
            else if (d.newState==3) w.done=row.stamp.event;
            else w=Window{}; // prior failed attempt discarded
        }
        else
        {
            w.credit=row.stamp.event;
            w.creature=d.creatureGuid;
            w.entry=d.creatureEntry;
            w.creditRegistered=d.registeredGuid;
            w.spawn=d.creatureSpawn;
            w.spawnMatch=d.nativeSpawnMatch;
            w.life=d.creatureLife;
        }
    }

    Report result;
    result.status=Status::Reviewed;
    std::array<std::uint64_t,ActivityKinds> counted{};
    std::uint64_t previousBoundary=0;
    for (std::size_t i=0;i<a.count;++i)
    {
        auto const& row=a.samples[i];
        auto const& d=row.activity;
        auto const k=static_cast<std::size_t>(d.kind);
        bool const pet=d.kind==ActivityKind::PetDamage || d.kind==ActivityKind::PetHealing;
        if (row.generation!=s.generation || row.ordinal!=i+1 ||
            row.boundaryEvent<previousBoundary || row.boundaryEvent>c.count ||
            k>=ActivityKinds || !d.actor || !d.target ||
            (pet?(!d.owner || d.owner==d.actor):d.owner!=0))
            return fail(Status::Inconsistent);
        previousBoundary=row.boundaryEvent;
        ++counted[k];
        // Narrow direct-target candidate: no generic raid healing, incoming
        // damage, support, add or Horsemen membership inferred from proximity.
        bool const direct=(d.kind==ActivityKind::Damage || d.kind==ActivityKind::PetDamage)
            ? d.healthDelta<0 : d.kind==ActivityKind::PreRewardKill;
        unsigned matches=0, index=0;
        if (direct)
            for (unsigned bit=0;bit<windows.size();++bit)
            {
                auto const& w=windows[bit];
                if (!(review.matchedMask&(1u<<bit)) || !w.start || !w.credit || !w.done ||
                    row.boundaryEvent<w.start || row.boundaryEvent>=w.credit ||
                    d.target!=w.creature || d.targetEntry!=w.entry) continue;
                ++matches;index=bit;
            }
        if (matches==1)
        {
            ++result.directCandidates[index];
            auto const& w=windows[index];
            auto const encounter=s.identity.mapId==249?895u:1001u+index;
            if (RegistrationSlot(s.identity,encounter) && w.startRegistered==w.creature &&
                w.creditRegistered==w.creature && d.registeredTarget==w.creature)
                ++result.registeredCandidates[index];
            // Independent corroboration from native BossAI spawn registration.
            // Not a live identity token or continuous registration proof.
            if (w.spawn && w.spawnMatch && d.nativeSpawnMatch && d.targetSpawn==w.spawn)
            {
                ++result.nativeSpawnCandidates[index];
                if (!a.lifeIncomplete && w.life && d.targetLife==w.life)
                    ++result.lifeCandidates[index];
            }
        }
        else ++result.unresolved;
    }
    if (counted!=a.counts) return fail(Status::Inconsistent);
    return result;
}
}
#endif
