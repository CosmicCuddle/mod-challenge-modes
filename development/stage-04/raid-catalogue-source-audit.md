# Stage 4 — Full raid completion catalogue source audit

Owner CosmicCuddle approved Option A for isolated development on 20 December 2026:
one permanent reward per reviewed raid identity, personal completion of all
required encounters within one verified lockout, no repeat rewards per reset
or difficulty, separate restored Vanilla/WotLK identities, no role-specific
damage/healing meter threshold. No live activation, deployment or stable merge.
Optional encounter policy, disconnect/rejoin, controlled altbot entitlement,
precise participation provenance and reward values remain outstanding.

## Batch 01: source candidates (not a published catalogue)

Pinned core: bffb3f51adbaf73db2546c6d432cbcd8651998e4.
Source: `data/sql/base/db_world/instance_encounters.sql` joined by creature
credit entry to the encounter names in
`src/server/scripts/EasternKingdoms/BlackrockMountain/MoltenCore/molten_core.h`
and `BlackwingLair/blackwing_lair.h` under the same BlackrockMountain directory.
All rows below are native SQL creditType=0 (kill creature). A scripted
credit of this type does not necessarily mean the creature dies.

| Candidate raid | Script encounter index (NOT DBC index) | SQL entry (DBC ID) | Credit entry | Encounter |
|---|---:|---:|---:|---|
| Molten Core | 0 | 663 | 12118 | Lucifron |
| Molten Core | 1 | 664 | 11982 | Magmadar |
| Molten Core | 2 | 665 | 12259 | Gehennas |
| Molten Core | 3 | 666 | 12057 | Garr |
| Molten Core | 4 | 667 | 12264 | Shazzrah |
| Molten Core | 5 | 668 | 12056 | Baron Geddon |
| Molten Core | 6 | 669 | 12098 | Sulfuron Harbinger |
| Molten Core | 7 | 670 | 11988 | Golemagg |
| Molten Core | 8 | 671 | 12018 | Majordomo Executus |
| Molten Core | 9 | 672 | 11502 | Ragnaros |
| Blackwing Lair | 0 | 610 | 12435 | Razorgore |
| Blackwing Lair | 1 | 611 | 13020 | Vaelastrasz |
| Blackwing Lair | 2 | 612 | 12017 | Broodlord Lashlayer |
| Blackwing Lair | 3 | 613 | 11983 | Firemaw |
| Blackwing Lair | 4 | 614 | 14601 | Ebonroc |
| Blackwing Lair | 5 | 615 | 11981 | Flamegor |
| Blackwing Lair | 6 | 616 | 14020 | Chromaggus |
| Blackwing Lair | 7 | 617 | 11583 | Nefarian |

Majordomo: exact boss_majordomo_executus.cpp lines 268–270 explicitly
sets DONE then calls Map::UpdateEncounterState(ENCOUNTER_CREDIT_KILL_CREATURE,
me->GetEntry(), me) after minion defeat. No direct boss death required.
Normal KillRewarder evidence alone cannot cover this encounter.

Core ObjectMgr.cpp 6617–6698 loads instance_encounters by DBC entry,
validates creature/spell credit, then groups by DBC map and difficulty.
The script boss index and DBC encounterIndex are separate namespaces.
Never derive DBC mask from the script enum or from SQL entry order.
Baseline SQL is not the effective installed world DB; review applicable
core and IP SQL, exact DungeonEncounter.dbc, and loaded definitions before
assigning any production catalogue revision. No encounter omitted/optional
decision made.

## Restored versus later raids

Pinned IP 40b101f750152edbd8d21a5a7ff19a7454baeb3a
IndividualProgression.h: ONYXIA=10184, ONYXIA_40=301000,
KELTHUZAD=15990, KELTHUZAD_40=351019. Base core SQL has Onyxia
DBC entries 707/708 for 10184; Kel'Thuzad 704/706 for 15990.
No matching rows for 301000 or 351019 in this base dump.
This does not establish absence from the installed IP data. Restored
variants require their own verified loaded encounter mapping and identity.
Naxxramas native header has 15 script encounter states; no inference
that the restored DBC uses the same IDs, indices, or difficulty.

## Acceptance

18 source candidate rows identified; zero runtime-approved catalogue
rows. Verify complete loaded roster, uniqueness, map/difficulty, credit
type/entry, required/optional classification, and native participation
before enabling. No new DBC IDs, catalogue revision, grants or database
migration. Other Vanilla raids and all TBC/WotLK catalogues remain open.
