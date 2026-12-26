-- Restored raid native binding audit: SELECT only. No character data.
-- Compare against owner-supplied 16-row snapshot, not assumed live DBC.
SELECT e.entry AS EncounterID, d.MapID, d.Difficulty, d.Bit AS EncounterBit,
       d.Name_Lang_enUS AS EncounterName, e.creditType, e.creditEntry,
       t.name AS CreatureName, t.ScriptName AS TemplateScript,
       t.flags_extra, t.difficulty_entry_1, t.difficulty_entry_2,
       t.difficulty_entry_3
FROM instance_encounters e
LEFT JOIN dungeonencounter_dbc d ON d.ID=e.entry
LEFT JOIN creature_template t ON e.creditType=0 AND t.entry=e.creditEntry
WHERE e.entry=895 OR e.entry BETWEEN 1001 AND 1015
ORDER BY e.entry;

-- All relevant creature definitions, including the four aggregate members.
SELECT entry,name,ScriptName,flags_extra,difficulty_entry_1,difficulty_entry_2,difficulty_entry_3
FROM creature_template
WHERE entry IN (301000,351009,351007,351006,351008,351005,351020,
351036,351035,351028,351003,351004,351000,351018,351019,
351037,351038,351039,351040)
ORDER BY entry;

-- Spawn-level script overrides and actual difficulty membership, grouped
-- without exporting spawn GUIDs. Include all three possible spawn entries.
SELECT map,spawnMask,id1,id2,id3,ScriptName,COUNT(*) AS SpawnCount
FROM creature
WHERE map IN (249,533)
AND (id1 IN (301000,351009,351007,351006,351008,351005,351020,351036,351035,351028,351003,351004,351000,351018,351019,351037,351038,351039,351040)
 OR id2 IN (301000,351009,351007,351006,351008,351005,351020,351036,351035,351028,351003,351004,351000,351018,351019,351037,351038,351039,351040)
 OR id3 IN (301000,351009,351007,351006,351008,351005,351020,351036,351035,351028,351003,351004,351000,351018,351019,351037,351038,351039,351040))
GROUP BY map,spawnMask,id1,id2,id3,ScriptName
ORDER BY map,id1,id2,id3,spawnMask,ScriptName;
SELECT map,script FROM instance_template WHERE map IN (249,533) ORDER BY map;
