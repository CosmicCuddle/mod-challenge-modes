#pragma once
#include "ChallengeRunSnapshot.h"
#include <array>
namespace NaxxChallenge::LevelLifecycleObservation
{
// Process-local diagnostic only. Not a writer owner epoch, durable event,
// verified source, or proof of continuous restrictions.
enum class State : std::uint8_t { Missing, Active, Completed, Failed };
struct RuleImage
{
    State state=State::Missing;
    std::uint64_t endedAt=0;
    std::uint8_t deathLevel=0;
    bool operator==(RuleImage const&) const=default;
};
using Lifecycle=std::array<RuleImage,Rules.size()>;
struct Step
{
    std::uint64_t attempt;
    std::uint32_t guid, source, oldLevel, requested, observed, cap, quest;
    bool selfIssued, alive;
};
inline bool SameSnapshot(RunSnapshot const& a,RunSnapshot const& b)
{
    if(a.Selected()!=b.Selected() || a.SchemaVersion()!=b.SchemaVersion() ||
       a.Entries().size()!=b.Entries().size()) return false;
    for(std::size_t i=0;i<a.Entries().size();++i)
    {
        auto const& x=a.Entries()[i]; auto const& y=b.Entries()[i];
        auto const& p=x.parameters; auto const& q=y.parameters;
        if(x.slot!=y.slot || x.handlerVersion!=y.handlerVersion ||
            std::bit_cast<std::uint32_t>(p.xpMultiplier)!=std::bit_cast<std::uint32_t>(q.xpMultiplier) ||
            p.disableLevel!=q.disableLevel || p.itemRewardAmount!=q.itemRewardAmount ||
            p.titles!=q.titles || p.talents!=q.talents || p.items!=q.items || p.achievements!=q.achievements ||
            p.costOfLiving.has_value()!=q.costOfLiving.has_value()) return false;
        if(p.costOfLiving && (p.costOfLiving->quarters!=q.costOfLiving->quarters ||
            p.costOfLiving->classificationRevision!=q.costOfLiving->classificationRevision ||
            p.costOfLiving->overrides!=q.costOfLiving->overrides)) return false;
    }
    return true;
}
struct Preimage { Step step; std::uint64_t activation; RunSnapshot snapshot; Lifecycle states; };
struct Matched { RuleMask activeBefore=0, unchangedActive=0, completedAtBoundary=0; };
struct Postimage { Preimage observed; Matched match; };
class Trace
{
public:
    void Invalidate() { pending.reset(); post.reset(); incomplete=true; }
    bool Begin(Step const& s,std::uint64_t activation,RunSnapshot const& snapshot,Lifecycle const& states)
    {
        if(incomplete || pending || !s.attempt || s.attempt<=lastAttempt || !s.guid || !activation ||
            !s.alive || s.oldLevel!=s.observed || s.oldLevel+1!=s.requested ||
            (s.requested!=60 && s.requested!=70 && s.requested!=80) || s.requested>s.cap)
        { Invalidate(); return false; }
        post.reset(); // Only the last attempted milestone in this XP call.
        lastAttempt=s.attempt;
        pending.emplace(Preimage{s,activation,snapshot,states});
        return true;
    }
    std::optional<Matched> Finish(Step const& s,std::uint32_t phase,std::uint64_t activation,
        RunSnapshot const& snapshot,Lifecycle const& states)
    {
        if(incomplete || !pending) { Invalidate(); return std::nullopt; }
        auto before=std::move(*pending); pending.reset();
        auto const& p=before.step;
        if(p.attempt!=s.attempt || p.guid!=s.guid || p.source!=s.source || p.oldLevel!=s.oldLevel ||
            p.requested!=s.requested || p.cap!=s.cap || p.quest!=s.quest || p.selfIssued!=s.selfIssued ||
            !s.alive || before.activation!=activation || !SameSnapshot(before.snapshot,snapshot))
        { Invalidate(); return std::nullopt; }
        if(phase==2 && s.observed==s.oldLevel && before.states==states) return std::nullopt;
        if(phase!=1 || s.observed!=s.requested) { Invalidate(); return std::nullopt; }
        Matched out;
        for(std::size_t i=0;i<Rules.size();++i)
        {
            auto const& a=before.states[i]; auto const& b=states[i]; auto const slot=Rules[i].slot;
            auto const* rule=snapshot.Find(slot);
            if(!rule)
            {
                if(a.state!=State::Missing || b.state!=State::Missing) { Invalidate(); return std::nullopt; }
                continue;
            }
            if(a.state==State::Missing || b.state==State::Missing) { Invalidate(); return std::nullopt; }
            if(a.state!=State::Active)
            {
                if(a!=b) { Invalidate(); return std::nullopt; }
                continue;
            }
            if(a.endedAt || a.deathLevel) { Invalidate(); return std::nullopt; }
            out.activeBefore |= Bit(slot);
            if(a==b) out.unchangedActive |= Bit(slot);
            else if(b.state==State::Completed && b.endedAt>=activation && !b.deathLevel &&
                rule->parameters.disableLevel==s.requested)
                out.completedAtBoundary |= Bit(slot);
            else { Invalidate(); return std::nullopt; }
        }
        post.emplace(Postimage{Preimage{s,activation,snapshot,states},out});
        return out;
    }
    // Final in-memory XP write observed, not proof that an outer quest
    // reward or automation caller will retain the level after return.
    std::optional<Matched> Retained(Step const& s,std::uint64_t activation,
        RunSnapshot const& snapshot,Lifecycle const& states)
    {
        if(incomplete || pending || !post) { Invalidate(); return std::nullopt; }
        auto after=std::move(*post); post.reset();
        auto const& p=after.observed.step;
        if(p.attempt!=s.attempt || p.guid!=s.guid || p.source!=s.source ||
            p.oldLevel!=s.oldLevel || p.requested!=s.requested || p.cap!=s.cap ||
            p.quest!=s.quest || p.selfIssued!=s.selfIssued || !s.alive ||
            s.observed<s.requested || s.observed>s.cap || activation!=after.observed.activation ||
            !SameSnapshot(after.observed.snapshot,snapshot) || after.observed.states!=states)
        { Invalidate(); return std::nullopt; }
        return after.match;
    }
private:
    std::optional<Preimage> pending;
    std::optional<Postimage> post;
    std::uint64_t lastAttempt=0;
    bool incomplete=false;
};
}
