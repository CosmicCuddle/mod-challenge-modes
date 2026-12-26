-- Expanded candidate review: all 28 proposed achievements; no allocation approval.
-- Provisional IDs only; review counts, do not allocate on a zero result.
-- MySQL 8.0; run on a reviewed restored character database, not during migration.
-- SELECT only; no character names, GUIDs, row contents, writes or schema changes.
-- Native Player.cpp saves six decimal uint32 title words separated by spaces.
-- Empty/noncanonical/out-of-range masks are reported, never treated as vacant.
WITH shaped AS (
 SELECT TRIM(knownTitles) AS words,
 CASE WHEN TRIM(knownTitles) REGEXP '^[0-9]{1,10}( [0-9]{1,10}){5}$'
 AND NOT (TRIM(knownTitles) REGEXP '[^0-9 ]') THEN 1 ELSE 0 END AS canonical_shape
 FROM characters
), parsed AS (
 SELECT canonical_shape,
    CASE WHEN canonical_shape=1 THEN CAST(SUBSTRING_INDEX(SUBSTRING_INDEX(words,' ',1),' ',-1) AS UNSIGNED) END AS w0,
    CASE WHEN canonical_shape=1 THEN CAST(SUBSTRING_INDEX(SUBSTRING_INDEX(words,' ',2),' ',-1) AS UNSIGNED) END AS w1,
    CASE WHEN canonical_shape=1 THEN CAST(SUBSTRING_INDEX(SUBSTRING_INDEX(words,' ',3),' ',-1) AS UNSIGNED) END AS w2,
    CASE WHEN canonical_shape=1 THEN CAST(SUBSTRING_INDEX(SUBSTRING_INDEX(words,' ',4),' ',-1) AS UNSIGNED) END AS w3,
    CASE WHEN canonical_shape=1 THEN CAST(SUBSTRING_INDEX(SUBSTRING_INDEX(words,' ',5),' ',-1) AS UNSIGNED) END AS w4,
    CASE WHEN canonical_shape=1 THEN CAST(SUBSTRING_INDEX(SUBSTRING_INDEX(words,' ',6),' ',-1) AS UNSIGNED) END AS w5
 FROM shaped
), checked AS (
 SELECT w4, CASE WHEN canonical_shape=1 AND w0<=4294967295 AND w1<=4294967295 AND w2<=4294967295 AND w3<=4294967295 AND w4<=4294967295 AND w5<=4294967295
 THEN 1 ELSE 0 END AS valid_mask FROM parsed
)
SELECT 'characters_total' AS check_name,COUNT(*) AS matches FROM checked
UNION ALL SELECT 'title_mask_unclassified',COUNT(*) FROM checked WHERE valid_mask=0
UNION ALL SELECT 'known_title_bit_143',COUNT(*) FROM checked WHERE valid_mask=1 AND (w4 & 32768)<>0
UNION ALL SELECT 'known_title_bit_144',COUNT(*) FROM checked WHERE valid_mask=1 AND (w4 & 65536)<>0
UNION ALL SELECT 'known_title_bit_145',COUNT(*) FROM checked WHERE valid_mask=1 AND (w4 & 131072)<>0
UNION ALL SELECT 'chosen_title_bit_143_145',COUNT(*) FROM characters WHERE chosenTitle IN (143,144,145)
UNION ALL SELECT 'completed_achievement_candidates',COUNT(*) FROM character_achievement WHERE achievement IN (6300,6301,6302,6310,6311,6312,6313,6314,6315,6316,6317,6318,6319,6320,6321,6322,6323,6324,6325,6326,6327,6328,6329,6330,6331,6332,6333,6334)
UNION ALL SELECT 'queued_direct_achievement_candidates',COUNT(*) FROM character_achievement_offline_updates WHERE update_type=1 AND arg1 IN (6300,6301,6302,6310,6311,6312,6313,6314,6315,6316,6317,6318,6319,6320,6321,6322,6323,6324,6325,6326,6327,6328,6329,6330,6331,6332,6333,6334)
UNION ALL SELECT 'other_offline_numeric_candidates',COUNT(*) FROM character_achievement_offline_updates WHERE update_type<>1 AND (arg1 IN (6300,6301,6302,6310,6311,6312,6313,6314,6315,6316,6317,6318,6319,6320,6321,6322,6323,6324,6325,6326,6327,6328,6329,6330,6331,6332,6333,6334) OR arg2 IN (6300,6301,6302,6310,6311,6312,6313,6314,6315,6316,6317,6318,6319,6320,6321,6322,6323,6324,6325,6326,6327,6328,6329,6330,6331,6332,6333,6334) OR arg3 IN (6300,6301,6302,6310,6311,6312,6313,6314,6315,6316,6317,6318,6319,6320,6321,6322,6323,6324,6325,6326,6327,6328,6329,6330,6331,6332,6333,6334))
ORDER BY check_name;
-- No criterion IDs allocated. Existing criterion6302 is unrelated; preserve it.
-- Counts cannot certify ownership/exclusivity, script references or grant authority.
