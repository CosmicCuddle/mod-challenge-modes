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


// Exact proposed catalogue identities, not allocated or approved for live use.
struct ExpectedAchievement { uint32 id,map,icon; std::string_view name; };
static constexpr std::array<ExpectedAchievement,28> Expected{{
    {6300,4294967295u,3273,"Unbroken: Azeroth"},
    {6301,4294967295u,3274,"Unbroken: Outland"},
    {6302,4294967295u,3275,"Unbroken: Northrend"},
    {6310,409u,3819,"Hardcore: Molten Core"},
    {6311,469u,3817,"Hardcore: Blackwing Lair"},
    {6312,309u,3651,"Hardcore: Zul'Gurub"},
    {6313,509u,3681,"Hardcore: Ruins of Ahn'Qiraj"},
    {6314,531u,3677,"Hardcore: Temple of Ahn'Qiraj"},
    {6315,249u,3820,"Hardcore: Onyxia's Lair (Vanilla)"},
    {6316,533u,3258,"Hardcore: Naxxramas (Vanilla)"},
    {6317,532u,3828,"Hardcore: Karazhan"},
    {6318,534u,3639,"Hardcore: Battle for Mount Hyjal"},
    {6319,544u,3640,"Hardcore: Magtheridon's Lair"},
    {6320,548u,3658,"Hardcore: Serpentshrine Cavern"},
    {6321,550u,3284,"Hardcore: Tempest Keep"},
    {6322,564u,3663,"Hardcore: Black Temple"},
    {6323,565u,3628,"Hardcore: Gruul's Lair"},
    {6324,568u,3630,"Hardcore: Zul'Aman"},
    {6325,580u,3592,"Hardcore: Sunwell Plateau"},
    {6326,249u,3820,"Hardcore: Onyxia's Lair (Wrath)"},
    {6327,533u,3258,"Hardcore: Naxxramas (Wrath)"},
    {6328,616u,3256,"Hardcore: The Eye of Eternity"},
    {6329,615u,3254,"Hardcore: The Obsidian Sanctum"},
    {6330,603u,3848,"Hardcore: Ulduar"},
    {6331,649u,3744,"Hardcore: Trial of the Crusader"},
    {6332,624u,2351,"Hardcore: Vault of Archavon"},
    {6333,631u,4179,"Hardcore: Icecrown Citadel"},
    {6334,724u,164,"Hardcore: The Ruby Sanctum"}
}};
static constexpr std::array<std::string_view,3> TitleNames{
    "%s the Unbroken","%s the Indomitable","%s the Immortal Soul"};

// Verify native produced index records, not just raw bytes.
static bool verifyProduced(DBCFileLoader& loader, char const* fmt, uint32 id,
    uint32 stringField, std::string_view expected, uint32 numericField, uint32 expectedNumeric)
{
    uint32 count=0;
    char** index=nullptr;
    std::unique_ptr<char[]> data(loader.AutoProduceData(fmt,count,index));
    std::unique_ptr<char*[]> indices(index);
    if (!data || !index || id>=count || !index[id]) return false;
    std::unique_ptr<char[]> strings(loader.AutoProduceStrings(fmt,data.get()));
    if (!strings) return false;
    std::size_t offset=0;
    bool foundString=false,foundNumeric=false;
    for (std::size_t field=0;fmt[field];++field)
    {
        switch(fmt[field])
        {
            case 'n': case 'i': case 'f':
            {
                uint32 v{};
                std::memcpy(&v,index[id]+offset,sizeof(v));
                if (field==0 && v!=id) return false;
                if (field==numericField)
                {
                    if (v!=expectedNumeric) return false;
                    foundNumeric=true;
                }
                offset+=4; break;
            }
            case 's':
            {
                char const* v=nullptr;
                std::memcpy(&v,index[id]+offset,sizeof(v));
                if (field==stringField)
                {
                    if (!v || std::string_view(v)!=expected) return false;
                    foundString=true;
                }
                offset+=sizeof(char*); break;
            }
            case 'b': ++offset; break;
            case 'x': case 'X': case 'd': break;
            default: return false;
        }
    }
    return foundString && foundNumeric && offset==DBCFileLoader::GetFormatRecordSize(fmt);
}
static bool inspectAchievements(char const* path)
{
    DBCFileLoader loader;
    if (!loader.Load(path,Achievementfmt) || loader.GetCols()!=62 ||
        loader.GetRowSize()!=248 || loader.GetNumRows()!=29) return false;
    std::array<uint32,28> matches{};
    uint32 originals=0;
    for (uint32 i=0;i<loader.GetNumRows();++i)
    {
        auto row=loader.getRecord(i);
        auto id=row.getUInt(0);
        if (id==17) { ++originals; continue; }
        std::size_t j=0;
        while(j<Expected.size() && Expected[j].id!=id) ++j;
        if (j==Expected.size() || ++matches[j]!=1) return false;
        auto const& e=Expected[j];
        if (row.getUInt(1)!=0xffffffffu || row.getUInt(2)!=e.map ||
            row.getUInt(3) || row.getUInt(38)!=81 || row.getUInt(39) ||
            row.getUInt(40)!=161+j || row.getUInt(41) ||
            row.getUInt(42)!=e.icon || row.getUInt(60) || row.getUInt(61) ||
            std::string_view(row.getString(4))!=e.name ||
            std::string_view(row.getString(21)).empty()) return false;
        for (uint32 field=43;field<59;++field)
            if (row.getUInt(field)) return false;
    }
    if (originals!=1) return false;
    for (std::size_t j=0;j<Expected.size();++j)
        if (matches[j]!=1 || !verifyProduced(loader,Achievementfmt,Expected[j].id,
            4,Expected[j].name,38,81)) return false;
    return true;
}
static bool inspectTitles(char const* path)
{
    DBCFileLoader loader;
    if (!loader.Load(path,CharTitlesEntryfmt) || loader.GetCols()!=37 ||
        loader.GetRowSize()!=148 || loader.GetNumRows()!=4) return false;
    std::array<uint32,3> matches{};
    uint32 originals=0;
    for (uint32 i=0;i<loader.GetNumRows();++i)
    {
        auto row=loader.getRecord(i);
        auto id=row.getUInt(0);
        if (id==17) { if(row.getUInt(36)!=42) return false; ++originals; continue; }
        if (id<178 || id>180) return false;
        auto j=id-178;
        if (++matches[j]!=1 || row.getUInt(1) || row.getUInt(36)!=143+j ||
            std::string_view(row.getString(2))!=TitleNames[j] ||
            std::string_view(row.getString(19))!=TitleNames[j]) return false;
    }
    if (originals!=1) return false;
    for (uint32 j=0;j<3;++j)
        if (matches[j]!=1 || !verifyProduced(loader,CharTitlesEntryfmt,178+j,
            2,TitleNames[j],36,143+j) ||
            !verifyProduced(loader,CharTitlesEntryfmt,178+j,19,TitleNames[j],36,143+j))
            return false;
    return true;
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    if (!inspectAchievements(argv[1]) || !inspectTitles(argv[2])) return 1;
    std::cout<<"PASS native draft loader: 28 achievements, 3 titles, exact names and bits, independent restored identities, no automatic reward links\n";
}
