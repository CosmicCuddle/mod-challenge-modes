#pragma once
#include "ChallengeBuilderSelectionCode.h"
#include "ChallengeCandidateAchievementCatalogue.h"
#include <limits>

namespace NaxxChallenge::ShrineSelection
{
// Isolated value-only Stage 6 preview/consent. No Player, gossip transport,
// catalogue publisher, SQL, writer permit or enrollment authority.
// The eventual native caller must independently establish these identities,
// installed catalogue, server snapshot, admission and owner context.
struct Context
{
    std::uint32_t guid=0, account=0;
    std::uint64_t attachment=0, npc=0, menu=0;
    bool operator==(Context const&) const=default;
    bool Valid() const { return guid && account && attachment && npc && menu; }
};

inline bool SameCatalogue(Builder::Catalogue const& a, Builder::Catalogue const& b)
{
    return a.version==b.version && a.installed==b.installed && a.enabled==b.enabled &&
        a.approved==b.approved && a.published==b.published && a.permittedPrices==b.permittedPrices &&
        a.reviewedSelections==b.reviewedSelections;
}

inline bool MatchesSelection(Builder::Selection const& selection, RunSnapshot const& snapshot)
{
    if(selection.selected!=snapshot.Selected() ||
        CandidateAchievementCatalogue::HasGenericRewardCollision(snapshot)) return false;
    auto const* price=snapshot.Find(SETTING_COST_OF_LIVING);
    if(bool(price)!=selection.pricing.has_value()) return false;
    if(price && (!price->parameters.costOfLiving ||
        price->parameters.costOfLiving->quarters!=*selection.pricing)) return false;
    if(snapshot.Find(SETTING_IRON_MAN))
        for(auto const& entry:snapshot.Entries())
            if(!entry.parameters.talents.empty()) return false;
    return true;
}

// Existing isolated enrollment checks, not complete release eligibility.
// Keep item presence separate from a missing template. Only occupied slots
// are inspected; do not turn an empty slot into an equipment violation.
enum class EntryCheck { Pass, GroupOrTalents, UnknownItem, NotSelfCrafted, Quality, PriorStateUnclear };
constexpr EntryCheck CheckEntryGroup(RuleMask selected,bool grouped,bool hasTalents)
{
    return (selected & Bit(SETTING_IRON_MAN)) && (grouped || hasTalents)
        ? EntryCheck::GroupOrTalents : EntryCheck::Pass;
}
constexpr EntryCheck CheckEntryItem(RuleMask selected,bool occupied,bool templateKnown,
    bool hasSignature,bool ownCreator,bool normalOrPoor)
{
    if(!occupied) return EntryCheck::Pass;
    if(!templateKnown) return EntryCheck::UnknownItem;
    if((selected & Bit(SETTING_SELF_CRAFTED)) && (!hasSignature || !ownCreator))
        return EntryCheck::NotSelfCrafted;
    if((selected & (Bit(SETTING_ITEM_QUALITY_LEVEL)|Bit(SETTING_IRON_MAN))) && !normalOrPoor)
        return EntryCheck::Quality;
    return EntryCheck::Pass;
}
constexpr EntryCheck CheckEntryHistory(std::optional<bool> marker,bool verifiedRunAbsent)
{
    return marker && !*marker && verifiedRunAbsent ? EntryCheck::Pass : EntryCheck::PriorStateUnclear;
}

enum class Status { InvalidContext, RejectedCode, SnapshotMismatch, SequenceExhausted, Preview };
struct Result
{
    Status status;
    std::uint64_t request=0;
    Builder::Code::DecodeStatus codeStatus=Builder::Code::DecodeStatus::Rejected;
};
struct Review
{
    std::uint64_t request;
    Context context;
    std::string canonicalCode;
    Builder::Catalogue catalogue;
    RunSnapshot snapshot;
};

class Session
{
public:
    Session()=default;
    Session(Session const&)=delete;
    Session& operator=(Session const&)=delete;
    // Clear on menu/session/character invalidation. Never reset sequence.
    void Clear() { pending.reset(); }

    Result Stage(std::string_view code, Context context, Builder::Catalogue const& catalogue,
        RunSnapshot const& serverSnapshot)
    {
        Clear(); // even a failed replacement invalidates previous consent
        if(!context.Valid()) return {Status::InvalidContext};
        auto decoded=Builder::Code::Decode(code,catalogue);
        if(decoded.status!=Builder::Code::DecodeStatus::Candidate || !decoded.selection)
            return {Status::RejectedCode,0,decoded.status};
        if(!MatchesSelection(*decoded.selection,serverSnapshot))
            return {Status::SnapshotMismatch,0,decoded.status};
        if(sequence==std::numeric_limits<std::uint64_t>::max())
            return {Status::SequenceExhausted};
        pending.emplace(Review{++sequence,context,std::string(code),catalogue,serverSnapshot});
        return {Status::Preview,sequence,decoded.status};
    }

    // Read only for rendering the exact current preview. No public catalogue
    // or client-supplied reward values are accepted at confirmation.
    Review const* Preview(std::uint64_t request,Context const& context) const
    {
        return pending && request && pending->request==request &&
            pending->context==context ? &*pending : nullptr;
    }

    // Matching request is consumed before any revalidation. Returns only
    // the exact reviewed candidate; native admission and durable enrollment
    // remain separate gates. No DB write, activation or automatic retry.
    std::optional<RunSnapshot> Confirm(std::uint64_t request,Context const& context,
        Builder::Catalogue const& currentCatalogue,RunSnapshot const& currentSnapshot)
    {
        if(!pending || !request || pending->request!=request) return std::nullopt;
        auto original=std::move(*pending); Clear();
        if(!context.Valid() || original.context!=context ||
            !SameCatalogue(original.catalogue,currentCatalogue) ||
            !SameFrozenRunSnapshot(original.snapshot,currentSnapshot)) return std::nullopt;
        auto decoded=Builder::Code::Decode(original.canonicalCode,currentCatalogue);
        if(decoded.status!=Builder::Code::DecodeStatus::Candidate || !decoded.selection ||
            !MatchesSelection(*decoded.selection,currentSnapshot)) return std::nullopt;
        return std::move(original.snapshot);
    }
private:
    std::uint64_t sequence=0;
    std::optional<Review> pending;
};
}
