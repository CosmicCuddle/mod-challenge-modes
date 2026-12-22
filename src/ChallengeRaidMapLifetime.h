#ifndef NAXX_CHALLENGE_RAID_MAP_LIFETIME_H
#define NAXX_CHALLENGE_RAID_MAP_LIFETIME_H

#include "ChallengeRaidCreatureLife.h"
#include <array>
#include <atomic>
#include <cstdint>
#include <limits>
#include <mutex>
#include <memory>
#include <optional>

// Process-local diagnostic identities only. Not a durable lockout identity,
// shared character writer, or proof that a native event was legitimate.
namespace NaxxChallenge::RaidMapLifetime
{
struct Identity
{
    std::uint32_t mapId, instanceId, difficulty;
    constexpr bool operator==(Identity const&) const = default;
};

class GenerationSource
{
public:
    explicit GenerationSource(std::uint64_t initial=0):last_(initial) {}
    std::uint64_t Next()
    {
        auto n=last_.load(std::memory_order_relaxed);
        while (n!=std::numeric_limits<std::uint64_t>::max())
            if (last_.compare_exchange_weak(n,n+1,std::memory_order_relaxed))
                return n+1;
        return 0; // Exhausted: never wrap or recycle an identity.
    }
private:
    std::atomic<std::uint64_t> last_;
};

enum class Phase { Pending, Ready, Closed, Invalid };
enum class Kind { AcceptedState, ExactCredit };
struct Stamp
{
    std::uint64_t generation, event;
};
// Numeric diagnostic only. Creature identifiers are captured synchronously;
// no player GUIDs, object pointers, or claims of participation/provenance.
struct HorsemanMember
{
    std::uint64_t guid{},life{};
    std::uint32_t entry{},spawn{};
    bool alive{}, registered{};
};
struct Detail
{
    Kind kind;
    std::uint32_t bossStateId{}, oldState{}, newState{};
    std::uint32_t encounterId{}, encounterIndex{}, creditType{}, creditEntry{};
    std::uint32_t rosterDifficulty{}, beforeMask{}, afterMask{};
    std::uint32_t creatureEntry{}, creatureSpawn{};
    std::uint64_t creatureGuid{};
    // Native instance slot snapshot, not a registration authority.
    std::uint64_t registeredGuid{};
    bool nativeSpawnMatch{};
    std::uint64_t creatureLife{};
    std::array<HorsemanMember,4> horsemen{};
};
struct Captured
{
    Stamp stamp;
    Detail detail;
};
inline constexpr std::size_t CaptureLimit=256;
struct Capture
{
    std::array<Captured,CaptureLimit> records{};
    std::size_t count{};
    bool incomplete{};
};
// Opt-in, process-local candidate samples only. Numeric unit identities
// stay in map-owned memory; only aggregate counts may be logged.
enum class ActivityKind : std::uint8_t
{
    Damage, Healing, IncomingDamage, PreRewardKill, PetDamage, PetHealing,
    Aura, Dispel, Interrupt, Count
};
inline constexpr std::size_t ActivityKinds=static_cast<std::size_t>(ActivityKind::Count);
inline constexpr std::size_t ActivityLimit=1024;
struct Activity
{
    ActivityKind kind;
    std::uint64_t actor{}, owner{}, target{};
    std::uint32_t actorEntry{}, targetEntry{};
    std::uint64_t registeredTarget{};
    std::uint32_t targetSpawn{};
    bool nativeSpawnMatch{};
    std::uint64_t targetLife{};
    std::int32_t healthDelta{};
    std::uint32_t spell{}, affectedSpell{}, effectIndex{}, auraType{}, before{}, after{};
};
struct ActivitySample
{
    std::uint64_t generation{}, boundaryEvent{}, ordinal{};
    Activity activity{};
};
struct ActivityCapture
{
    std::array<ActivitySample,ActivityLimit> samples{};
    std::array<std::uint64_t,ActivityKinds> counts{};
    std::uint64_t seen{};
    std::size_t count{};
    bool incomplete{}, lifeIncomplete{};
};
struct Summary
{
    Identity identity;
    std::uint64_t generation, stateCount, creditCount;
    std::uint32_t initialMask;
    bool loaded;
    Phase phase;
};

class Trace
{
public:
    Trace(Identity identity,std::uint64_t generation,bool loaded,std::uint32_t initialMask,bool activity=false)
        : summary_{identity,generation,0,0,initialMask,loaded,Phase::Pending},
          activity_(activity?std::make_unique<ActivityCapture>():nullptr)
    {
        if (!identity.mapId || !identity.instanceId || identity.difficulty>3 ||
            !generation || (!loaded && initialMask))
            summary_.phase=Phase::Invalid;
    }

    bool Ready(Identity identity,bool scriptExists,std::uint32_t actualMask)
    {
        std::lock_guard lock(mutex_);
        if (summary_.phase!=Phase::Pending || !(summary_.identity==identity) ||
            !scriptExists || actualMask!=summary_.initialMask)
        {
            if (summary_.phase!=Phase::Closed) summary_.phase=Phase::Invalid;
            capture_.incomplete=true;
            return false;
        }
        summary_.phase=Phase::Ready;
        return true;
    }

