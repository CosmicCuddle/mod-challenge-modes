#ifndef NAXX_CHALLENGE_RAID_MAP_LIFETIME_H
#define NAXX_CHALLENGE_RAID_MAP_LIFETIME_H

#include <atomic>
#include <cstdint>
#include <limits>
#include <mutex>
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
    Trace(Identity identity,std::uint64_t generation,bool loaded,std::uint32_t initialMask)
        : summary_{identity,generation,0,0,initialMask,loaded,Phase::Pending}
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
            return false;
        }
        summary_.phase=Phase::Ready;
        return true;
    }

    std::optional<Stamp> Observe(Identity identity,Kind kind)
    {
        std::lock_guard lock(mutex_);
        if (summary_.phase==Phase::Pending)
        {
            // Initialization callbacks are not part of a ready live stream.
            return std::nullopt;
        }
        if (summary_.phase!=Phase::Ready) return std::nullopt;
        if (!(summary_.identity==identity) || sequence_==std::numeric_limits<std::uint64_t>::max())
        {
            summary_.phase=Phase::Invalid;
            return std::nullopt;
        }
        switch(kind)
        {
            case Kind::AcceptedState: ++summary_.stateCount; break;
            case Kind::ExactCredit: ++summary_.creditCount; break;
            default: summary_.phase=Phase::Invalid;return std::nullopt;
        }
        return Stamp{summary_.generation,++sequence_};
    }

    void Invalidate()
    {
        std::lock_guard lock(mutex_);
        if (summary_.phase!=Phase::Closed) summary_.phase=Phase::Invalid;
    }

    Summary Close()
    {
        std::lock_guard lock(mutex_);
        auto prior=summary_;
        summary_.phase=Phase::Closed;
        return prior;
    }

private:
    std::mutex mutex_;
    Summary summary_;
    std::uint64_t sequence_{};
};
}
#endif
