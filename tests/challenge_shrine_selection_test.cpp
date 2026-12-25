#include "ChallengeShrineSelection.h"
#include <cassert>
#include <iostream>

using namespace NaxxChallenge;
using namespace NaxxChallenge::ShrineSelection;

int main()
{
    // Match the existing manual isolated entry checks for every valid
    // selection and all combinations of observed equipment/group facts.
    for(RuleMask mask=1;mask<=KnownRulesMask();++mask)
    {
        if(!ValidSelection(mask)) continue;
        for(unsigned bits=0;bits<32;++bits)
        {
            bool occupied=bits&1,known=bits&2,signature=bits&4,own=bits&8,quality=bits&16;
            EntryCheck expected=EntryCheck::Pass;
            if(occupied && !known) expected=EntryCheck::UnknownItem;
            else if(occupied && (mask&Bit(SETTING_SELF_CRAFTED)) && (!signature || !own))
                expected=EntryCheck::NotSelfCrafted;
            else if(occupied && (mask&(Bit(SETTING_ITEM_QUALITY_LEVEL)|Bit(SETTING_IRON_MAN))) && !quality)
                expected=EntryCheck::Quality;
            assert(CheckEntryItem(mask,occupied,known,signature,own,quality)==expected);
        }
        for(unsigned bits=0;bits<4;++bits)
            assert(CheckEntryGroup(mask,bits&1,bits&2)==
                ((mask&Bit(SETTING_IRON_MAN)) && bits ? EntryCheck::GroupOrTalents:EntryCheck::Pass));
    }
    for(auto marker:{std::optional<bool>{},std::optional<bool>{false},std::optional<bool>{true}})
        for(bool absent:{false,true})
            assert(CheckEntryHistory(marker,absent)==
                (marker && !*marker && absent?EntryCheck::Pass:EntryCheck::PriorStateUnclear));
    Builder::Catalogue c;
    c.version=42;
    c.installed=c.enabled=c.approved=c.published=KnownRulesMask();
    c.permittedPrices.fill(Builder::AllowedRateBits);
    for(std::size_t i=0;i<c.reviewedSelections.size();++i)
        c.reviewedSelections[i]=Builder::ValidBuilderSelection(static_cast<RuleMask>(i));
    Context context{12,34,56,78,90};
    RuleSnapshot hc{SETTING_HARDCORE,FindRule(SETTING_HARDCORE)->handlerVersion,{}};
    RuleSnapshot slow{SETTING_SLOW_XP_GAIN,FindRule(SETTING_SLOW_XP_GAIN)->handlerVersion,{}};
    slow.parameters.xpMultiplier=.5f;
    auto s=RunSnapshot::Create({hc,slow}); assert(s);
    auto code=Builder::Code::Encode({42,s->Selected(),{}},c); assert(code);
    Session session;
    auto staged=session.Stage(*code,context,c,*s);
    assert(staged.status==Status::Preview && staged.request);
    auto const* preview=session.Preview(staged.request,context);
    assert(preview && SameFrozenRunSnapshot(preview->snapshot,*s));
    auto confirmed=session.Confirm(staged.request,context,c,*s);
    assert(confirmed && SameFrozenRunSnapshot(*confirmed,*s));
    assert(!session.Confirm(staged.request,context,c,*s));
    auto next=session.Stage(*code,context,c,*s); assert(next.request>staged.request);
    assert(!session.Confirm(staged.request,context,c,*s));
    assert(session.Preview(next.request,context));
    assert(session.Stage("invalid",context,c,*s).status==Status::RejectedCode);
    assert(!session.Preview(next.request,context));
    for(unsigned i=0;i<5;++i)
    {
        auto changed=context;
        switch(i){case 0:++changed.guid;break;case 1:++changed.account;break;
            case 2:++changed.attachment;break;case 3:++changed.npc;break;case 4:++changed.menu;break;}
        auto offer=session.Stage(*code,context,c,*s);
        assert(!session.Preview(offer.request,changed));
        assert(!session.Confirm(offer.request,changed,c,*s));
        assert(!session.Confirm(offer.request,context,c,*s));
    }
    auto bad=context;bad.attachment=0;
    assert(session.Stage(*code,bad,c,*s).status==Status::InvalidContext);
    auto offer=session.Stage(*code,context,c,*s);
    auto stale=c; ++stale.version;
    assert(!session.Confirm(offer.request,context,stale,*s));
    auto changedCatalogue=c;
    changedCatalogue.reviewedSelections[Bit(SETTING_HARDCORE)]=false;
    offer=session.Stage(*code,context,c,*s);
    assert(!session.Confirm(offer.request,context,changedCatalogue,*s));
    slow.parameters.xpMultiplier=.25f;
    auto changed=RunSnapshot::Create({hc,slow}); assert(changed);
    offer=session.Stage(*code,context,c,*s);
    assert(!session.Confirm(offer.request,context,c,*changed));
    hc.parameters.achievements[60]=6300;
    auto collision=RunSnapshot::Create({hc,slow}); assert(collision);
    assert(session.Stage(*code,context,c,*collision).status==Status::SnapshotMismatch);
    auto only=RunSnapshot::Create({slow}); assert(only);
    assert(session.Stage(*code,context,c,*only).status==Status::SnapshotMismatch);
    RuleSnapshot price{SETTING_COST_OF_LIVING,FindRule(SETTING_COST_OF_LIVING)->handlerVersion,{}};
    price.parameters.costOfLiving=CostOfLiving::ApprovedPreset;
    auto p=RunSnapshot::Create({price});assert(p);
    auto pc=Builder::Code::Encode({42,p->Selected(),price.parameters.costOfLiving->quarters},c); assert(pc);
    offer=session.Stage(*pc,context,c,*p); assert(offer.request);
    price.parameters.costOfLiving->quarters[6]=9;
    auto differentRate=RunSnapshot::Create({price});assert(differentRate);
    assert(session.Stage(*pc,context,c,*differentRate).status==Status::SnapshotMismatch);
    price.parameters.costOfLiving=CostOfLiving::ApprovedPreset;
    price.parameters.costOfLiving->classificationRevision=1;
    price.parameters.costOfLiving->overrides.push_back({CostOfLiving::OfferKind::Trainer,1,2,CostOfLiving::Category::ClassTraining,"Reviewed"});
    auto differentOverrides=RunSnapshot::Create({price});assert(differentOverrides);
    offer=session.Stage(*pc,context,c,*p);
    assert(!session.Confirm(offer.request,context,c,*differentOverrides));
    offer=session.Stage(*pc,context,c,*differentOverrides);
    assert(session.Confirm(offer.request,context,c,*differentOverrides));
    offer=session.Stage(*pc,context,c,*p);session.Clear();
    assert(!session.Confirm(offer.request,context,c,*p));
    RuleSnapshot iron{SETTING_IRON_MAN,FindRule(SETTING_IRON_MAN)->handlerVersion,{}};
    iron.parameters.talents[60]=1;
    auto i=RunSnapshot::Create({iron}); assert(i);
    auto ic=Builder::Code::Encode({42,i->Selected(),{}},c); assert(ic);
    assert(session.Stage(*ic,context,c,*i).status==Status::SnapshotMismatch);
    std::cout<<"PASS Stage 6 isolated code preview, frozen settings, owner identity, replacement and one-use consent; no enrollment\n";
}
