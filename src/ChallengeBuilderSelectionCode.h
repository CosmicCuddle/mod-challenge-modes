#pragma once
#include "ChallengeBuilderCatalogue.h"
#include <charconv>
#include <string>

namespace NaxxChallenge::Builder::Code
{
// Provisional development format, not a released ABI. Stable textual IDs,
// ASCII only, canonical registry order, no authority or hidden parameters.
// NXC1:<catalogue version>:<comma-separated IDs>:<seven quarters or ->
inline constexpr std::size_t MaxLength = 192;
inline constexpr std::string_view Prefix = "NXC1:";

inline bool ParseUnsigned(std::string_view input, std::uint32_t& value)
{
    if (input.empty() || input.size() > 10 ||
        (input.size() > 1 && input.front() == '0'))
        return false;
    for (auto c : input)
        if (c < '0' || c > '9')
            return false;
    auto result = std::from_chars(input.data(), input.data() + input.size(), value);
    return result.ec == std::errc{} && result.ptr == input.data() + input.size();
}

inline std::optional<std::string> Encode(Selection const& s, Catalogue const& c)
{
    if (Inspect(s, c) != Status::Candidate)
        return std::nullopt;
    std::string result(Prefix);
    result += std::to_string(s.catalogueVersion);
    result += ':';
    bool first = true;
    for (auto const& rule : Rules)
        if (s.selected & Bit(rule.slot))
        {
            if (!first) result += ',';
            result += rule.id;
            first = false;
        }
    result += ':';
    if (!s.pricing)
        result += '-';
    else
        for (std::size_t i = 0; i < s.pricing->size(); ++i)
        {
            if (i) result += ',';
            result += std::to_string((*s.pricing)[i]);
        }
    if (result.size() > MaxLength)
        return std::nullopt;
    return result;
}

// No partial selection escapes a failure. Syntax and policy are independent.
enum class DecodeStatus { Oversized, UnsupportedFormat, Malformed, Rejected, Candidate };
struct DecodeResult
{
    DecodeStatus status;
    std::optional<Selection> selection{};
    std::optional<Status> policy{};
};

inline DecodeResult Decode(std::string_view input, Catalogue const& c)
{
    if (input.size() > MaxLength)
        return {DecodeStatus::Oversized};
    if (!input.starts_with(Prefix))
        return {DecodeStatus::UnsupportedFormat};
    auto rest = input.substr(Prefix.size());
    auto split = rest.find(':');
    Selection s{};
    if (split == rest.npos || !ParseUnsigned(rest.substr(0, split), s.catalogueVersion))
        return {DecodeStatus::Malformed};
    rest.remove_prefix(split + 1);
    split = rest.find(':');
    if (split == rest.npos || split == 0)
        return {DecodeStatus::Malformed};
    auto ids = rest.substr(0, split);
    auto rates = rest.substr(split + 1);
    while (true)
    {
        auto comma = ids.find(',');
        auto const* rule = FindRule(ids.substr(0, comma));
        if (!rule || (s.selected & Bit(rule->slot)))
            return {DecodeStatus::Malformed};
        s.selected |= Bit(rule->slot);
        if (comma == ids.npos) break;
        ids.remove_prefix(comma + 1);
    }

    if (rates != "-")
    {
        Quarters values{};
        for (std::size_t i = 0; i < values.size(); ++i)
        {
            auto comma = rates.find(',');
            bool const last = i + 1 == values.size();
            std::uint32_t value = 0;
            if ((comma == rates.npos) != last ||
                !ParseUnsigned(rates.substr(0, comma), value) || value > 255)
                return {DecodeStatus::Malformed};
            values[i] = static_cast<std::uint8_t>(value);
            if (!last) rates.remove_prefix(comma + 1);
        }
        s.pricing = values;
    }
    auto policy = Inspect(s, c);
    if (policy != Status::Candidate)
        return {DecodeStatus::Rejected, {}, policy};
    // Require exact canonical representation (including ID order).
    auto canonical = Encode(s, c);
    if (!canonical || *canonical != input)
        return {DecodeStatus::Malformed};
    return {DecodeStatus::Candidate, s, policy};
}
}
