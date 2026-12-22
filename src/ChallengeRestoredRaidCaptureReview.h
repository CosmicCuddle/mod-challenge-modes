#ifndef NAXX_CHALLENGE_RESTORED_RAID_CAPTURE_REVIEW_H
#define NAXX_CHALLENGE_RESTORED_RAID_CAPTURE_REVIEW_H

#include "ChallengeRaidMapLifetime.h"
#include "ChallengeRestoredRaidPolicy.h"

// Numeric diagnostic correlation only. Never creates AttemptCompletion,
// character evidence, entitlement, or a persistent lockout identity.
namespace NaxxChallenge::RestoredRaidCapture
{
using namespace RaidMapLifetime;
using RestoredRaid::CreditRow;

struct Binding
{
    CreditRow credit;
    std::uint32_t stateId, expectedCreature;
};

// Evidence: owner template export 2026-12-22, pinned IP source and prior
// encounter snapshot. Horsemen spell credit originates from Mograine;
// this is NOT independent evidence that all four members were defeated.
inline constexpr Binding Onyxia{RestoredRaid::OnyxiaRows[0],0,301000};
inline constexpr std::array<Binding,15> Naxx{{
    {RestoredRaid::NaxxRows[0],6,351009},
    {RestoredRaid::NaxxRows[1],7,351007},
    {RestoredRaid::NaxxRows[2],8,351006},
    {RestoredRaid::NaxxRows[3],3,351008},
    {RestoredRaid::NaxxRows[4],4,351005},
    {RestoredRaid::NaxxRows[5],5,351020},
    {RestoredRaid::NaxxRows[6],10,351036},
    {RestoredRaid::NaxxRows[7],11,351035},
    {RestoredRaid::NaxxRows[8],12,351037},
    {RestoredRaid::NaxxRows[9],0,351028},
    {RestoredRaid::NaxxRows[10],1,351003},
    {RestoredRaid::NaxxRows[11],2,351004},
    {RestoredRaid::NaxxRows[12],9,351000},
    {RestoredRaid::NaxxRows[13],13,351018},
    {RestoredRaid::NaxxRows[14],14,351019}
}};

enum class Status { Unsupported, Incomplete, Inconsistent, Reviewed };
struct Report
{
    Status status{Status::Unsupported};
    std::uint32_t matchedMask{}, aggregateNeedsProofMask{};
};
enum class Step { Idle, Started, Credited, Finished, Restored };

constexpr Binding const* Find(Identity const& id, Detail const& d)
{
    if (id.difficulty!=2 || (id.mapId!=249 && id.mapId!=533)) return nullptr;
    auto matches=[&](Binding const& b)
    {
        return d.kind==Kind::AcceptedState ? d.bossStateId==b.stateId :
            d.kind==Kind::ExactCredit && d.encounterId==b.credit.encounterId;
    };
    if (id.mapId==249) return matches(Onyxia)?&Onyxia:nullptr;
    for (auto const& b:Naxx) if (matches(b)) return &b;
    return nullptr;
}

constexpr Report Inspect(Summary const& s,Capture const& c)
{
    auto const id=s.identity;
    if (id.difficulty!=2 || (id.mapId!=249 && id.mapId!=533))
        return {};
    auto fail=[](Status status){return Report{status,0,0};};
    if (!id.instanceId || !s.generation || c.count>CaptureLimit)
        return fail(Status::Inconsistent);
    if (c.incomplete || (s.phase!=Phase::Ready && s.phase!=Phase::Closed))
        return fail(Status::Incomplete);
    if (s.stateCount>CaptureLimit || s.creditCount>CaptureLimit ||
        s.stateCount+s.creditCount!=c.count)
        return fail(Status::Incomplete);
    auto const allowed=id.mapId==249?1u:0x7fffu;
    if ((s.initialMask&~allowed) || (!s.loaded && s.initialMask))
        return fail(Status::Inconsistent);
    std::array<Step,15> steps{};
    for (std::size_t i=0;i<steps.size();++i)
        if (s.initialMask&(1u<<i)) steps[i]=Step::Restored;
    std::uint32_t mask=s.initialMask,matched=0,aggregate=0;
    std::uint64_t states=0,credits=0;
    for (std::size_t i=0;i<c.count;++i)
    {
        auto const& row=c.records[i];
        auto const& d=row.detail;
        if (row.stamp.generation!=s.generation || row.stamp.event!=i+1)
            return fail(Status::Inconsistent);
        auto const* b=Find(id,d);
        if (!b) return fail(Status::Inconsistent);
        auto const bit=1u<<b->credit.bit;
        auto& step=steps[b->credit.bit];
        if (d.kind==Kind::AcceptedState)
        {
            ++states;
            // Exact pinned EncounterState values: NOT_STARTED=0,
            // IN_PROGRESS=1, FAIL=2, DONE=3. Other paths require review.
            if (d.newState==1 && (d.oldState==0 || d.oldState==2) && step==Step::Idle)
                step=Step::Started;
            else if (d.newState==3 && d.oldState==1 && step==Step::Credited)
            {
                step=Step::Finished;
                if (b->credit.creditType==1) aggregate|=bit;
                else matched|=bit;
            }
            else if (d.oldState==1 && (d.newState==0 || d.newState==2) && step==Step::Started)
                step=Step::Idle;
            else
                return fail(Status::Inconsistent);
        }
        else if (d.kind==Kind::ExactCredit)
        {
            ++credits;
            if (step!=Step::Started || d.encounterIndex!=b->credit.bit ||
                d.creditType!=b->credit.creditType || d.creditEntry!=b->credit.creditEntry ||
                d.rosterDifficulty!=2 || d.creatureEntry!=b->expectedCreature ||
                !d.creatureGuid || d.beforeMask!=mask || (mask&bit) || d.afterMask!=(mask|bit))
                return fail(Status::Inconsistent);
            mask=d.afterMask;
            step=Step::Credited;
        }
        else return fail(Status::Inconsistent);
    }
    if (states!=s.stateCount || credits!=s.creditCount)
        return fail(Status::Inconsistent);
    for (auto step:steps)
        if (step==Step::Started || step==Step::Credited)
            return fail(Status::Incomplete);
    return {Status::Reviewed,matched,aggregate};
}
}
#endif
