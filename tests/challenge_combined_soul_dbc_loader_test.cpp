// Native DBCFileLoader boundary probe, synthetic fixtures only in CI.
// No worldserver, database, SpellInfo, aura application or player mutation.
#include "DBCFileLoader.h"
#include "DBCfmt.h"
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <string_view>

// Standalone test adapters for fatal diagnostics; core loader is unchanged.
// Every native assertion fails the process; never disable assertions.
std::string GetDebugInfo() { return {}; }
namespace Acore
{
[[noreturn]] void Assert(std::string_view, uint32, std::string_view,
    std::string_view, std::string_view message, std::string_view)
{
    std::cerr << "Native loader assertion: " << message << '\n';
    std::abort();
}
}

#include <array>

static constexpr std::array<uint32,4> Icons{3139,3273,3274,3275};
static constexpr std::array<std::string_view,4> Names{"Tarnished Soul","Unbroken Soul","Unbroken Soul","Unbroken Soul"};
static constexpr std::array<std::string_view,4> Ranks{"","Level 60","Level 70","Level 80"};
static bool inspect(char const* spellPath, char const* durationPath)
{
    DBCFileLoader spells, durations;
    if (!spells.Load(spellPath, SpellEntryfmt) ||
        spells.GetCols() != 234 || spells.GetRowSize() != 936 ||
        !durations.Load(durationPath, SpellDurationfmt) ||
        durations.GetCols() != 4 || durations.GetRowSize() != 16)
        return false;
    std::array<uint32,4> matches{};
    for (uint32 i=0; i<spells.GetNumRows(); ++i)
    {
        auto row=spells.getRecord(i);
        auto id=row.getUInt(0);
        if (id<90070 || id>90073) continue;
        auto tier=id-90070;
        ++matches[tier];
        if (row.getUInt(4)!=(tier ? 0x80000000u : 0x84000000u) ||
            row.getUInt(7)!=0x00100000u || row.getUInt(28)!=1 ||
            row.getUInt(40)!=21 || row.getUInt(46)!=1 || row.getUInt(49)!=1 ||
            row.getUInt(68)!=0xffffffffu || row.getUInt(71)!=6 ||
            row.getUInt(86)!=1 || row.getUInt(95)!=4 ||
            row.getUInt(133)!=Icons[tier] || row.getUInt(225)!=1 ||
            row.getUInt(80) || row.getUInt(74) || row.getUInt(72) ||
            row.getUInt(73) || row.getUInt(116) || row.getUInt(117) ||
            row.getUInt(118) || row.getUInt(131) || row.getUInt(132))
            return false;
        for (auto field : {136,137})
            if (std::string_view(row.getString(field))!=Names[tier])
                return false;
        for (auto field : {153,154})
            if (std::string_view(row.getString(field))!=Ranks[tier])
                return false;
        for (auto field : {170,171,187,188})
            if (std::string_view(row.getString(field)).empty())
                return false;
    }
    for (auto count : matches)
        if (count!=1) return false;
    uint32 durationMatches=0;
    for (uint32 i=0; i<durations.GetNumRows(); ++i)
    {
        auto row=durations.getRecord(i);
        if (row.getUInt(0)==21)
        {
            ++durationMatches;
            if (row.getUInt(1)!=0xffffffffu || row.getUInt(2) ||
                row.getUInt(3)!=0xffffffffu) return false;
        }
    }
    if (durationMatches!=1) return false;
    uint32 count=0;
    char** index=nullptr;
    std::unique_ptr<char[]> data(spells.AutoProduceData(SpellEntryfmt,count,index));
    std::unique_ptr<char*[]> indices(index);
    if (!data || !index || count<=90073) return false;
    std::unique_ptr<char[]> strings(spells.AutoProduceStrings(SpellEntryfmt,data.get()));
    if (!strings) return false;
    for (uint32 tier=0; tier<4; ++tier)
    {
        auto id=90070+tier;
        if (!index[id]) return false;
        std::size_t offset=0;
        for (std::size_t field=0; SpellEntryfmt[field]; ++field)
        {
            switch (SpellEntryfmt[field])
            {
                case 'n': case 'i': case 'f':
                    if (!field)
                    {
                        uint32 actual{};
                        std::memcpy(&actual,index[id]+offset,sizeof(actual));
                        if (actual!=id) return false;
                    }
                    offset+=4; break;
                case 's':
                {
                    char const* value=nullptr;
                    std::memcpy(&value,index[id]+offset,sizeof(value));
                    if ((field==136 || field==137) &&
                        (!value || std::string_view(value)!=Names[tier]))
                        return false;
                    if ((field==153 || field==154) &&
                        (!value || std::string_view(value)!=Ranks[tier]))
                        return false;
                    offset+=sizeof(char*); break;
                }
                case 'b': ++offset; break;
                case 'x': case 'X': case 'd': break;
                default: return false;
            }
        }
        if (offset!=DBCFileLoader::GetFormatRecordSize(SpellEntryfmt)) return false;
    }
    return true;
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    if (!inspect(argv[1],argv[2])) return 1;
    std::cout<<"PASS four Soul records, native sparse indices, localized names/ranks and permanent inert shape\n";
}
