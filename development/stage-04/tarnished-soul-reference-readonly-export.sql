-- READ ONLY on approved disposable/restored acore_world. Candidate only, no allocation.
-- Verified pinned base schema bffb3f51adbaf73db2546c6d432cbcd8651998e4.
-- Check actual schema first. If a table/column is absent, stop and report;
-- never remove a failed check and treat it as zero. Export all count rows.
-- Smart/conditions are broad numeric candidates, not semantic matches.
SELECT 'spell_dbc' AS check_name, COUNT(*) AS matches FROM `spell_dbc` WHERE ID IN (90070,-90070) OR CasterAuraSpell IN (90070,-90070) OR TargetAuraSpell IN (90070,-90070) OR ExcludeCasterAuraSpell IN (90070,-90070) OR ExcludeTargetAuraSpell IN (90070,-90070) OR ModalNextSpell IN (90070,-90070) OR EffectTriggerSpell_1 IN (90070,-90070) OR EffectTriggerSpell_2 IN (90070,-90070) OR EffectTriggerSpell_3 IN (90070,-90070)
UNION ALL SELECT 'spell_linked_spell', COUNT(*) FROM `spell_linked_spell` WHERE spell_trigger IN (90070,-90070) OR spell_effect IN (90070,-90070)
UNION ALL SELECT 'spell_proc', COUNT(*) FROM `spell_proc` WHERE SpellId IN (90070,-90070)
UNION ALL SELECT 'spell_script_names', COUNT(*) FROM `spell_script_names` WHERE spell_id IN (90070,-90070)
UNION ALL SELECT 'spell_area', COUNT(*) FROM `spell_area` WHERE spell IN (90070,-90070) OR aura_spell IN (90070,-90070)
UNION ALL SELECT 'spell_pet_auras', COUNT(*) FROM `spell_pet_auras` WHERE spell IN (90070,-90070) OR aura IN (90070,-90070)
UNION ALL SELECT 'spell_group', COUNT(*) FROM `spell_group` WHERE spell_id IN (90070,-90070)
UNION ALL SELECT 'spell_ranks', COUNT(*) FROM `spell_ranks` WHERE first_spell_id IN (90070,-90070) OR spell_id IN (90070,-90070)
UNION ALL SELECT 'spell_required', COUNT(*) FROM `spell_required` WHERE spell_id IN (90070,-90070) OR req_spell IN (90070,-90070)
UNION ALL SELECT 'spell_custom_attr', COUNT(*) FROM `spell_custom_attr` WHERE spell_id IN (90070,-90070)
UNION ALL SELECT 'playercreateinfo_spell_custom', COUNT(*) FROM `playercreateinfo_spell_custom` WHERE Spell IN (90070,-90070)
UNION ALL SELECT 'playercreateinfo_cast_spell', COUNT(*) FROM `playercreateinfo_cast_spell` WHERE spell IN (90070,-90070)
UNION ALL SELECT 'trainer_spell', COUNT(*) FROM `trainer_spell` WHERE 90070 IN (SpellId,ReqAbility1,ReqAbility2,ReqAbility3)
UNION ALL SELECT 'spell_target_position', COUNT(*) FROM `spell_target_position` WHERE ID=90070
UNION ALL SELECT 'spell_bonus_data', COUNT(*) FROM `spell_bonus_data` WHERE entry IN (90070,-90070)
UNION ALL SELECT 'spell_threat', COUNT(*) FROM `spell_threat` WHERE entry IN (90070,-90070)
UNION ALL SELECT 'spell_cooldown_overrides', COUNT(*) FROM `spell_cooldown_overrides` WHERE Id=90070
UNION ALL SELECT 'creature_template_spell', COUNT(*) FROM `creature_template_spell` WHERE Spell=90070
UNION ALL SELECT 'creature_template_addon', COUNT(*) FROM `creature_template_addon` WHERE auras REGEXP '(^|[[:space:]])-?90070([[:space:]]|$)'
UNION ALL SELECT 'creature_addon', COUNT(*) FROM `creature_addon` WHERE auras REGEXP '(^|[[:space:]])-?90070([[:space:]]|$)'
UNION ALL SELECT 'item_template', COUNT(*) FROM `item_template` WHERE 90070 IN (requiredspell,spellid_1,spellid_2,spellid_3,spellid_4,spellid_5) OR -90070 IN (spellid_1,spellid_2,spellid_3,spellid_4,spellid_5)
UNION ALL SELECT 'quest_template', COUNT(*) FROM `quest_template` WHERE 90070 IN (RewardDisplaySpell,RewardSpell) OR -90070 IN (RewardDisplaySpell,RewardSpell)
UNION ALL SELECT 'quest_template_addon', COUNT(*) FROM `quest_template_addon` WHERE SourceSpellID=90070
UNION ALL SELECT 'smart_scripts', COUNT(*) FROM `smart_scripts` WHERE 90070 IN (event_param1,event_param2,event_param3,event_param4,event_param5,event_param6,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6)
UNION ALL SELECT 'conditions', COUNT(*) FROM `conditions` WHERE 90070 IN (SourceGroup,SourceEntry,ConditionValue1,ConditionValue2,ConditionValue3) OR -90070 IN (SourceEntry,ConditionValue1,ConditionValue2,ConditionValue3)
ORDER BY check_name;
-- No exhaustive proof: other DBCs, dynamic scripts, additional custom tables,
-- persisted character references, reservations and client patch precedence remain.
