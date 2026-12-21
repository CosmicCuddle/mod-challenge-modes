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

static bool inspect(char const* spellPath, char const* durationPath)
{
    DBCFileLoader spells, durations;
    if (!spells.Load(spellPath, SpellEntryfmt) ||
        spells.GetCols() != 234 || spells.GetRowSize() != 936 ||
        !durations.Load(durationPath, SpellDurationfmt) ||
        durations.GetCols() != 4 || durations.GetRowSize() != 16)
        return false;
    uint32 matches = 0;
    for (uint32 i = 0; i < spells.GetNumRows(); ++i)
    {
        auto row = spells.getRecord(i);
        if (row.getUInt(0) != 90070)
            continue;
        ++matches;
        if (row.getUInt(4) != 0x84000000u || row.getUInt(7) != 0x00100000u ||
            row.getUInt(40) != 21 || row.getUInt(71) != 6 || row.getUInt(86) != 1 ||
            row.getUInt(95) != 4 || row.getUInt(133) != 3139 ||
            row.getUInt(49) != 1 || row.getUInt(80) != 0 || row.getUInt(74) != 0 ||
            row.getUInt(72) || row.getUInt(73) || row.getUInt(116) ||
            std::string_view(row.getString(136)) != "Tarnished Soul" ||
            std::string_view(row.getString(137)) != "Tarnished Soul")
            return false;
    }
    if (matches != 1)
        return false;
    uint32 durationMatches = 0;
    for (uint32 i = 0; i < durations.GetNumRows(); ++i)
    {
        auto row = durations.getRecord(i);
        if (row.getUInt(0) == 21)
        {
            ++durationMatches;
            if (row.getUInt(1) != 0xffffffffu || row.getUInt(2) != 0 ||
                row.getUInt(3) != 0xffffffffu)
                return false;
        }
    }
    if (durationMatches != 1)
        return false;

    // Exercise the native sparse ID index and production of localized strings.
    uint32 count = 0;
    char** index = nullptr;
    std::unique_ptr<char[]> data(spells.AutoProduceData(SpellEntryfmt, count, index));
    std::unique_ptr<char*[]> indices(index);
    if (!data || !index || count <= 90070 || !index[90070])
        return false;
    std::unique_ptr<char[]> strings(spells.AutoProduceStrings(SpellEntryfmt, data.get()));
    if (!strings)
        return false;
    std::size_t offset = 0;
    for (std::size_t field = 0; SpellEntryfmt[field]; ++field)
    {
        switch (SpellEntryfmt[field])
        {
            case 'n': case 'i': case 'f':
            {
                if (field == 0)
                {
                    uint32 id{};
                    std::memcpy(&id, index[90070] + offset, sizeof(id));
                    if (id != 90070)
                        return false;
                }
                offset += 4;
                break;
            }
            case 's':
            {
                char const* value = nullptr;
                std::memcpy(&value, index[90070] + offset, sizeof(value));
                if ((field == 136 || field == 137) &&
                    (!value || std::string_view(value) != "Tarnished Soul"))
                    return false;
                offset += sizeof(char*);
                break;
            }
            case 'b': ++offset; break;
            case 'x': case 'X': case 'd': break;
            default: return false;
        }
    }
    return offset == DBCFileLoader::GetFormatRecordSize(SpellEntryfmt);
}

int main(int argc, char** argv)
{
    if (argc != 3)
        return 2;
    if (!inspect(argv[1], argv[2]))
        return 1;
    std::cout << "PASS native DBCFileLoader candidate raw shape, duration, sparse ID index and name strings\n";
}
