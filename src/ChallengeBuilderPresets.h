#pragma once
#include "ChallengeBuilderSelectionCode.h"
#include <span>

namespace NaxxChallenge::Builder::Presets
{
// Named development presets are exact reviewed selections, never permissions.
// Stable IDs are independent of display labels; revision is immutable metadata.
struct Preset
{
    std::string_view id, name;
    std::uint32_t revision;
    Selection selection;
};
inline constexpr std::size_t MaxPresets = 64;
constexpr bool ValidId(std::string_view id)
{
    if (id.empty() || id.size() > 64 || id.front() < 'a' || id.front() > 'z')
        return false;
    for (char ch : id)
        if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-'))
            return false;
    return true;
}
constexpr bool ValidName(std::string_view name)
{
    if (name.empty() || name.size() > 80 || name.front() == ' ' || name.back() == ' ')
        return false;
    for (char ch : name)
        if (ch < 32 || ch > 126) return false;
    return true;
}
inline bool Valid(std::span<Preset const> presets, Catalogue const& c)
{
    if (!ValidCatalogue(c) || presets.size() > MaxPresets) return false;
    for (std::size_t i = 0; i < presets.size(); ++i)
    {
        auto const& p = presets[i];
        if (!ValidId(p.id) || !ValidName(p.name) || !p.revision ||
            !Code::Encode(p.selection,c))
            return false;
        for (std::size_t j = 0; j < i; ++j)
            if (p.id == presets[j].id || p.name == presets[j].name)
                return false;
    }
    return true;
}
}
