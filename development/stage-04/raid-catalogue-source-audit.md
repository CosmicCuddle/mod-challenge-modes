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


## Batch 02: Zul'Gurub, AQ20 and AQ40

Pinned source unchanged: core bffb3f51adbaf73db2546c6d432cbcd8651998e4.
Base SQL instance_encounters rows joined to script definitions in
`EasternKingdoms/ZulGurub/zulgurub.h`,
`Kalimdor/RuinsOfAhnQiraj/ruins_of_ahnqiraj.h` and
`Kalimdor/TempleOfAhnQiraj/temple_of_ahnqiraj.h`.
Source paths relative to src/server/scripts. CreditType=0 for these rows.
Indices below are SCRIPT indices only, never DBC mask indices.
Source classification is not approved required/optional reward policy.

| Raid | Script index | SQL entry (DBC ID) | Credit entry | Encounter |
|---|---:|---:|---:|---|
| Zul'Gurub | 0 | 785 | 14517 | Jeklik |
| Zul'Gurub | 1 | 784 | 14507 | Venoxis |
| Zul'Gurub | 2 | 786 | 14510 | Mar'li |
| Zul'Gurub | 3 | 791 | 14515 | Arlokk |
| Zul'Gurub | 4 | 789 | 14509 | Thekal |
| Zul'Gurub | 5 | 793 | 14834 | Hakkar |
| Zul'Gurub | 6 | 787 | 11382 | Mandokir |
| Zul'Gurub | 7 | 792 | 11380 | Jin'do |
| Zul'Gurub | 8 | 790 | 15114 | Gahz'ranka |
| Zul'Gurub | 9 | 788 | 15083 | Edge of Madness |
| AQ20 | 0 | 718 | 15348 | Kurinnaxx |
| AQ20 | 1 | 719 | 15341 | Rajaxx |
| AQ20 | 2 | 720 | 15340 | Moam |
| AQ20 | 3 | 721 | 15370 | Buru |
| AQ20 | 4 | 722 | 15369 | Ayamiss |
| AQ20 | 5 | 723 | 15339 | Ossirian |
| AQ40 | 0 | 709 | 15263 | Skeram |
| AQ40 | 1 | 710 | 15544 | Silithid Royalty |
| AQ40 | 2 | 711 | 15516 | Sartura |
| AQ40 | 3 | 712 | 15510 | Fankriss |
| AQ40 | 4 | 713 | 15299 | Viscidus |
| AQ40 | 5 | 714 | 15509 | Huhuran |
| AQ40 | 6 | 715 | 15275 | Twin Emperors |
| AQ40 | 7 | 716 | 15517 | Ouro |
| AQ40 | 8 | 717 | 15727 | C'Thun |

### Important encounter exceptions

- ZG header marks six main/final bosses, three optional bosses and one
  optional rotating Edge of Madness encounter (Gri'lek 15082,
  Hazza'rah 15083, Renataki 15084, Wushoolay 15085). Base SQL entry 788
  lists Hazza'rah only. Do not assume alternate credit aliases work;
  inspect scripts and effective IP SQL/DBC. Thekal's two zealots and
  Mandokir's raptor are separate script states (10–12), not extra
  SQL encounter rows. No required/optional gameplay decision made.
- AQ40 boss_bug_trio.cpp lines 305–317 counts all three deaths; returns
  before BossAI::JustDied until third. Base row credits Vem (15544).
  A Vem credit alone is not necessarily the final accepted encounter
  state; verify all kill orders and scripted early-death behavior.
- AQ40 boss_twinemperors.cpp lines 133–142 kills the surviving twin
  via Unit::Kill then calls BossAI::JustDied; base row credits
  Vek'nilash (15275). Both kill orders and nested callbacks need
  validation; no separate reward for each twin.
- AQ40 header separates Eye of C'Thun (15589) from C'Thun (15727);
  base row credits C'Thun. Do not award from phase transition alone.
- AQ20 script has six encounter slots, with Rajaxx wave commander
  states outside the six. Those states are not independent catalogue
  requirements.

25 additional source candidate rows; cumulative 43 rows across five
Vanilla raids. Zero runtime-approved catalogue entries. Exact installed
SQL, DBC map/difficulty/index and IP restored variants still require
review. A missing or ambiguous native event must be held, not replaced
by fabricated participation. No change to raid scripts or SQL.
