#ifndef NAXXRAMAS_CHALLENGE_UNBROKEN_SOUL_POLICY_H
#define NAXXRAMAS_CHALLENGE_UNBROKEN_SOUL_POLICY_H

#include "ChallengeMilestoneRewardPolicy.h"
#include "ChallengeCostOfLivingPolicy.h"
#include <cmath>
#include <limits>

namespace NaxxChallenge::UnbrokenSoul
{
// Owner-approved 20 December 2026. No stacking of expansion tiers.
// These calculations do not establish an entitlement or apply native effects.
enum class Tier : std::uint8_t { None, Level60, Level70, Level80 };
struct Benefits
{
    std::uint32_t durabilityReduction, repairReduction, reputationIncrease;
    constexpr bool operator==(Benefits const&) const = default;
};
constexpr std::optional<Benefits> ApprovedBenefits(Tier tier)
{
    switch (tier)
    {
        case Tier::None: return Benefits{0,0,0};
        case Tier::Level60: return Benefits{5,2,1};
        case Tier::Level70: return Benefits{10,4,2};
        case Tier::Level80: return Benefits{15,6,3};
    }
    return std::nullopt;
}

struct EarnedLevel
{
    MilestoneRewards::StoredEventIdentity identity;
    std::uint32_t level;
    // Independently verified original level event AND durable entitlement.
    // A structurally valid ledger row, current level, aura, purchase or
    // achievement alone cannot supply this provenance.
    bool verifiedEarnedEntitlement;
};
enum class SelectionStatus { Invalid, HoldForReview, Verified };
struct Selection
{
    SelectionStatus status;
    Tier tier;
};
template <std::size_t N>
constexpr Selection SelectTier(MilestoneRewards::StoredRunContext const& run,
    std::uint32_t reviewedRevision, bool durableRunVerified,
    std::array<EarnedLevel,N> const& levels)
{
    using namespace MilestoneRewards;
    using S = SelectionStatus;
    if (N > 3 || !run.guid || run.guid > UINT32_MAX || run.ruleId != "hardcore" ||
        !run.activatedAt || run.observedAt < run.activatedAt ||
        (run.lifecycle != RuleLifecycle::Active && run.lifecycle != RuleLifecycle::Failed))
        return {S::Invalid,Tier::None};
    if ((run.lifecycle == RuleLifecycle::Active && run.endedAt) ||
        (run.lifecycle == RuleLifecycle::Failed &&
            (!run.endedAt || run.endedAt < run.activatedAt || run.endedAt > run.observedAt)))
        return {S::Invalid,Tier::None};
    bool uncertain = !durableRunVerified || !reviewedRevision;
    unsigned seen = 0;
    Tier tier = Tier::None;
    for (auto const& row : levels)
    {
        auto status = InspectStoredLevel(run,row.identity,row.level,reviewedRevision);
        if (status == StoredEvidenceStatus::Invalid)
            return {S::Invalid,Tier::None};
        auto const index = (row.level - 60) / 10;
        auto const bit = 1u << index;
        if (seen & bit)
            return {S::Invalid,Tier::None};
        seen |= bit;
        if (status != StoredEvidenceStatus::StructurallyConsistent || !row.verifiedEarnedEntitlement)
        {
            uncertain = true;
            continue;
        }
        auto const candidate = static_cast<Tier>(index+1);
        if (candidate > tier)
            tier = candidate;
    }
    // Uncertain data never grants a tier or deletes history. Caller must
    // hold reconciliation rather than interpret None as revocation.
    return uncertain ? Selection{S::HoldForReview,Tier::None} : Selection{S::Verified,tier};
}

// Only live active Hardcore can accrue another milestone. Existing verified
// pre-death entitlements remain usable after failure, independent of recovery.
constexpr bool MayEarn(MilestoneRewards::LevelEvidence const& evidence,
    HardcoreRecovery::RuleLifecycle currentLifecycle)
{
    return currentLifecycle == HardcoreRecovery::RuleLifecycle::Active &&
        MilestoneRewards::MayRecordLevel(evidence);
}

// Native source observations are deliberately weaker than earned evidence.
// Numeric sources correspond to the pinned PlayerXPSource enum. The legacy
// GiveXP entry point supplies 255, not a guessed quest or creature source.
enum class XPStepStatus { NotMilestone, Invalid, HoldForReview, Candidate };
struct XPStepObservation
{
    std::uint32_t source, oldLevel, newLevel, effectiveCap, requiredXP;
    std::uint64_t availableXP;
    bool livingActiveHardcore;
};
constexpr XPStepStatus InspectXPStep(XPStepObservation const& e)
{
    using S = XPStepStatus;
    if (!e.oldLevel || e.oldLevel >= 255 || e.newLevel != e.oldLevel+1 ||
        e.newLevel > e.effectiveCap || !e.requiredXP || e.availableXP < e.requiredXP)
        return S::Invalid;
    if (!MilestoneRewards::IsExpansionLevel(e.newLevel))
        return S::NotMilestone;
    if (!e.livingActiveHardcore || (e.source != 0 && e.source != 1 && e.source != 3))
        return S::HoldForReview;
    return S::Candidate;
}
// Candidate never establishes continuous qualification, IP permission at
// commit, earned source legitimacy, lifecycle ordering or a durable receipt.
// Dungeon finder, battleground and unknown sources remain observations for
// review; this does not decide their eventual reward eligibility.

// Apply the existing Cost of Living quote FIRST. Reject its overflow/funding
// refusal rather than allowing a boon to rescue an otherwise invalid quote.
// Guild-funded repairs never receive a personal boon; preserve existing rules.
constexpr std::optional<std::uint32_t> QuoteRepair(
    Tier tier, CostOfLiving::Profile const* profile, bool guildFunded,
    std::uint32_t nativeCopper, std::uint32_t cap)
{
    auto const benefit = ApprovedBenefits(tier);
    auto const base = CostOfLiving::QuoteRepairCopper(profile,guildFunded,nativeCopper,cap);
    if (!benefit || !base)
        return std::nullopt;
    if (guildFunded || !*base || !benefit->repairReduction)
        return base;
    auto const discounted = std::uint64_t(*base) * (100-benefit->repairReduction) / 100;
    return static_cast<std::uint32_t>(discounted ? discounted : 1);
}

// Candidate stable identities from the existing raid proposal; this is not
// approval of the installed encounter catalogue or achievement allocation.
struct RaidKey { std::string_view key; std::uint32_t expansion; };
inline constexpr std::array<RaidKey,25> RaidKeys{{
    {"molten-core",0},{"blackwing-lair",0},{"zulgurub",0},
    {"ruins-of-ahnqiraj",0},{"temple-of-ahnqiraj",0},{"onyxia-vanilla",0},{"naxxramas-vanilla",0},
    {"karazhan",1},{"hyjal",1},{"magtheridons-lair",1},{"serpentshrine-cavern",1},
    {"tempest-keep-eye",1},{"black-temple",1},{"gruuls-lair",1},{"zulaman",1},{"sunwell-plateau",1},
    {"onyxia-wotlk",2},{"naxxramas-wotlk",2},{"eye-of-eternity",2},{"obsidian-sanctum",2},
    {"ulduar",2},{"trial-of-the-crusader",2},{"vault-of-archavon",2},{"icecrown-citadel",2},{"ruby-sanctum",2}
}};
struct EarnedRaid
{
    MilestoneRewards::StoredEventIdentity identity;
    MilestoneRewards::StoredRaidIdentity raid;
    bool verifiedEarnedEntitlement;
};
struct RaidSelection { SelectionStatus status; std::uint32_t count; };
template <std::size_t N>
constexpr RaidSelection SelectRaidCount(MilestoneRewards::StoredRunContext const& run,
    std::uint32_t reviewedRevision, bool durableRunVerified, bool completeLedgerVerified,
    std::array<EarnedRaid,N> const& rows)
{
    using namespace MilestoneRewards;
    using S = SelectionStatus;
    auto context=SelectTier(run,reviewedRevision,durableRunVerified,std::array<EarnedLevel,0>{});
    if (N>RaidKeys.size() || context.status==S::Invalid)
        return {S::Invalid,0};
    bool uncertain=context.status!=S::Verified || !completeLedgerVerified;
    std::uint32_t seen=0;
    for (auto const& row : rows)
    {
        std::size_t i=0;
        while (i<RaidKeys.size() && RaidKeys[i].key!=row.raid.raidKey) ++i;
        if (i==RaidKeys.size())
            return {S::HoldForReview,0};
        auto bit=std::uint32_t{1}<<i;
        if (seen & bit || row.raid.expansion!=RaidKeys[i].expansion)
            return {S::Invalid,0};
        seen |= bit;
        auto status=InspectStoredRaid(run,row.identity,row.raid,reviewedRevision,
            RaidKeys[i].key,RaidKeys[i].expansion);
        if (status==StoredEvidenceStatus::Invalid)
            return {S::Invalid,0};
        if (status!=StoredEvidenceStatus::StructurallyConsistent || !row.verifiedEarnedEntitlement)
            uncertain=true;
    }
    return uncertain ? RaidSelection{S::HoldForReview,0} : RaidSelection{S::Verified,static_cast<std::uint32_t>(N)};
}
namespace RaidSelectionChecks
{
using namespace MilestoneRewards;
constexpr StoredRunContext active{1,"hardcore",10,RuleLifecycle::Active,0,100};
constexpr StoredRunContext failed{1,"hardcore",10,RuleLifecycle::Failed,80,100};
constexpr EarnedRaid mc{{1,"hardcore",1,10,50},{"molten-core",0,{1}},true};
constexpr EarnedRaid vanilla{{1,"hardcore",1,10,60},{"naxxramas-vanilla",0,{2}},true};
constexpr EarnedRaid wrath{{1,"hardcore",1,10,70},{"naxxramas-wotlk",2,{3}},true};
static_assert(SelectRaidCount(active,1,true,true,std::array{mc}).count==1);
static_assert(SelectRaidCount(failed,1,true,true,std::array{vanilla,wrath}).count==2);
static_assert(SelectRaidCount(active,1,true,true,std::array{mc,mc}).status==SelectionStatus::Invalid);
static_assert(SelectRaidCount(active,1,true,false,std::array{mc}).status==SelectionStatus::HoldForReview);
static_assert(SelectRaidCount(active,2,true,true,std::array{mc}).status==SelectionStatus::HoldForReview);
static_assert(SelectRaidCount(active,1,false,true,std::array{mc}).status==SelectionStatus::HoldForReview);
static_assert(SelectRaidCount(active,1,true,true,std::array{EarnedRaid{mc.identity,mc.raid,false}}).status==SelectionStatus::HoldForReview);
}

// Owner-approved isolated raid benefit, 24 December 2026.
// Count must come from distinct authenticated permanent raid entitlements,
// not achievement presence, current level, or an unverified database count.
constexpr std::optional<std::uint32_t> RaidRepairBasisPoints(std::uint32_t verifiedDistinctRaids)
{
    if (verifiedDistinctRaids > 25)
        return std::nullopt;
    return verifiedDistinctRaids * 20;
}

// Separate dormant calculator: no existing caller or level-only quote changed.
// Apply combined discount once after accepted Cost of Living pricing.
constexpr std::optional<std::uint32_t> QuoteRepairWithRaids(
    Tier tier, std::uint32_t verifiedDistinctRaids,
    CostOfLiving::Profile const* profile, bool guildFunded,
    std::uint32_t nativeCopper, std::uint32_t cap)
{
    auto const benefit = ApprovedBenefits(tier);
    auto const raid = RaidRepairBasisPoints(verifiedDistinctRaids);
    auto const base = CostOfLiving::QuoteRepairCopper(profile,guildFunded,nativeCopper,cap);
    if (!benefit || !raid || !base)
        return std::nullopt;
    if (guildFunded || !*base)
        return base;
    auto const total = benefit->repairReduction * 100 + *raid;
    auto const discounted = std::uint64_t(*base) * (10000-total) / 10000;
    return static_cast<std::uint32_t>(discounted ? discounted : 1);
}
static_assert(RaidRepairBasisPoints(7)==140);
static_assert(RaidRepairBasisPoints(16)==320);
static_assert(RaidRepairBasisPoints(25)==500);
static_assert(!RaidRepairBasisPoints(26));
static_assert(QuoteRepairWithRaids(Tier::Level60,7,nullptr,false,10000,100000)==9660);
static_assert(QuoteRepairWithRaids(Tier::Level70,16,nullptr,false,10000,100000)==9280);
static_assert(QuoteRepairWithRaids(Tier::Level80,25,nullptr,false,10000,100000)==8900);
static_assert(QuoteRepairWithRaids(Tier::Level80,25,nullptr,false,1,100000)==1);
static_assert(QuoteRepairWithRaids(Tier::Level80,25,nullptr,false,0,100000)==0);
static_assert(QuoteRepairWithRaids(Tier::Level80,25,nullptr,true,10000,100000)==10000);
static_assert(!QuoteRepairWithRaids(Tier::Level80,26,nullptr,false,10000,100000));
static_assert(!QuoteRepairWithRaids(Tier::Level80,25,nullptr,false,100001,100000));

// Compose both selectors against the SAME authenticated run observation.
// A held result is not a neutral quote or permission to revoke benefits.
// This remains a pure candidate, not a charge or entitlement reader.
template <std::size_t L, std::size_t R>
constexpr std::optional<std::uint32_t> QuoteVerifiedRepair(
    MilestoneRewards::StoredRunContext const& run, std::uint32_t reviewedRevision,
    bool durableRunVerified, bool completeLevelLedgerVerified, bool completeRaidLedgerVerified,
    std::array<EarnedLevel,L> const& levels, std::array<EarnedRaid,R> const& raids,
    CostOfLiving::Profile const* profile, bool guildFunded,
    std::uint32_t nativeCopper, std::uint32_t cap)
{
    auto const level=SelectTier(run,reviewedRevision,durableRunVerified,levels);
    auto const raid=SelectRaidCount(run,reviewedRevision,durableRunVerified,completeRaidLedgerVerified,raids);
    if (!completeLevelLedgerVerified || level.status!=SelectionStatus::Verified ||
        raid.status!=SelectionStatus::Verified)
        return std::nullopt;
    return QuoteRepairWithRaids(level.tier,raid.count,profile,guildFunded,nativeCopper,cap);
}
namespace VerifiedRepairChecks
{
using namespace RaidSelectionChecks;
constexpr std::array levels{EarnedLevel{{1,"hardcore",1,10,40},60,true}};
constexpr std::array raids{mc,vanilla};
static_assert(QuoteVerifiedRepair(active,1,true,true,true,levels,raids,nullptr,false,10000,100000)==9760);
static_assert(QuoteVerifiedRepair(failed,1,true,true,true,levels,raids,nullptr,false,10000,100000)==9760);
static_assert(!QuoteVerifiedRepair(active,1,true,false,true,levels,raids,nullptr,false,10000,100000));
static_assert(!QuoteVerifiedRepair(active,1,true,true,false,levels,raids,nullptr,false,10000,100000));
static_assert(!QuoteVerifiedRepair(active,1,false,true,true,levels,raids,nullptr,false,10000,100000));
static_assert(!QuoteVerifiedRepair(active,2,true,true,true,levels,raids,nullptr,false,10000,100000));
static_assert(!QuoteVerifiedRepair(active,1,true,true,true,levels,std::array{mc,mc},nullptr,false,10000,100000));
static_assert(QuoteVerifiedRepair(active,1,true,true,true,levels,raids,nullptr,true,10000,100000)==10000);
static_assert(QuoteVerifiedRepair(active,1,true,true,true,std::array<EarnedLevel,0>{},std::array<EarnedRaid,0>{},nullptr,false,10000,100000)==10000);
}

// Read-only comparison of hypothetical tiers at the actual repair-price
// boundary. Refuse inconsistent baseline rather than silently double-scale.
// No output from this helper is an entitlement or an authorized charge.
constexpr std::optional<std::array<std::uint32_t,3>> InspectRepairQuotes(
    CostOfLiving::Profile const* profile, bool guildFunded,
    std::uint32_t nativeCopper, std::uint32_t actualCopper, std::uint32_t cap)
{
    auto const baseline = QuoteRepair(Tier::None,profile,guildFunded,nativeCopper,cap);
    if (!baseline || *baseline != actualCopper)
        return std::nullopt;
    std::array<std::uint32_t,3> result{};
    for (std::size_t i=0; i<result.size(); ++i)
    {
        auto const quote = QuoteRepair(static_cast<Tier>(i+1),profile,guildFunded,nativeCopper,cap);
        if (!quote)
            return std::nullopt;
        result[i]=*quote;
    }
    return result;
}

enum class DurabilitySource { OrdinaryPercentage, HardcoreRecovery, FixedPoints, ScriptedOrUnknown };
// Only use at a verified percentage-loss boundary, BEFORE native rounding.
// The native minimum-one, protective auras, and broken-item logic stay native.
inline std::optional<double> AdjustPercentageLoss(Tier tier, DurabilitySource source, double loss)
{
    auto const benefit = ApprovedBenefits(tier);
    if (!benefit || !std::isfinite(loss) || loss < 0.0 || loss > 1.0)
        return std::nullopt;
    if (source != DurabilitySource::OrdinaryPercentage || !benefit->durabilityReduction)
        return loss;
    return loss * (100-benefit->durabilityReduction) / 100.0;
}

// Native source tags in the isolated observation patch. A healer callback
// alone cannot distinguish ordinary resurrection from deliberate recovery.
// Hold every healer observation neutral until exact recovery identity exists.
constexpr DurabilitySource ClassifyObservedDurabilitySource(std::uint32_t source)
{
    return source==1 || source==2 ? DurabilitySource::OrdinaryPercentage :
        source==3 ? DurabilitySource::HardcoreRecovery : DurabilitySource::ScriptedOrUnknown;
}

inline std::optional<std::array<double,3>> InspectDurabilityLoss(std::uint32_t source, double nativeLoss)
{
    std::array<double,3> result{};
    for (std::size_t i=0; i<result.size(); ++i)
    {
        auto const value=AdjustPercentageLoss(static_cast<Tier>(i+1),
            ClassifyObservedDurabilitySource(source),nativeLoss);
        if (!value)
            return std::nullopt;
        result[i]=*value;
    }
    return result;
}

enum class ReputationSource { Quest, Creature, Spell, Administrative, Unknown };
struct ReputationContext
{
    ReputationSource source;
    bool allowedAfterIP, incremental, primary, spillover;
};
// Call only AFTER existing contextual IP veto/modifiers. Nullopt means denied
// or invalid; zero and negative changes remain exactly as provided. Native
// realm rates, rounding, caps and final standing veto remain authoritative.
inline std::optional<float> AdjustReputation(Tier tier, ReputationContext const& context, float amount)
{
    auto const benefit = ApprovedBenefits(tier);
    if (!benefit || !context.allowedAfterIP || !std::isfinite(amount))
        return std::nullopt;
    if (!context.incremental || !context.primary || context.spillover || amount <= 0.0f ||
        (context.source != ReputationSource::Quest && context.source != ReputationSource::Creature) ||
        !benefit->reputationIncrease)
        return amount;
    auto const result = double(amount) * (100+benefit->reputationIncrease) / 100.0;
    if (result > std::numeric_limits<float>::max())
        return std::nullopt;
    return static_cast<float>(result);
}

// Observation only: positive primary quest/creature amounts after the
// existing evaluation hooks. Every other permitted source is neutral.
// A later native cap, rounding or veto can still prevent actual gain.
inline std::optional<std::array<float,3>> InspectReputationGain(
    ReputationContext const& context, float evaluatedAmount)
{
    std::array<float,3> result{};
    for (std::size_t i=0; i<result.size(); ++i)
    {
        auto const value=AdjustReputation(static_cast<Tier>(i+1),context,evaluatedAmount);
        if (!value)
            return std::nullopt;
        result[i]=*value;
    }
    return result;
}

}
#endif
