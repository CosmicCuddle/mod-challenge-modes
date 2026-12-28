-- READ ONLY: optional evidence export from a disposable/restored world DB.
-- Do not run on production without owner approval. No credentials or writes.
-- Export these two results separately with column headings as TSV.
-- The first result contains every credit row, to expose extra or changed
-- rows rather than silently filtering to the expected catalogue.
SELECT entry, creditType, creditEntry
FROM instance_encounters
ORDER BY entry;

-- These are SQL DBC overrides, NOT the full loaded DBC roster. Pair with
-- exact server DungeonEncounter.dbc and pinned loader behavior.
SELECT ID, MapID, Difficulty, Bit
FROM dungeonencounter_dbc
ORDER BY ID;
