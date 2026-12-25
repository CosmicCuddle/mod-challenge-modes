#pragma once
#include "ChallengeShrineSelection.h"
#include <algorithm>

namespace NaxxChallenge::ShrineSelection
{
// Isolated menu namespace distinct from recovery D6. Must be collision
// checked against installed custom menus before real release.
inline constexpr std::uint32_t PrivateMenuPrefix=0xD7000000u;
inline constexpr std::uint32_t PrivateMenuSequenceMax=0x00FFFFFFu;
inline constexpr std::uint32_t PrivateConfirmOption=0x53480000u;
inline constexpr std::uint32_t PrivateCancelOption=0x53480001u;
constexpr std::uint32_t PrivateMenuId(std::uint32_t sequence)
{
    return sequence && sequence<=PrivateMenuSequenceMax ? PrivateMenuPrefix|sequence : 0;
}
constexpr bool IsPrivateMenu(std::uint32_t menu)
{
    return (menu&0xFF000000u)==PrivateMenuPrefix && (menu&PrivateMenuSequenceMax);
}
constexpr bool IsPrivateSelection(std::uint32_t menu,std::uint32_t option)
{
    return IsPrivateMenu(menu) && (option==PrivateConfirmOption || option==PrivateCancelOption);
}

// Seven independent canonical allowlists in registry order. Empty input
// retains the approved preset only. Each list must retain its preset value.
// No implicit ranges, floating-point conversion, duplicates or fallback.
inline std::optional<Builder::RateOptions> PrivateRateOptions(std::string_view text)
{
    Builder::RateOptions result{};
    if(text.empty())
    {
        for(std::size_t i=0;i<result.size();++i)
            result[i]=Builder::RateBit(CostOfLiving::ApprovedPreset.quarters[i]);
        return result;
    }
    if(text.size()>512) return std::nullopt;
    for(std::size_t i=0;i<result.size();++i)
    {
        auto slash=text.find('/');
        if((slash==text.npos)!=(i+1==result.size())) return std::nullopt;
        auto group=text.substr(0,slash);
        std::uint32_t previous=0;
        for(;;)
        {
            auto comma=group.find(',');
            std::uint32_t value=0;
            if(!Builder::Code::ParseUnsigned(group.substr(0,comma),value) ||
                value<=previous || !Builder::RateBit(value)) return std::nullopt;
            result[i]|=Builder::RateBit(value);
            previous=value;
            if(comma==group.npos) break;
            group.remove_prefix(comma+1);
        }
        if(!(result[i]&Builder::RateBit(CostOfLiving::ApprovedPreset.quarters[i])))
            return std::nullopt;
        if(slash!=text.npos) text.remove_prefix(slash+1);
    }
    return result;
}

// Explicit PRIVATE staff fixture only. Optional approved pricing choices are
// review-only, not a real release manifest or approval of public choices.
// The native caller independently checks every listed combination against
// current configuration, handler and asset availability.
inline std::optional<Builder::Catalogue> PrivateCatalogue(std::uint32_t version,
    RuleMask enabled, std::string_view masks, bool allowPresetPreview=false,
    std::string_view rateOptions={})
{
    auto const allowed=LegacyRulesMask | (allowPresetPreview?Bit(SETTING_COST_OF_LIVING):0u);
    if(!version || (enabled & ~allowed) || masks.empty() || masks.size()>1024)
        return std::nullopt;
    Builder::Catalogue c;
    c.version=version; c.installed=allowed; c.enabled=enabled;
    for(;;)
    {
        auto comma=masks.find(',');
        std::uint32_t mask=0;
        if(!Builder::Code::ParseUnsigned(masks.substr(0,comma),mask) ||
            !mask || (mask & ~allowed) || (mask & ~enabled) ||
            !Builder::ValidBuilderSelection(static_cast<RuleMask>(mask)) ||
            c.reviewedSelections[mask]) return std::nullopt;
        c.reviewedSelections[mask]=true;
        c.approved |= static_cast<RuleMask>(mask); // private fixture allowance only
        if(comma==masks.npos) break;
        masks.remove_prefix(comma+1);
    }
    c.published=c.approved; // private decoder input, never public publication
    if(c.published & Bit(SETTING_COST_OF_LIVING))
    {
        auto rates=PrivateRateOptions(rateOptions);
        if(!rates) return std::nullopt;
        c.permittedPrices=*rates;
    }
    else if(!rateOptions.empty()) return std::nullopt;
    return Builder::ValidCatalogue(c) ? std::optional<Builder::Catalogue>(c) : std::nullopt;
}

// Compose a pricing REVIEW snapshot from exact allowlisted code choices
// and the already validated nonpricing server snapshot. Classification
// stays server-owned. Never use this for enrollment or native payments.
inline std::optional<RunSnapshot> WithPrivatePricing(Builder::Selection const& choice,
    Builder::Catalogue const& catalogue, std::optional<RunSnapshot> const& legacy)
{
    auto const economy=Bit(SETTING_COST_OF_LIVING);
    auto const remaining=choice.selected & ~economy;
    if(!(choice.selected & economy) || !choice.pricing ||
        Builder::Inspect(choice,catalogue)!=Builder::Status::Candidate ||
        bool(remaining)!=legacy.has_value() ||
        (legacy && legacy->Selected()!=remaining)) return std::nullopt;
    std::vector<RuleSnapshot> entries;
    if(legacy) entries=legacy->Entries();
    RuleParameters p;
    p.costOfLiving=CostOfLiving::Profile{};
    p.costOfLiving->quarters=*choice.pricing;
    entries.push_back({SETTING_COST_OF_LIVING,FindRule(SETTING_COST_OF_LIVING)->handlerVersion,std::move(p)});
    auto result=RunSnapshot::Create(std::move(entries));
    if(result && CandidateAchievementCatalogue::HasGenericRewardCollision(*result)) return std::nullopt;
    return result;
}

// Exact process-local review image: all explicitly listed combinations,
// including the preset template for economy. Custom choices may change
// ONLY the seven allowed rates. No persistent release-history authority.
struct PrivateCatalogueImage
{
    Builder::Catalogue catalogue;
    std::vector<RunSnapshot> templates;

