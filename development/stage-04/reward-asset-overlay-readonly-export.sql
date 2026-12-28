-- READ ONLY, approved disposable/restored acore_world only.
-- Pinned core bffb3f51adbaf73db2546c6d432cbcd8651998e4 base schema.
-- Confirm tables/columns match before executing; no production query.
-- Export complete result including header. NULL auxiliary is intentional.
-- Count marker per table (including empty) distinguishes empty from omitted.
SELECT 'spell_dbc' AS asset, 'count' AS record_type, COUNT(*) AS id, NULL AS related_id FROM spell_dbc
UNION ALL SELECT 'spell_dbc','row',ID,NULL FROM spell_dbc
UNION ALL SELECT 'spellduration_dbc','count',COUNT(*),NULL FROM spellduration_dbc
UNION ALL SELECT 'spellduration_dbc','row',ID,NULL FROM spellduration_dbc
UNION ALL SELECT 'chartitles_dbc','count',COUNT(*),NULL FROM chartitles_dbc
UNION ALL SELECT 'chartitles_dbc','row',ID,Mask_ID FROM chartitles_dbc
UNION ALL SELECT 'achievement_dbc','count',COUNT(*),NULL FROM achievement_dbc
UNION ALL SELECT 'achievement_dbc','row',ID,NULL FROM achievement_dbc
UNION ALL SELECT 'achievement_criteria_dbc','count',COUNT(*),NULL FROM achievement_criteria_dbc
UNION ALL SELECT 'achievement_criteria_dbc','row',ID,Achievement_Id FROM achievement_criteria_dbc
ORDER BY asset, record_type, id;
-- This is occupancy and parent/bit linkage evidence, not complete row
-- semantics or references. Separate reward/quest/spell/script/client
-- review and pending reservations still required before allocation.
