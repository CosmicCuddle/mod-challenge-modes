#pragma once
#include <cstdint>
namespace NaxxChallenge::NaturalLevelEvidence
{
enum class Origin { Unknown, ReviewedXP, Administrative, Restoration };
enum class Status { Invalid, Hold, NotEligible, Candidate };
struct Transition
{
    std::uint32_t guid, oldLevel, requestedLevel, observedLevel, effectiveCap;
    std::uint64_t ownerEpoch, observedOwnerEpoch, event, observedEvent;
    Origin origin;
    bool provenanceVerified, accepted, orderingVerified, uninterrupted;
};
constexpr Status Inspect(Transition const& t)
{
    if(!t.guid || !t.ownerEpoch || !t.event || !t.oldLevel ||
        t.oldLevel>=255 || t.requestedLevel!=t.oldLevel+1 ||
        t.effectiveCap>255 || !t.effectiveCap)
        return Status::Invalid;
    if(t.origin==Origin::Administrative || t.origin==Origin::Restoration)
        return Status::NotEligible;
    if(t.origin!=Origin::ReviewedXP || !t.provenanceVerified ||
        !t.orderingVerified || !t.uninterrupted)
        return Status::Hold;
    if(t.ownerEpoch!=t.observedOwnerEpoch || t.event!=t.observedEvent)
        return Status::Hold;
    if(!t.accepted)
        return t.observedLevel==t.oldLevel ? Status::NotEligible : Status::Hold;
    if(t.observedLevel!=t.requestedLevel || t.requestedLevel>t.effectiveCap)
        return Status::Hold;
    return Status::Candidate;
}
}
