-- Provisional candidates only. Run on approved restored/disposable acore_world.
-- No changes. Check actual schemas; broad numeric matches require review.
SELECT 'achievement_dbc' AS check_name, COUNT(*) AS matches FROM achievement_dbc WHERE ID IN (6300,6301,6302) OR Supercedes IN (6300,6301,6302) OR Shares_Criteria IN (6300,6301,6302)
UNION ALL SELECT 'achievement_criteria_dbc',COUNT(*) FROM achievement_criteria_dbc WHERE Achievement_Id IN (6300,6301,6302) OR (Type=8 AND Asset_Id IN (6300,6301,6302))
UNION ALL SELECT 'achievement_reward',COUNT(*) FROM achievement_reward WHERE ID IN (6300,6301,6302) OR TitleA IN (178,179,180) OR TitleH IN (178,179,180)
UNION ALL SELECT 'achievement_reward_locale',COUNT(*) FROM achievement_reward_locale WHERE ID IN (6300,6301,6302)
UNION ALL SELECT 'chartitles_dbc',COUNT(*) FROM chartitles_dbc WHERE ID IN (178,179,180) OR Mask_ID IN (143,144,145)
UNION ALL SELECT 'quest_template',COUNT(*) FROM quest_template WHERE RewardTitle IN (178,179,180)
UNION ALL SELECT 'conditions_numeric_candidates',COUNT(*) FROM conditions WHERE SourceEntry IN (6300,6301,6302) OR ConditionValue1 IN (6300,6301,6302) OR ConditionValue2 IN (6300,6301,6302) OR ConditionValue3 IN (6300,6301,6302)
UNION ALL SELECT 'smart_scripts_numeric_candidates',COUNT(*) FROM smart_scripts WHERE event_param1 IN (6300,6301,6302) OR event_param2 IN (6300,6301,6302) OR event_param3 IN (6300,6301,6302) OR event_param4 IN (6300,6301,6302) OR event_param5 IN (6300,6301,6302) OR event_param6 IN (6300,6301,6302) OR action_param1 IN (6300,6301,6302) OR action_param2 IN (6300,6301,6302) OR action_param3 IN (6300,6301,6302) OR action_param4 IN (6300,6301,6302) OR action_param5 IN (6300,6301,6302) OR action_param6 IN (6300,6301,6302)
ORDER BY check_name;
-- Not exhaustive: other grants, persisted title bits, character achievements,
-- script/config reservations and effective client data need separate review.
