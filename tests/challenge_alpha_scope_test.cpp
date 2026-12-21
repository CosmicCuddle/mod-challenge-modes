#include "ChallengeAlphaScope.h"
#include <cassert>
#include <iostream>

using namespace NaxxChallenge;
int main()
{
    unsigned masks=0, accepted=0, admissions=0;
    for (RuleMask mask=0; mask<1024; ++mask)
    {
        bool const expected = mask && !(mask & ~Alpha::Allowed) &&
            !((mask & Bit(SETTING_SLOW_XP_GAIN)) && (mask & Bit(SETTING_VERY_SLOW_XP_GAIN)));
        assert(Alpha::AllowsSelection(mask)==expected);
        accepted+=expected;
        ++masks;
        std::vector<RuleSnapshot> rows;
        for (auto const& rule : Rules)
            if (mask & Bit(rule.slot))
            {
                RuleParameters p;
                if (rule.slot == SETTING_COST_OF_LIVING)
                    continue; // Price profiles separately refused by mask.
                rows.push_back({rule.slot,rule.handlerVersion,p});
            }
        auto snapshot=RunSnapshot::Create(rows);
        if (snapshot && snapshot->Selected()==mask)
            assert(Alpha::AllowsSnapshot(*snapshot)==expected);
    }
    for (auto const& rule : Rules)
    {
        if (!(Alpha::Allowed & Bit(rule.slot)))
            continue;
        for (unsigned field=0; field<4; ++field)
        {
            RuleParameters p;
            if (field==0) p.titles.emplace(60,1);
            if (field==1) p.talents.emplace(60,1);
            if (field==2) p.items.emplace(60,1);
            if (field==3) p.achievements.emplace(60,1);
            auto snapshot=RunSnapshot::Create({{rule.slot,rule.handlerVersion,p}});
            assert(snapshot && !Alpha::AllowsSnapshot(*snapshot));
        }
    }
    for (unsigned bits=0; bits<256; ++bits)
    {
        bool ready=bits&1, read=bits&2, run=bits&4, marker=bits&8;
        bool empty=bits&16, staff=bits&32, valid=bits&64, clear=bits&128;
        bool expected=ready && read && clear && (run ? marker && staff && valid : !marker && empty);
        assert(Alpha::AllowsAdmission(ready,read,run,marker,empty,staff,valid,clear)==expected);
        ++admissions;
    }
    assert(accepted==23);
    std::cout << "PASS " << masks << " selection masks (" << accepted
        << " permitted), 20 reward exclusions and " << admissions << " admission combinations\n";
}