    bool Valid() const
    {
        if(!Builder::ValidCatalogue(catalogue) || templates.empty()) return false;
        std::size_t index=0;
        for(std::size_t i=0;i<catalogue.reviewedSelections.size();++i)
            if(catalogue.reviewedSelections[i])
            {
                if(index>=templates.size()) return false;
                auto const& snapshot=templates[index++];
                Builder::Selection choice{catalogue.version,static_cast<RuleMask>(i),{}};
                if(choice.selected & Bit(SETTING_COST_OF_LIVING))
                    choice.pricing=CostOfLiving::ApprovedPreset.quarters;
                if(Builder::Inspect(choice,catalogue)!=Builder::Status::Candidate ||
                    !MatchesSelection(choice,snapshot)) return false;
                if(auto const* pricing=snapshot.Find(SETTING_COST_OF_LIVING))
                {
                    auto const& p=*pricing->parameters.costOfLiving;
                    if(p.classificationRevision || !p.overrides.empty()) return false;
                }
            }
        return index==templates.size();
    }

    std::optional<RunSnapshot> Resolve(Builder::Selection const& choice) const
    {
        if(Builder::Inspect(choice,catalogue)!=Builder::Status::Candidate)
            return std::nullopt;
        for(auto const& snapshot:templates)
            if(snapshot.Selected()==choice.selected)
            {
                if(!choice.pricing)
                    return MatchesSelection(choice,snapshot)?std::optional<RunSnapshot>(snapshot):std::nullopt;
                auto entries=snapshot.Entries();
                for(auto& entry:entries)
                    if(entry.slot==SETTING_COST_OF_LIVING)
                    {
                        if(!entry.parameters.costOfLiving ||
                            entry.parameters.costOfLiving->classificationRevision ||
                            !entry.parameters.costOfLiving->overrides.empty()) return std::nullopt;
                        entry.parameters.costOfLiving->quarters=*choice.pricing;
                        auto result=RunSnapshot::Create(std::move(entries));
                        if(result && MatchesSelection(choice,*result)) return result;
                        return std::nullopt;
                    }
                return std::nullopt;
            }
        return std::nullopt;
    }
};
inline bool SamePrivateCatalogueImage(PrivateCatalogueImage const& a,PrivateCatalogueImage const& b)
{
    if(!SameCatalogue(a.catalogue,b.catalogue) || a.templates.size()!=b.templates.size())
        return false;
    for(std::size_t i=0;i<a.templates.size();++i)
        if(!SameFrozenRunSnapshot(a.templates[i],b.templates[i])) return false;
    return true;
}

// Stable identity encoding for PRIVATE reviewed images. Explicit field
// order, fixed little-endian integers, counted sequences, no struct padding,
// locale or platform-dependent text formatting. Schema tag is immutable.
// Only automatic classification (no overrides) is supported by this image.
inline std::optional<std::string> PrivateImageBytes(PrivateCatalogueImage const& image)
{
    if(!image.Valid()) return std::nullopt;
    std::string bytes="NXC-PRIVATE-IMAGE-1";
    auto put=[&](std::uint32_t n)
    {
        for(unsigned i=0;i<4;++i) bytes.push_back(static_cast<char>((n>>(i*8))&255u));
    };
    auto const& c=image.catalogue;
    put(c.version);put(c.installed);put(c.enabled);put(c.approved);put(c.published);
    for(auto n:c.permittedPrices) put(n);
    put(static_cast<std::uint32_t>(c.reviewedSelections.size()));
    for(bool b:c.reviewedSelections) put(b?1:0);
    put(static_cast<std::uint32_t>(image.templates.size()));
    for(auto const& snapshot:image.templates)
    {
        put(snapshot.Selected());put(snapshot.SchemaVersion());
        put(static_cast<std::uint32_t>(snapshot.Entries().size()));
        for(auto const& entry:snapshot.Entries())
        {
            auto const& p=entry.parameters;
            put(static_cast<std::uint32_t>(entry.slot));put(entry.handlerVersion);
            put(std::bit_cast<std::uint32_t>(p.xpMultiplier));put(p.disableLevel);
            put(p.itemRewardAmount);
            auto milestones=[&](MilestoneMap const& map)
            {
                put(static_cast<std::uint32_t>(map.size()));
                for(auto const& [level,id]:map) { put(level);put(id); }
            };
            milestones(p.titles);milestones(p.talents);milestones(p.items);milestones(p.achievements);
            put(p.costOfLiving?1:0);
            if(p.costOfLiving)
            {
                for(auto q:p.costOfLiving->quarters) put(q);
                put(p.costOfLiving->classificationRevision);
                put(static_cast<std::uint32_t>(p.costOfLiving->overrides.size()));
            }
        }
    }
    return bytes;
}

inline bool ValidPrivateDigest(std::string_view value)
{
    return value.size()==64 && std::all_of(value.begin(),value.end(),[](char c)
    { return (c>='0' && c<='9') || (c>='a' && c<='f'); }) &&
        value.find_first_not_of('0')!=value.npos;
}
inline std::string PrivateDigestHex(std::array<std::uint8_t,32> const& digest)
{
    constexpr std::string_view digits="0123456789abcdef";
    std::string result;
    result.reserve(64);
    for(auto byte:digest)
    {
        result.push_back(digits[byte>>4]);result.push_back(digits[byte&15]);
    }
    return result;
}
// Bounded private startup review transport. The supplied digest is computed
// by native CryptoHash; the offline reader independently hashes decoded bytes.
inline constexpr std::size_t PrivateExportLimit=128*1024;
inline constexpr std::size_t PrivateExportChunk=256;
inline std::optional<std::vector<std::string>> PrivateExportLines(
    std::uint32_t version,std::string_view bytes,std::string_view digest)
{
    if(!version || bytes.empty() || bytes.size()>PrivateExportLimit ||
        !ValidPrivateDigest(digest)) return std::nullopt;
    constexpr std::string_view prefix="NXC-PRIVATE-EXPORT-1";
    constexpr std::string_view digits="0123456789abcdef";
    auto const count=(bytes.size()+PrivateExportChunk-1)/PrivateExportChunk;
    std::vector<std::string> lines;
    lines.reserve(count+2);
    auto const identity=std::to_string(version)+" "+std::string(digest);
    lines.push_back(std::string(prefix)+" BEGIN "+identity+" "+
        std::to_string(bytes.size())+" "+std::to_string(count));
    for(std::size_t i=0;i<count;++i)
    {
        auto const chunk=bytes.substr(i*PrivateExportChunk,PrivateExportChunk);
        std::string hex;hex.reserve(chunk.size()*2);
        for(unsigned char byte:chunk)
        {
            hex.push_back(digits[byte>>4]);hex.push_back(digits[byte&15]);
        }
        lines.push_back(std::string(prefix)+" DATA "+identity+" "+std::to_string(i)+" "+hex);
    }
    lines.push_back(std::string(prefix)+" END "+identity);
    return lines;
}
// Both version and digest are independently supplied by a protected review
// record. Matching bytes do NOT establish that record's authority/freshness.
inline bool MatchesPrivateCheckpoint(std::uint32_t version,std::string_view expected,
    PrivateCatalogueImage const& image,std::string_view observed)
{
    return image.Valid() && version && version==image.catalogue.version &&
        ValidPrivateDigest(expected) && ValidPrivateDigest(observed) && expected==observed;
}

enum class HistoryStatus { Invalid, Initial, Unchanged, Successor, ReusedVersion, OutOfSequence };
class PrivateHistoryGuard
{
public:
    // Caller serializes access; invalid observations never advance the
    // checkpoint. Initial image is only a local fixture anchor, not approval.
    HistoryStatus Observe(PrivateCatalogueImage const& candidate)
    {
        if(!candidate.Valid()) return HistoryStatus::Invalid;
        if(!latest)
        {
            latest=candidate;
            return HistoryStatus::Initial;
        }
        auto const before=latest->catalogue.version;
        auto const after=candidate.catalogue.version;
        if(after==before)
            return SamePrivateCatalogueImage(*latest,candidate)
                ? HistoryStatus::Unchanged : HistoryStatus::ReusedVersion;
        if(before==std::numeric_limits<std::uint32_t>::max() || after!=before+1)
            return HistoryStatus::OutOfSequence;
        latest=candidate;
        return HistoryStatus::Successor;
    }
private:
    std::optional<PrivateCatalogueImage> latest;
};
inline bool AcceptedPrivateHistory(HistoryStatus status)
{
    return status==HistoryStatus::Initial || status==HistoryStatus::Unchanged ||
        status==HistoryStatus::Successor;
}

inline std::string QuarterMultiplier(std::uint8_t quarters)
{
    constexpr std::array<std::string_view,4> fraction{"",".25",".5",".75"};
    return std::to_string(quarters/4)+std::string(fraction[quarters%4])+"x";
}

// Exact values, bounded output. Refuse oversized preview instead of hiding
// some configured rewards or promising dedicated benefits not yet active.
inline std::optional<std::vector<std::string>> PrivatePreview(Builder::Selection const& choice,
    RunSnapshot const& snapshot)
{
    if(!MatchesSelection(choice,snapshot)) return std::nullopt;
    constexpr std::size_t maxLines=64, maxLine=192;
    std::vector<std::string> lines;
    auto add=[&](std::string line)
    {
        if(line.size()>maxLine || lines.size()>=maxLines) return false;
        lines.push_back(std::move(line));
        return true;
    };
    if(!add("Private Stage 6 review only - no challenge activated.") ||
        !add("Catalogue version "+std::to_string(choice.catalogueVersion)))
        return std::nullopt;
    for(auto const& entry:snapshot.Entries())
    {
        auto const* rule=FindRule(entry.slot);
        auto const& p=entry.parameters;
        if(!rule) return std::nullopt;
        if(p.costOfLiving)
        {
            auto const& profile=*p.costOfLiving;
            // Rendering is not rate authorization; the caller must use
            // the reviewed catalogue and exact resolved snapshot.
            if(!profile.Valid() || profile.classificationRevision ||
                !profile.overrides.empty()) return std::nullopt;
            constexpr std::array<std::string_view,CostOfLiving::CategoryCount> categories{
                "Riding","Mounts","Class training","Profession training","Vendor purchases","Flights","Repairs"};
            if(!add(profile.quarters==CostOfLiving::ApprovedPreset.quarters
                ? "Cost of Living - approved preset, review only; no pricing active."
                : "Cost of Living - custom settings, review only; no pricing active.")) return std::nullopt;
            for(std::size_t i=0;i<categories.size();++i)
                if(!add("  "+std::string(categories[i])+": "+QuarterMultiplier(profile.quarters[i])))
                    return std::nullopt;
            if(!add("  Copper only; pet-only and fixed Plainsrunning rite excluded.") ||
                !add("  Personal repair funds only; guild repairs blocked in approved design.") ||
                !add("  Automatic classification fixture; no installed override verification.") ||
                !add("  Payment and earned Soul discounts require shared writer integration."))
                return std::nullopt;
            continue;
        }
        char number[64];
        auto result=std::to_chars(number,number+sizeof(number),p.xpMultiplier,
            std::chars_format::general,std::numeric_limits<float>::max_digits10);
        if(result.ec!=std::errc{}) return std::nullopt;
        if(!add(std::string(rule->id)+": XP multiplier "+std::string(number,result.ptr)+
            "; completion "+(p.disableLevel?std::to_string(p.disableLevel):"no automatic completion")+
            "; handler "+std::to_string(entry.handlerVersion))) return std::nullopt;
        auto rewards=[&](std::string_view kind,MilestoneMap const& map,bool item)
        {
            for(auto const& [level,id]:map)
                if(!add("  "+std::string(kind)+" at "+std::to_string(level)+": "+std::to_string(id)+
                    (item?" x"+std::to_string(p.itemRewardAmount):""))) return false;
            return true;
        };
        if(!rewards("Title ID",p.titles,false) || !rewards("Talent points",p.talents,false) ||
            !rewards("Item ID",p.items,true) || !rewards("Achievement ID",p.achievements,false)) return std::nullopt;
        if(p.titles.empty() && p.talents.empty() && p.items.empty() && p.achievements.empty() &&
            !add("  No configured generic milestone rewards.")) return std::nullopt;
    }
    if(!add("Dedicated achievements, Soul benefits and enrollment are not activated by this preview.")) return std::nullopt;
    return lines;
}
}
