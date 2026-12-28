#include "ChallengeShrinePrivatePreview.h"
#include <cassert>
#include <iostream>
using namespace NaxxChallenge;
using namespace NaxxChallenge::ShrineSelection;
int main()
{
    static_assert(PrivateMenuId(0)==0 && PrivateMenuId(PrivateMenuSequenceMax+1)==0);
    static_assert(IsPrivateSelection(PrivateMenuId(1),PrivateConfirmOption));
    static_assert(IsPrivateSelection(PrivateMenuId(PrivateMenuSequenceMax),PrivateCancelOption));
    static_assert(!IsPrivateSelection(0xD6000001u,PrivateConfirmOption));
    static_assert(!IsPrivateSelection(PrivateMenuId(1),0));
    static_assert(PrivateMenuId(1)!=PrivateMenuId(2));
    auto const hc=Bit(SETTING_HARDCORE),slow=Bit(SETTING_SLOW_XP_GAIN);
    auto c=PrivateCatalogue(42,255,std::to_string(hc)+","+std::to_string(hc|slow)); assert(c);
    assert(c->reviewedSelections[hc] && c->reviewedSelections[hc|slow] && !c->reviewedSelections[slow]);
    for(auto bad:{"","0","01","1,","1,1","-1","256","512","1024","4294967296"," 1","1, 16","3"})
        assert(!PrivateCatalogue(42,255,bad));
    assert(!PrivateCatalogue(0,255,"1"));
    assert(!PrivateCatalogue(42,hc,"16"));
    assert(!PrivateCatalogue(42,1023,"1"));
    assert(!PrivateCatalogue(42,255,std::string(1025,'1')));
    auto decoded=Builder::Code::Decode("NXC1:42:hardcore,slow-xp:-",*c);assert(decoded.selection);
    assert(!Builder::Code::Decode("NXC1:41:hardcore:-",*c).selection);
    assert(!Builder::Code::Decode("NXC1:42:slow-xp:-",*c).selection);
    RuleSnapshot a{SETTING_HARDCORE,FindRule(SETTING_HARDCORE)->handlerVersion,{}};
    RuleSnapshot b{SETTING_SLOW_XP_GAIN,FindRule(SETTING_SLOW_XP_GAIN)->handlerVersion,{}};
    b.parameters.xpMultiplier=.5f;b.parameters.disableLevel=60;
    a.parameters.items[60]=123;a.parameters.itemRewardAmount=2;
    b.parameters.titles[60]=17;
    auto s=RunSnapshot::Create({a,b}); assert(s);
    auto lines=PrivatePreview(*decoded.selection,*s); assert(lines);
    assert(std::find(lines->begin(),lines->end(),"  Item ID at 60: 123 x2")!=lines->end());
    assert(std::find(lines->begin(),lines->end(),"  Title ID at 60: 17")!=lines->end());
    assert(std::find(lines->begin(),lines->end(),"slow-xp: XP multiplier 0.5; completion 60; handler 1")!=lines->end());
    a.parameters.achievements[60]=6300;
    auto blocked=RunSnapshot::Create({a,b});assert(blocked);
    assert(!PrivatePreview(*decoded.selection,*blocked));
    a.parameters.achievements.clear();
    for(unsigned i=2;i<90;++i) a.parameters.items[static_cast<std::uint8_t>(i)]=123;
    auto longPreview=RunSnapshot::Create({a,b});assert(longPreview);
    assert(!PrivatePreview(*decoded.selection,*longPreview));
    auto const economy=Bit(SETTING_COST_OF_LIVING);
    auto rates=CostOfLiving::ApprovedPreset.quarters;
    auto masks=std::to_string(economy)+","+std::to_string(economy|hc);
    assert(!PrivateCatalogue(42,255|economy,masks));
    assert(!PrivateCatalogue(42,255,masks,true));
    auto prices=PrivateCatalogue(42,255|economy,masks,true);assert(prices);
    for(std::size_t i=0;i<rates.size();++i)
        assert(prices->permittedPrices[i]==Builder::RateBit(rates[i]));
    auto priceCode=Builder::Code::Encode({42,economy,rates},*prices);assert(priceCode);
    auto priceChoice=Builder::Code::Decode(*priceCode,*prices);assert(priceChoice.selection);
    auto priceSnapshot=WithPrivatePricing(*priceChoice.selection,*prices,std::nullopt);assert(priceSnapshot);
    auto priceLines=PrivatePreview(*priceChoice.selection,*priceSnapshot);assert(priceLines);
    for(auto expected:{"  Riding: 2.5x","  Mounts: 2.5x","  Class training: 3x",
        "  Profession training: 2x","  Vendor purchases: 1.5x","  Flights: 2x","  Repairs: 2x"})
        assert(std::find(priceLines->begin(),priceLines->end(),expected)!=priceLines->end());
    auto mixedCode=Builder::Code::Encode({42,economy|hc,rates},*prices);assert(mixedCode);
    auto mixedChoice=Builder::Code::Decode(*mixedCode,*prices);assert(mixedChoice.selection);
    auto mixed=WithPrivatePricing(*mixedChoice.selection,*prices,RunSnapshot::Create({RuleSnapshot{SETTING_HARDCORE,1,{}}}));assert(mixed);
    assert(PrivatePreview(*mixedChoice.selection,*mixed));
    assert(!WithPrivatePricing(*mixedChoice.selection,*prices,std::nullopt));
    assert(!WithPrivatePricing(*priceChoice.selection,*prices,*mixed));
    assert(!WithPrivatePricing({42,hc,{}},*prices,std::nullopt));
    auto altered=rates;altered[6]=9;
    assert(!Builder::Code::Encode({42,economy,altered},*prices));
    RuleSnapshot otherPrice{SETTING_COST_OF_LIVING,1,{}};
    otherPrice.parameters.costOfLiving=CostOfLiving::ApprovedPreset;
    otherPrice.parameters.costOfLiving->quarters=altered;
    auto other=RunSnapshot::Create({otherPrice});assert(other);
    assert(!PrivatePreview(*priceChoice.selection,*other));
    Session review;
    Context context{1,2,3,4,5};
    auto offered=review.Stage(*priceCode,context,*prices,*priceSnapshot);assert(offered.request);
    assert(!review.Confirm(offered.request,context,*prices,*other));
    offered=review.Stage(*priceCode,context,*prices,*priceSnapshot);assert(offered.request);
    assert(review.Confirm(offered.request,context,*prices,*priceSnapshot));
    constexpr auto customLists="10,11/10/12,13/8/6/8/8,9";
    auto custom=PrivateCatalogue(42,255|economy,masks,true,customLists);assert(custom);
    for(auto bad:{"10/10/12/8/6/8","10/10/12/8/6/8/8/8","10,10/10/12/8/6/8/8",
        "11,10/10/12/8/6/8/8","11/10/12/8/6/8/8","10/10/12/8/6/8/8,21",
        "10/10/12/8/6/8/8,","10/10/12/8/6/8/08","10/10/12/8/6/8/8, 9",
        "10/10/12/8/6//8","10/10/12/8/6/8/8,4294967296"})
        assert(!PrivateCatalogue(42,255|economy,masks,true,bad));
    assert(!PrivateCatalogue(42,255,"1",false,customLists));
    auto customRates=rates;customRates[0]=11;customRates[2]=13;customRates[6]=9;
    auto customCode=Builder::Code::Encode({42,economy,customRates},*custom);assert(customCode);
    assert(!Builder::Code::Decode(*customCode,*prices).selection);
    auto customChoice=Builder::Code::Decode(*customCode,*custom);assert(customChoice.selection);
    auto customSnapshot=WithPrivatePricing(*customChoice.selection,*custom,std::nullopt);assert(customSnapshot);
    auto customLines=PrivatePreview(*customChoice.selection,*customSnapshot);assert(customLines);
    for(auto expected:{"  Riding: 2.75x","  Class training: 3.25x","  Repairs: 2.25x"})
        assert(std::find(customLines->begin(),customLines->end(),expected)!=customLines->end());
    assert(!WithPrivatePricing(*customChoice.selection,*prices,std::nullopt));
    auto changedOptions=PrivateCatalogue(42,255|economy,masks,true,"10,11/10/12,13/8/6/8/8,9,10");assert(changedOptions);
    offered=review.Stage(*customCode,context,*custom,*customSnapshot);assert(offered.request);
    assert(!review.Confirm(offered.request,context,*changedOptions,*customSnapshot));
    offered=review.Stage(*customCode,context,*custom,*customSnapshot);assert(offered.request);
    assert(review.Confirm(offered.request,context,*custom,*customSnapshot));
    assert(!review.Confirm(offered.request,context,*custom,*customSnapshot));
    // Complete image includes every allowed mask in stable numeric order.
    PrivateCatalogueImage image{*custom,{*priceSnapshot,*mixed}};
    assert(image.Valid());
    auto fromImage=image.Resolve(*customChoice.selection);assert(fromImage);
    assert(SameFrozenRunSnapshot(*fromImage,*customSnapshot));
    PrivateHistoryGuard history;
    auto missing=image;missing.templates.pop_back();
    assert(history.Observe(missing)==HistoryStatus::Invalid);
    auto reversed=image;std::reverse(reversed.templates.begin(),reversed.templates.end());
    assert(history.Observe(reversed)==HistoryStatus::Invalid);
    assert(history.Observe(image)==HistoryStatus::Initial);
    assert(history.Observe(image)==HistoryStatus::Unchanged);
    auto changedImage=image;changedImage.catalogue=*changedOptions;
    assert(history.Observe(changedImage)==HistoryStatus::ReusedVersion);
    auto changedLegacy=RuleSnapshot{SETTING_HARDCORE,1,{}};
    changedLegacy.parameters.items[60]=123;
    auto changedMixed=WithPrivatePricing(*mixedChoice.selection,*custom,RunSnapshot::Create({changedLegacy}));assert(changedMixed);
    changedImage=image;changedImage.templates[1]=*changedMixed;
    assert(history.Observe(changedImage)==HistoryStatus::ReusedVersion);
    auto skipped=image;skipped.catalogue.version+=2;
    assert(history.Observe(skipped)==HistoryStatus::OutOfSequence);
    auto successor=changedImage;++successor.catalogue.version;
    assert(history.Observe(successor)==HistoryStatus::Successor);
    assert(!successor.Resolve(*customChoice.selection));
    auto nextChoice=*customChoice.selection;++nextChoice.catalogueVersion;
    assert(successor.Resolve(nextChoice));
    assert(history.Observe(image)==HistoryStatus::OutOfSequence);
    assert(history.Observe(successor)==HistoryStatus::Unchanged);
    auto last=image;last.catalogue.version=std::numeric_limits<std::uint32_t>::max();
    PrivateHistoryGuard exhausted;
    assert(exhausted.Observe(last)==HistoryStatus::Initial);
    assert(exhausted.Observe(image)==HistoryStatus::OutOfSequence);
    auto originalBytes=PrivateImageBytes(image);assert(originalBytes);
    assert(originalBytes->starts_with("NXC-PRIVATE-IMAGE-1"));
    assert(PrivateImageBytes(image)==originalBytes);
    assert(!PrivateImageBytes(missing));
    assert(!PrivateImageBytes(reversed));
    assert(PrivateImageBytes(changedImage)!=originalBytes);
    assert(PrivateImageBytes(successor)!=originalBytes);
    auto newOptions=image;newOptions.catalogue=*changedOptions;
    assert(PrivateImageBytes(newOptions)!=originalBytes);
    std::array<std::uint8_t,32> sample{};
    sample[0]=0xab;sample[31]=0xcd;
    auto digest=PrivateDigestHex(sample);
    assert(digest=="ab"+std::string(60,'0')+"cd");
    assert(ValidPrivateDigest(digest));
    for(auto invalid:{"","AB","abc","0x1234"}) assert(!ValidPrivateDigest(invalid));
    assert(!ValidPrivateDigest(std::string(64,'0')));
    assert(!ValidPrivateDigest(std::string(64,'A')));
    assert(!ValidPrivateDigest(std::string(64,'g')));
    // Digest syntax and matching are value-only tests; actual SHA-256
    // computation uses the pinned core CryptoHash in native code.
    assert(MatchesPrivateCheckpoint(42,digest,image,digest));
    assert(!MatchesPrivateCheckpoint(0,digest,image,digest));
    assert(!MatchesPrivateCheckpoint(42,"",image,digest));
    assert(!MatchesPrivateCheckpoint(42,digest,successor,digest));
    assert(!MatchesPrivateCheckpoint(43,digest,image,digest));
    assert(!MatchesPrivateCheckpoint(42,digest,image,std::string(64,'1')));
    assert(!MatchesPrivateCheckpoint(42,digest,missing,digest));
    // Fresh process-local guard cannot bypass the independent checkpoint.
    PrivateHistoryGuard fresh;
    assert(fresh.Observe(image)==HistoryStatus::Initial);
    assert(!MatchesPrivateCheckpoint(43,digest,image,digest));
    std::cout<<"PASS exact private catalogue identity bytes and independent checkpoint refusal; no activation\n";
}
