#pragma once
#include "ChallengeStoredRun.h"
#include "ChallengeCandidateAchievementCatalogue.h"
#include <tuple>

namespace NaxxChallenge::RewardOperationPlan
{
// Domain values only. No owner token, SQL, scheduling or grant authority.
// The existing coordinator must independently prove complete ledger coverage,
// actual owner/event identity and persisted level, then recompute the plan.
enum class Kind : std::uint8_t { Title, Talent, Item, Achievement };
using Key = std::tuple<ChallengeModeSettings,std::uint8_t,Kind>;
struct Claim
{
    std::uint32_t value;
    std::uint64_t claimedAt;
    bool operator==(Claim const&) const = default;
};
using Ledger = std::map<Key,Claim>;

inline MilestoneMap const* Rewards(RuleParameters const& p,Kind kind)
{
    switch(kind)
    {
        case Kind::Title: return &p.titles;
        case Kind::Talent: return &p.talents;
        case Kind::Item: return &p.items;
        case Kind::Achievement: return &p.achievements;
    }
    return nullptr;
}

inline constexpr std::array<Kind,4> Kinds{Kind::Title,Kind::Talent,Kind::Item,Kind::Achievement};

inline bool ValidInput(StoredRun const& run,Ledger const& existing,std::uint8_t observedLevel,
    std::uint8_t durableLevel,std::uint64_t now)
{
    if(!observedLevel || !durableLevel || !run.activatedAt || now<run.activatedAt ||
        run.lifecycle.size()!=run.snapshot.Entries().size() ||
        CandidateAchievementCatalogue::HasGenericRewardCollision(run.snapshot))
        return false;
    for(auto const& entry:run.snapshot.Entries())
    {
        auto const state=run.lifecycle.find(entry.slot);
        if(state==run.lifecycle.end()) return false;
        auto const& life=state->second;
        switch(life.status)
        {
            case RuleStatus::Active:
                if(life.endedAt || life.deathLevel) return false;
                break;
            case RuleStatus::Completed:
                if(!entry.parameters.disableLevel || life.endedAt<run.activatedAt ||
                    life.endedAt>now || life.deathLevel) return false;
                break;
            case RuleStatus::Failed:
                if(entry.slot!=SETTING_HARDCORE || !life.deathLevel || !*life.deathLevel ||
                    life.endedAt<run.activatedAt || life.endedAt>now) return false;
                break;
            default: return false;
        }
        for(auto kind:Kinds)
            for(auto const& [level,value]:*Rewards(entry.parameters,kind))
                if(level<2 || !value) return false;
    }
    for(auto const& [key,claim]:existing)
    {
        auto const [slot,level,kind]=key;
        auto const* entry=run.snapshot.Find(slot);
        if(!entry || !claim.value || claim.claimedAt<run.activatedAt || claim.claimedAt>now ||
            (entry->parameters.disableLevel && level>entry->parameters.disableLevel)) return false;
        auto const* rewards=Rewards(entry->parameters,kind);
        if(!rewards) return false;
        auto const found=rewards->find(level);
        if(found==rewards->end() || found->second!=claim.value) return false;
        auto const& life=run.lifecycle.at(slot);
        if(life.status!=RuleStatus::Active && claim.claimedAt>life.endedAt) return false;
    }
    return true;
}

// All existing claims (including item claims) must be carried unchanged.
// Absence from an incomplete read never proves absence of a durable claim.
struct NonItemBatch
{
    StoredRun original;
    std::uint8_t observedLevel,durableLevel;
    std::uint64_t requestedAt;
    Ledger before,insert;
};

inline std::optional<NonItemBatch> BuildNonItemBatch(StoredRun const& run,Ledger const& existing,
    std::uint8_t observedLevel,std::uint8_t durableLevel,std::uint64_t now)
{
    if(!ValidInput(run,existing,observedLevel,durableLevel,now)) return std::nullopt;
    NonItemBatch plan{run,observedLevel,durableLevel,now,existing,{}};
    for(auto const& entry:run.snapshot.Entries())
    {
        if(run.lifecycle.at(entry.slot).status!=RuleStatus::Active) continue;
        for(auto kind:Kinds)
        {
            if(kind==Kind::Item) continue; // dedicated protected mail operation
            for(auto const& [level,value]:*Rewards(entry.parameters,kind))
            {
                Key key{entry.slot,level,kind};
                if(level>observedLevel || level>durableLevel ||
                    (entry.parameters.disableLevel && level>entry.parameters.disableLevel) ||
                    existing.contains(key)) continue;
                plan.insert.emplace(key,Claim{value,now});
            }
        }
    }
    return plan;
}

inline bool SameRun(StoredRun const& original,LoadResult const& readback)
{
    return readback.state==LoadState::Loaded && readback.run &&
        original.activatedAt==readback.run->activatedAt &&
        SameFrozenRunSnapshot(original.snapshot,readback.run->snapshot) &&
        original.lifecycle==readback.run->lifecycle &&
        original.recoveryState==readback.run->recoveryState &&
        original.recoveryReceipt==readback.run->recoveryReceipt;
}

inline bool MatchesNonItemPostimage(NonItemBatch const& plan,LoadResult const& run,Ledger const& ledger)
{
    auto expected=BuildNonItemBatch(plan.original,plan.before,plan.observedLevel,plan.durableLevel,plan.requestedAt);
    if(!expected || expected->insert!=plan.insert || !SameRun(plan.original,run)) return false;
    auto combined=plan.before;
    for(auto const& [key,claim]:plan.insert)
        if(!combined.emplace(key,claim).second) return false;
    return combined==ledger;
}

struct Completion
{
    StoredRun original;
    std::uint8_t observedLevel,durableLevel;
    std::uint64_t endedAt;
    bool beforeMailLoad;
    Ledger claims;
    RuleMask due=0,waitingClaims=0;
};

inline std::optional<Completion> BuildCompletion(StoredRun const& run,Ledger const& existing,
    std::uint8_t observedLevel,std::uint8_t durableLevel,std::uint64_t now,bool beforeMailLoad)
{
    if(!ValidInput(run,existing,observedLevel,durableLevel,now)) return std::nullopt;
    Completion plan{run,observedLevel,durableLevel,now,beforeMailLoad,existing};
    for(auto const& entry:run.snapshot.Entries())
    {
        auto const threshold=entry.parameters.disableLevel;
        if(!threshold || threshold>observedLevel || threshold>durableLevel ||
            run.lifecycle.at(entry.slot).status!=RuleStatus::Active ||
            (beforeMailLoad && !entry.parameters.items.empty())) continue;
        plan.due|=Bit(entry.slot);
        for(auto kind:Kinds)
            for(auto const& [level,value]:*Rewards(entry.parameters,kind))
                if(level<=threshold)
                {
                    auto const found=existing.find(Key{entry.slot,level,kind});
                    if(found==existing.end() || found->second.value!=value)
                        plan.waitingClaims|=Bit(entry.slot);
                }
    }
    return plan;
}

// No partial completion batch if any requested rule is waiting on claims.
// A fresh owner-bound observation can subsequently construct a new plan.
inline bool MatchesCompletionPostimage(Completion const& plan,LoadResult const& run,Ledger const& ledger)
{
    auto expected=BuildCompletion(plan.original,plan.claims,plan.observedLevel,plan.durableLevel,
        plan.endedAt,plan.beforeMailLoad);
    return expected && expected->due==plan.due && expected->waitingClaims==plan.waitingClaims &&
        plan.due && !plan.waitingClaims && ledger==plan.claims &&
        MatchesCompletionTransition(plan.original,plan.due,plan.endedAt,run);
}
}
