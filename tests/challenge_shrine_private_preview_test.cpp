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
    std::cout<<"PASS private explicit catalogue, bounded complete preview, stale/conflict/overflow refusal; no activation\n";
}
