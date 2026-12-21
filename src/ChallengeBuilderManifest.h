#pragma once

#include "ChallengeBuilderPresets.h"
#include "ChallengeBuilderRuleCopy.h"
#include "ChallengeBuilderDifficultyDraft.h"
#include <ostream>

namespace NaxxChallenge::Builder::Manifest
{
// Sanitized development projection only. No production release can be
// produced by this function, regardless of the supplied catalogue.
inline constexpr std::array<std::string_view, CostOfLiving::CategoryCount> CategoryIds{
    "riding", "mount", "class-training", "profession-training", "vendor", "flight", "repair"
};

inline void WriteString(std::ostream& out, std::string_view value)
{
    constexpr char hex[] = "0123456789abcdef";
    out << '"';
    for (unsigned char ch : value)
    {
        if (ch == '"' || ch == '\\') out << '\\' << static_cast<char>(ch);
        else if (ch < 32 || ch >= 127)
            out << "\\u00" << hex[ch >> 4] << hex[ch & 15];
        else out << static_cast<char>(ch);
    }
    out << '"';
}

inline void WriteIds(std::ostream& out, RuleMask mask)
{
    bool first = true;
    out << '[';
    for (auto const& rule : Rules)
        if (mask & Bit(rule.slot))
        {
            if (!first) out << ',';
            WriteString(out, rule.id);
            first = false;
        }
    out << ']';
}

inline bool ExportDevelopment(std::ostream& out, Catalogue const& c, std::span<Presets::Preset const> presets = {})
{
    if (!Presets::Valid(presets,c))
        return false;

    out << "{\"schemaVersion\":4,\"status\":\"development-only\",\"catalogueVersion\":" << c.version
        << ",\"difficultyRevision\":" << Difficulty::DraftRevision
        << ",\"codeFormat\":\"NXC1\",\"maxCodeLength\":" << Code::MaxLength
        << ",\"rules\":[";
    bool first = true;
    for (auto const& rule : Rules)
        if (c.published & Bit(rule.slot))
        {
            if (!first) out << ',';
            first = false;
            out << "{\"id\":";
            WriteString(out, rule.id);
            out << ",\"category\":";
            WriteString(out, rule.category);
            out << ",\"description\":";
            WriteString(out, Copy::Description(rule));
            out << ",\"handlerVersion\":" << rule.handlerVersion << ",\"conflicts\":";
            WriteIds(out, SelectionConflicts(rule) & c.published);
            out << '}';
        }

    out << "],\"reviewedSelections\":[";
    first = true;
    for (std::size_t i = 0; i < c.reviewedSelections.size(); ++i)
        if (c.reviewedSelections[i])
        {
            if (!first) out << ',';
            WriteIds(out, static_cast<RuleMask>(i));
            first = false;
        }
    out << "],\"pricing\":";
    if (!(c.published & Bit(SETTING_COST_OF_LIVING)))
        out << "null";
    else
    {
        out << "{\"unit\":\"quarter-multiplier\",\"guildRepairsAllowed\":false,\"categories\":[";
        for (std::size_t i = 0; i < CategoryIds.size(); ++i)
        {
            if (i) out << ',';
            out << "{\"id\":";
            WriteString(out, CategoryIds[i]);
            out << ",\"allowedQuarters\":[";
            bool firstRate = true;
            for (unsigned q = CostOfLiving::MinQuarters; q <= CostOfLiving::MaxQuarters; ++q)
                if (c.permittedPrices[i] & RateBit(q))
                {
                    if (!firstRate) out << ',';
                    out << q;
                    firstRate = false;
                }
            out << "]}";
        }
        out << "]}";
    }
    out << ",\"presets\":[";
    first = true;
    for (auto const& p : presets)
    {
        if (!first) out << ',';
        first = false;
        out << "{\"id\":"; WriteString(out,p.id);
        out << ",\"name\":"; WriteString(out,p.name);
        out << ",\"revision\":" << p.revision << ",\"code\":";
        WriteString(out,*Code::Encode(p.selection,c));
        out << '}';
    }
    out << "]}\n";
    return static_cast<bool>(out);
}
}