    // Legacy counter-only diagnostic API. It cannot establish a complete
    // detailed stream; mark the capture incomplete if used while ready.
    std::optional<Stamp> Observe(Identity identity,Kind kind)
    {
        std::lock_guard lock(mutex_);
        auto stamp=ObserveLocked(identity,kind);
        if (stamp) capture_.incomplete=true;
        return stamp;
    }

    std::optional<Stamp> Observe(Identity identity,Detail const& detail)
    {
        std::lock_guard lock(mutex_);
        auto stamp=ObserveLocked(identity,detail.kind);
        if (!stamp) return std::nullopt;
        if (detail.kind==Kind::ExactCredit)
        {
            if (!detail.encounterId || detail.encounterIndex>=32 || detail.creditType>1 ||
                !detail.creditEntry || detail.rosterDifficulty>3 ||
                (detail.beforeMask&(std::uint32_t{1}<<detail.encounterIndex)) ||
                detail.afterMask!=(detail.beforeMask|(std::uint32_t{1}<<detail.encounterIndex)))
            {
                capture_.incomplete=true;
                summary_.phase=Phase::Invalid;
                return std::nullopt;
            }
            // A missing creature identity is not proof that no source exists:
            // keep the observation but prevent a complete-capture claim.
            if (!detail.creatureEntry || !detail.creatureGuid)
                capture_.incomplete=true;
        }
        if (capture_.count==CaptureLimit)
        {
            capture_.incomplete=true;
            return stamp; // Counters continue, never overwrite earlier evidence.
        }
        capture_.records[capture_.count++]={*stamp,detail};
        return stamp;
    }

    // Shares the boundary lock without incrementing the existing encounter
    // sequence. This is local callback ordering, not native causal proof.
    bool ObserveActivity(Identity identity,Activity const& a)
    {
        std::lock_guard lock(mutex_);
        if (!activity_ || summary_.phase!=Phase::Ready) return false;
        auto& c=*activity_;
        auto k=static_cast<std::size_t>(a.kind);
        bool const pet=a.kind==ActivityKind::PetDamage || a.kind==ActivityKind::PetHealing;
        if (!(identity==summary_.identity) || k>=ActivityKinds || !a.actor || !a.target ||
            (pet?(!a.owner || a.owner==a.actor):a.owner!=0) ||
            c.seen==std::numeric_limits<std::uint64_t>::max())
        {
            c.incomplete=true;
            return false;
        }
        ++c.seen;
        ++c.counts[k];
        if (c.count==ActivityLimit)
        {
            c.incomplete=true;
            return false;
        }
        c.samples[c.count++]={summary_.generation,sequence_,c.seen,a};
        return true;
    }

    std::optional<ActivityCapture> SnapshotActivity() const
    {
        std::lock_guard lock(mutex_);
        if (!activity_) return std::nullopt;
        auto copy=*activity_;
        copy.incomplete |= capture_.incomplete || summary_.phase==Phase::Invalid || summary_.phase==Phase::Pending;
        copy.lifeIncomplete |= lives_.Incomplete();
        return copy;
    }

    bool ObserveCreatureLife(Identity identity,RaidCreatureLife::Key key,RaidCreatureLife::Event event)
    {
        std::lock_guard lock(mutex_);
        if (!activity_ || !(summary_.identity==identity) ||
            (summary_.phase!=Phase::Pending && summary_.phase!=Phase::Ready))
            return false;
        return lives_.Observe(key,event);
    }

    std::uint64_t CreatureLife(Identity identity,RaidCreatureLife::Key key) const
    {
        std::lock_guard lock(mutex_);
        if (!activity_ || !(summary_.identity==identity) || summary_.phase!=Phase::Ready)
            return 0;
        return lives_.Lookup(key);
    }

    Capture Snapshot() const
    {
        std::lock_guard lock(mutex_);
        return capture_;
    }

private:
    std::optional<Stamp> ObserveLocked(Identity identity,Kind kind)
    {
        if (summary_.phase==Phase::Pending)
        {
            // Initialization callbacks are not part of a ready live stream.
            return std::nullopt;
        }
        if (summary_.phase!=Phase::Ready) return std::nullopt;
        if (!(summary_.identity==identity) || sequence_==std::numeric_limits<std::uint64_t>::max())
        {
            summary_.phase=Phase::Invalid;
            capture_.incomplete=true;
            return std::nullopt;
        }
        switch(kind)
        {
            case Kind::AcceptedState: ++summary_.stateCount; break;
            case Kind::ExactCredit: ++summary_.creditCount; break;
            default: summary_.phase=Phase::Invalid;capture_.incomplete=true;return std::nullopt;
        }
        return Stamp{summary_.generation,++sequence_};
    }

public:
    void Invalidate()
    {
        std::lock_guard lock(mutex_);
        if (summary_.phase!=Phase::Closed) summary_.phase=Phase::Invalid;
        capture_.incomplete=true;
    }

    Summary Close()
    {
        std::lock_guard lock(mutex_);
        auto prior=summary_;
        if (prior.phase!=Phase::Ready && prior.phase!=Phase::Closed)
            capture_.incomplete=true;
        summary_.phase=Phase::Closed;
        return prior;
    }

private:
    mutable std::mutex mutex_;
    Capture capture_;
    Summary summary_;
    std::uint64_t sequence_{};
    std::unique_ptr<ActivityCapture> activity_;
    RaidCreatureLife::Tracker lives_;
};
}
#endif
