-- Owner approved 24 December 2026: 24 non-Hardcore names/general rules
-- and 25 Hardcore raid achievements for isolated development and screening.
-- Candidate IDs only: 6310–6334 and 6340–6363. No reservation.
-- Run each section on the named reviewed database, after schema verification.
-- WORLD (acore_world): SELECT only.
SELECT 'Achievement IDs and references' AS CheckName, COUNT(*) AS Matches FROM achievement_dbc
WHERE ID BETWEEN 6310 AND 6334 OR ID BETWEEN 6340 AND 6363
OR Supercedes BETWEEN 6310 AND 6334 OR Supercedes BETWEEN 6340 AND 6363
OR Shares_Criteria BETWEEN 6310 AND 6334 OR Shares_Criteria BETWEEN 6340 AND 6363
UNION ALL SELECT 'Achievement criteria references',COUNT(*) FROM achievement_criteria_dbc
WHERE Achievement_Id BETWEEN 6310 AND 6334 OR Achievement_Id BETWEEN 6340 AND 6363
OR (Type=8 AND (Asset_Id BETWEEN 6310 AND 6334 OR Asset_Id BETWEEN 6340 AND 6363))
UNION ALL SELECT 'Achievement rewards',COUNT(*) FROM achievement_reward
WHERE ID BETWEEN 6310 AND 6334 OR ID BETWEEN 6340 AND 6363
UNION ALL SELECT 'Achievement reward locales',COUNT(*) FROM achievement_reward_locale
WHERE ID BETWEEN 6310 AND 6334 OR ID BETWEEN 6340 AND 6363;
-- CHARACTERS (acore_characters): separate SELECT, no personal identifiers.
SELECT 'Completed achievements' AS CheckName,COUNT(*) AS Matches FROM character_achievement
WHERE achievement BETWEEN 6310 AND 6334 OR achievement BETWEEN 6340 AND 6363;
-- Optional queue: verify table/columns exist before executing separately.
SELECT 'Queued direct achievements' AS CheckName,COUNT(*) AS Matches FROM character_achievement_offline_updates
WHERE update_type=1 AND (arg1 BETWEEN 6310 AND 6334 OR arg1 BETWEEN 6340 AND 6363)
UNION ALL SELECT 'Other queued numeric references',COUNT(*) FROM character_achievement_offline_updates
WHERE update_type<>1 AND (arg1 BETWEEN 6310 AND 6334 OR arg1 BETWEEN 6340 AND 6363
OR arg2 BETWEEN 6310 AND 6334 OR arg2 BETWEEN 6340 AND 6363
OR arg3 BETWEEN 6310 AND 6334 OR arg3 BETWEEN 6340 AND 6363);
-- Zero counts do not establish availability. DBC bytes, effective overlays,
-- conditions/scripts/configs, cross-project reservations and client review remain.
-- No criteria IDs or titles allocated. No minimum difficulty decision inferred.
