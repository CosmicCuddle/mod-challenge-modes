#ifndef NAXX_CHALLENGE_RAID_CREATURE_LIFE_H
#define NAXX_CHALLENGE_RAID_CREATURE_LIFE_H
#include <array>
#include <cstdint>
#include <limits>
#include <cstddef>

// Map-owned diagnostic only. No registration authority or native pointers.
// Call under the enclosing map trace lock.
namespace NaxxChallenge::RaidCreatureLife
{
struct Key
{
    std::uint64_t guid{};
    std::uint32_t spawn{},entry{};
    constexpr bool operator==(Key const&) const=default;
    constexpr bool Valid() const {return guid && spawn && entry;}
};
enum class Event { Add, Remove, BeforeRespawn, AfterRespawn };
class Tracker
{
public:
    bool Observe(Key key,Event event)
    {
        if (!key.Valid() || incomplete_) return false;
        Row* row=nullptr;
        Row* free=nullptr;
        for (auto& r:rows_)
        {
            if (r.key.guid==key.guid) row=&r;
            if (!r.key.guid && !free) free=&r;
        }
        if (event==Event::Add)
        {
            // Duplicate add is ambiguous. Never silently reuse the old life.
            if (row || !free) return Invalidate();
            *free={key,0,false};
            return Renew(*free);
        }
        if (!row || !(row->key==key)) return Invalidate();
        switch(event)
        {
            case Event::Remove:
                *row={};
                return true;
            case Event::BeforeRespawn:
                if (!row->life || row->respawning) return Invalidate();
                row->life=0;
                row->respawning=true;
                return true;
            case Event::AfterRespawn:
                if (!row->respawning || row->life) return Invalidate();
                row->respawning=false;
                return Renew(*row);
            default: return Invalidate();
        }
    }

    std::uint64_t Lookup(Key key) const
    {
        if (incomplete_ || !key.Valid()) return 0;
        for(auto const& row:rows_)
            if(row.key==key && !row.respawning) return row.life;
        return 0;
    }

    bool Incomplete() const {return incomplete_;}

private:
    struct Row {Key key{}; std::uint64_t life{}; bool respawning{};};
    bool Invalidate() {incomplete_=true;return false;}
    bool Renew(Row& row)
    {
        if (last_==std::numeric_limits<std::uint64_t>::max()) return Invalidate();
        row.life=++last_;
        return true;
    }
    std::array<Row,64> rows_{};
    std::uint64_t last_{};
    bool incomplete_{};
};
}
#endif
