#ifndef NAXX_CHALLENGE_HORSEMEN_CAPTURE_REVIEW_H
#define NAXX_CHALLENGE_HORSEMEN_CAPTURE_REVIEW_H
#include "ChallengeRestoredRaidCaptureReview.h"

// Corroboration only. No attempt authority, actual individual death event,
// authenticated participant, or entitlement is created by these snapshots.
namespace NaxxChallenge::HorsemenCapture
{
using namespace RaidMapLifetime;
inline constexpr std::array<std::uint32_t,4> Slots{106,107,108,109};
inline constexpr std::array<std::uint32_t,4> Entries{351037,351038,351040,351039};
enum class Status { Unsupported, Incomplete, Inconsistent, Corroborated };
constexpr bool ValidMembers(std::array<HorsemanMember,4> const& members,bool alive)
{
    for (std::size_t i=0;i<members.size();++i)
    {
        auto const& m=members[i];
        if (!m.guid || !m.life || !m.spawn || m.entry!=Entries[i] || !m.registered || m.alive!=alive)
            return false;
        for (std::size_t j=0;j<i;++j)
            if (m.guid==members[j].guid || m.spawn==members[j].spawn || m.life==members[j].life)
                return false;
    }
    return true;
}
constexpr bool SameMembers(std::array<HorsemanMember,4> const& a,std::array<HorsemanMember,4> const& b)
{
    for(std::size_t i=0;i<a.size();++i)
        if(a[i].guid!=b[i].guid || a[i].spawn!=b[i].spawn ||
           a[i].entry!=b[i].entry || a[i].life!=b[i].life)
            return false;
    return true;
}
constexpr Status Inspect(Summary const& s,Capture const& c,bool lifeIncomplete)
{
    if(s.identity.mapId!=533 || s.identity.difficulty!=2) return Status::Unsupported;
    auto review=RestoredRaidCapture::Inspect(s,c);
    if(review.status==RestoredRaidCapture::Status::Inconsistent) return Status::Inconsistent;
    if(review.status!=RestoredRaidCapture::Status::Reviewed || lifeIncomplete ||
        !(review.aggregateNeedsProofMask&256u)) return Status::Incomplete;
    Detail const* start=nullptr;
    Detail const* credit=nullptr;
    for(std::size_t i=0;i<c.count;++i)
    {
        auto const& d=c.records[i].detail;
        if(d.kind==Kind::AcceptedState && d.bossStateId==12)
        {
            if(d.newState==1){start=&d;credit=nullptr;}
            else if(d.newState==3)
            {
                if(!start || !credit) return Status::Inconsistent;
                if(!ValidMembers(start->horsemen,true) || !ValidMembers(credit->horsemen,false) ||
                   !ValidMembers(d.horsemen,false)) return Status::Incomplete;
                if(!SameMembers(start->horsemen,credit->horsemen) || !SameMembers(credit->horsemen,d.horsemen))
                    return Status::Inconsistent;
                auto const& m=credit->horsemen[0];
                if(credit->creatureGuid!=m.guid || credit->creatureEntry!=m.entry ||
                   credit->creatureSpawn!=m.spawn) return Status::Inconsistent;
                return Status::Corroborated;
            }
            else {start=nullptr;credit=nullptr;}
        }
        else if(d.kind==Kind::ExactCredit && d.encounterId==1009)
            credit=&d;
    }
    return Status::Incomplete;
}
}
#endif
