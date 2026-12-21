#ifndef NAXXRAMAS_CHALLENGE_TARNISHED_SOUL_INSPECTION_H
#define NAXXRAMAS_CHALLENGE_TARNISHED_SOUL_INSPECTION_H

#include "SpellInfo.h"
#include "SpellMgr.h"
#include <string_view>

namespace NaxxChallenge::HardcoreRecovery
{
// Read-only check of one provisionally allocated Soul SpellInfo.
// No caller that applies an aura. Not proof against external SQL/scripts,
// global aura hooks, incoming references or mismatched client assets.
inline bool HasExpectedSoulShape(uint32 id, bool tarnished)
{
    if ((tarnished ? id != 90070 : (id < 90071 || id > 90073)) || id >= SPELL_LINKED_MAX_SPELLS)
        return false;
    auto const* spell = sSpellMgr->GetSpellInfo(id);
    if (!spell || spell->Id != id || !spell->SpellName[0] ||
        std::string_view(spell->SpellName[0]) != (tarnished ? "Tarnished Soul" : "Unbroken Soul") ||
        spell->IsPassive() || spell->IsPositive() == tarnished ||
        spell->HasAttribute(SPELL_ATTR0_AURA_IS_DEBUFF) != tarnished ||
        !spell->HasAttribute(SPELL_ATTR0_NO_AURA_CANCEL) ||
        !spell->HasAttribute(SPELL_ATTR3_ALLOW_AURA_WHILE_DEAD) ||
        spell->GetDuration() != -1 || spell->GetMaxDuration() != -1 ||
        spell->Dispel != DISPEL_NONE || spell->Mechanic != MECHANIC_NONE ||
        spell->SpellFamilyName != SPELLFAMILY_GENERIC ||
        spell->SpellFamilyFlags[0] || spell->SpellFamilyFlags[1] || spell->SpellFamilyFlags[2] ||
        spell->StackAmount != 1 || spell->ProcFlags || spell->ProcChance || spell->ProcCharges ||
        spell->AuraInterruptFlags || spell->ManaCost || spell->ManaCostPerlevel ||
        spell->ManaPerSecond || spell->ManaPerSecondPerLevel || spell->ManaCostPercentage ||
        spell->RuneCostID || !spell->SpellIconID || spell->ChainEntry ||
        sSpellMgr->GetSpellProcEntry(id))
        return false;

    auto const& first = spell->Effects[0];
    if (first.Effect != SPELL_EFFECT_APPLY_AURA || first.ApplyAuraName != SPELL_AURA_DUMMY ||
        first.TargetA.GetTarget() != TARGET_UNIT_CASTER || first.TargetB.GetTarget() != static_cast<Targets>(0) ||
        first.Amplitude || first.TriggerSpell || first.BasePoints || first.DieSides ||
        first.RealPointsPerLevel || first.PointsPerComboPoint || first.MiscValue || first.MiscValueB ||
        first.ChainTarget || first.ItemType || first.Mechanic != MECHANIC_NONE)
        return false;
    for (uint8 i = 1; i < MAX_SPELL_EFFECTS; ++i)
        if (spell->Effects[i].IsEffect() || spell->Effects[i].TriggerSpell)
            return false;
    for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        if (sSpellMgr->GetPetAura(id,i))
            return false;
    auto const signedId = static_cast<int32>(id);
    for (int32 offset : {int32(SPELL_LINK_CAST), int32(SPELL_LINK_HIT), int32(SPELL_LINK_AURA)})
        if (sSpellMgr->GetSpellLinked(signedId + offset) || sSpellMgr->GetSpellLinked(-signedId + offset))
            return false;
    auto const area = sSpellMgr->GetSpellAreaMapBounds(id);
    auto const dependentArea = sSpellMgr->GetSpellAreaForAuraMapBounds(id);
    return area.first == area.second && dependentArea.first == dependentArea.second;
}
inline bool HasExpectedMarkShape(uint32 id)
{
    return HasExpectedSoulShape(id, true);
}
}
#endif
