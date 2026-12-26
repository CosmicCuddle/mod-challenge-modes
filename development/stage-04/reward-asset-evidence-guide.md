# Stage 4 copied asset evidence — owner collection guide

21 December 2026. No live edits, new IDs, production SQL, install, server restart or activation.

## First practical input (owner)

From the current server data/dbc directory, COPY these seven files into a temporary folder or ZIP and attach privately to Maintenance:
Spell.dbc, SpellIcon.dbc (if present), SpellDuration.dbc, CharTitles.dbc, Achievement.dbc, Achievement_Criteria.dbc, DungeonEncounter.dbc.

SpellIcon is client-side and is not loaded by the pinned core; if absent from the server folder, report that fact and supply the extracted effective client copy separately. Do not substitute an old file and label it current. No need to stop the server, include entire DBC directory, configuration, account/character data, passwords or credentials. Keep originals intact. Note which source is current server versus client; matching file names are not proof of matching bytes. Client extraction must respect actual patch precedence; do not upload an entire client or MPQ archive unnecessarily.

Next evidence (separate step): effective client copies of the relevant assets, approved restored/disposable world DB exports of instance_encounters and dungeonencounter_dbc using the existing read-only export, applicable achievement_dbc, achievement_criteria_dbc, chartitles_dbc, spell_dbc, spellduration_dbc overlays, existing achievement/quest/title/spell references, pending custom allocations and matching core/module version. Check schema before selecting; do not execute any live DB query. No claim that historical snapshots are current. Existing reserved Plainsrunning spell 90067/90068 and older custom IDs must be preserved. Do not allocate max ID + 1.

## New offline inventory

audit_reward_assets.py reads a complete copied folder and emits review-only JSON with raw SHA256, size, row count, occupied IDs, duplicates, zero IDs and CharTitles bit occupancy/duplicates. Optional --client-copy independently reads another complete folder and reports raw hash equality. Run locally only if useful; Maintenance can inspect supplied bytes instead. It never writes to input assets, allocates IDs, runs SQL or modifies game data. With missing client-only SpellIcon it refuses a complete inventory; collect separate actual client evidence and review partial server files individually using inspect() rather than silently filling missing server evidence.

Pinned core bffb3f51adbaf73db2546c6d432cbcd8651998e4 src/server/shared/DataStores/DBCfmt.h: Spell234, SpellDuration4, CharTitles37, Achievement62, AchievementCriteria31, DungeonEncounter23 fields. DBCStructure.h CharTitles bit_index field36, Spell duration40/icon133/active icon134. DBCStores.cpp loads server assets and corresponding SQL overlays, not SpellIcon. SpellIcon two-field layout is a client-side hypothesis to confirm against actual extracted bytes. WDBC exact length and 128MiB per-file engineering bound. Synthetic tests only. Raw ID occupancy is not native loader or effective SQL occupancy; no title bit capacity, string/locale, icon/duration references, actual effect shape, cross-module references, safe asset semantics or reward allocation certified. Duplicates/zero IDs are findings for review, not automatic deletion. Hash differences require review, not automatic replacement.

The required next step is obtaining current copies, not repeatedly scanning historical filename inventories. #93 remains open; #91 shared writer unaffected. All existing gameplay and regression gates retained.
