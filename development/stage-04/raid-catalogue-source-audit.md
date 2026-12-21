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


## Batch 03 — later Naxxramas and Onyxia, restored scope separation (21 December 2026)

Pinned core bffb3f51adbaf73db2546c6d432cbcd8651998e4. Base SQL rows 673–708 (with gaps) contain 30 Naxxramas and two Onyxia records. Joined 15 Naxxramas script states from Northrend/Naxxramas/naxxramas.h to credit IDs, not DBC bits. Source candidate pairs below are **not** a determination of which ID belongs to 10 or 25 players; that requires effective DBC/SQL.

| Script index | Encounter | Base SQL IDs | Credit type / entry |
| ---: | --- | --- | --- |
| 0 | Patchwerk | 694,695 | 0 / 16028 |
| 1 | Grobbulus | 696,697 | 0 / 15931 |
| 2 | Gluth | 698,699 | 0 / 15932 |
| 3 | Noth | 681,682 | 0 / 15954 |
| 4 | Heigan | 683,684 | 0 / 15936 |
| 5 | Loatheb | 685,686 | 0 / 16011 |
| 6 | Anub'Rekhan | 673,674 | 0 / 15956 |
| 7 | Faerlina | 677,678 | 0 / 15953 |
| 8 | Maexxna | 679,680 | 0 / 15952 |
| 9 | Thaddius | 700,701 | 0 / 15928 |
| 10 | Razuvious | 687,689 | 0 / 16061 |
| 11 | Gothik | 690,691 | 0 / 16060 |
| 12 | Four Horsemen | 692,693 | 1 / 59450 |
| 13 | Sapphiron | 702,703 | 0 / 15989 |
| 14 | Kel'Thuzad | 704,706 | 0 / 15990 |
| 0 (Onyxia) | Onyxia | 707,708 | 0 / 10184 |

Four Horsemen: instance_naxxramas.cpp L585+ counts dead members of HorsemanDataGroup; L632–636 returns false unless all four are dead, then casts SPELL_THE_FOUR_HORSEMAN_CREDIT (59450) using the Baron Rivendare creature. This is scripted aggregate credit, not proof of individual participation or a direct boss-kill event. Restored variant may differ; do not assume this exact event covers it.

Core src/server/shared/DataStores/DBCEnums.h defines raid difficulties 0/1 normal and 2/3 heroic. Prior exact IP 40b101f750152edbd8d21a5a7ff19a7454baeb3a source review recorded RAID_DIFFICULTY_10MAN_HEROIC (2) for restored 40-player Onyxia/Naxxramas. This is a pinned source expectation, not live evidence. IP default branch connector searches for restored entry IDs and encounter SQL yielded no results; no conclusion about absence of installed overlays. No fresh pinned IP file enumeration this checkpoint.

Offline audit now rejects later candidate rows mapped into restored difficulty scope; independently reports source-index coverage for expected later normal difficulties 0/1, missing/duplicate states, every effective credit in restored source scopes (maps 249/533, difficulty 2), wrong-scope/missing restored final-boss anchors, out-of-range bits and conflicts. A missing final-boss anchor does not hide other scoped records. Mapping audit remains review-only, not native loaded-state verification or a required encounter catalogue. No new required/optional decision, personal participation evidence, reward ID or reward amount assigned. Original source candidates preserved. Cumulative 75 candidate rows across seven base raid names, 32 added; zero approved runtime entries. Need current effective SQL and DBC evidence per #93, including restored roster and client patch identity; shared writer #91 remains blocked. No production, schema, raid scripts, enrollment or award changes.


## Batch 04 — Burning Crusade source roster (21 December 2026)

Pinned core bffb3f51adbaf73db2546c6d432cbcd8651998e4, base instance_encounters.sql and instance_template.sql. Joined source SQL credit rows to the encounter enum order in the following headers (under src/server/scripts). The numeric map IDs are independently confirmed by instance_template's named script. All 50 rows use creditType 0; this does not imply a direct player kill. Source index is not the DBC bit; no difficulty assignment inferred from raid size.

| Raid | Map | Base SQL entry range | Count | Header |
| --- | ---: | --- | ---: | --- |
| Black Temple | 564 | 601–609 | 9 | Outland/BlackTemple/black_temple.h |
| Hyjal | 534 | 618–622 | 5 | Kalimdor/CavernsOfTime/BattleForMountHyjal/hyjal.h |
| Serpentshrine Cavern | 548 | 623–628 | 6 | Outland/CoilfangReservoir/SerpentShrine/serpent_shrine.h |
| Gruul's Lair | 565 | 649–650 | 2 | Outland/GruulsLair/gruuls_lair.h |
| Magtheridon's Lair | 544 | 651 | 1 | Outland/HellfireCitadel/MagtheridonsLair/magtheridons_lair.h |
| Karazhan | 532 | 652–662 | 11 | EasternKingdoms/Karazhan/karazhan.h |
| Sunwell Plateau | 580 | 724–729 | 6 | EasternKingdoms/SunwellPlateau/sunwell_plateau.h |
| Tempest Keep: The Eye | 550 | 730–733 | 4 | Outland/TempestKeep/Eye/the_eye.h |
| Zul'Aman | 568 | 778–783 | 6 | EasternKingdoms/ZulAman/zulaman.h |

Special cases verified from pinned source:
- Karazhan instance_karazhan.cpp L320 explicitly updates kill-creature encounter credit 16812 (Barnes) on Opera completion. Do not require Barnes's death, or treat the individual performances as three independent reward encounters. Actual performance and participant evidence still required.
- Karazhan base chess credit is 22520. boss_chess_event.cpp L557/L626 shows PvE success paths setting DATA_CHESS_EVENT DONE and CHESS_PHASE_PVE_FINISHED; L567/L636 also show SPECIAL paths returning DONE. Do not accept a bare DONE state or every chess piece death as earned PvE participation. Exact origin of credit 22520 and replay behavior remain to be verified. Header lists optional servants' quarter bosses and DATA_MIRKBLOOD outside the 11 base encounter indices; no reward-required/optional policy inferred.
- Black Temple boss_illidari_council.cpp L187–193 explicitly emits encounter credit using the controller's entry then kills surviving members. Base credit is 23426, not four separate council rewards. Reliquary source base credit 23420 differs from the header's main controller entry 22856; final essence phase and complete credit path need further review.
- Sunwell source header distinguishes Sathrovarr (24892) from Kalecgos (24850), Entropius (25840) from M'uru (25741), and individual twins. Base rows 724/727/728 use Sathrovarr, Sacrolash and Entropius respectively. boss_eredar_twins.cpp L181/L315 branches on sister-dead state. Need both kill orders and actual accepted aggregate credit; no first-death or phase-transition entitlement.
- Zul'Aman timed run, optional rewards/chests and scripted events are distinct from the six source boss indices. No new timed reward policy.

Offline audit extends MAPS and TBC coverage. Reviews all observed effective scopes for each included TBC map even when every expected source ID is absent; reports unexpected credit rows and duplicates, missing script indices per observed difficulty (null difficulty when no mapping exists), no guessing normal/heroic. It remains review-only. Source entries now total 125 across 16 base raid identities (75 + 50); 0 approved runtime entries. Exact installed DBC/SQL, loaded script state, custom IP changes, required/optional decisions, personal participation, reward values and assets remain open. No runtime changes or new ID allocation. Next remaining WotLK raid source roster and actual asset evidence.


## Batch 05 — Remaining Wrath source roster (21 December 2026)

Pinned core bffb3f51adbaf73db2546c6d432cbcd8651998e4. Base instance_encounters.sql joined to named instance_template.sql scripts and encounter indices from headers under src/server/scripts/Northrend. All 98 additional source rows preserved with exact credit type/entry and lastEncounterDungeon. These are not the effective loaded roster or approved requirements.

| Raid | Map | Base SQL IDs | Source states | Rows |
| --- | ---: | --- | ---: | ---: |
| Eye of Eternity | 616 | 734–735 | 1 | 2 |
| Obsidian Sanctum | 615 | 736–743 | 4 | 8 |
| Ulduar | 603 | 744–771 | 14 | 28 |
| Trial of the Crusader | 649 | 629–648 | 5 | 20 |
| Vault of Archavon | 624 | 772–777,885–886 | 4 | 8 |
| Icecrown Citadel | 631 | 845–868 | 12 | 24 |
| Ruby Sanctum | 724 | 887–894 | 4 | 8 |

Headers: Nexus/EyeOfEternity/eye_of_eternity.h; ChamberOfAspects/ObsidianSanctum/obsidian_sanctum.h; Ulduar/Ulduar/ulduar.h; CrusadersColiseum/TrialOfTheCrusader/trial_of_the_crusader.h; VaultOfArchavon/vault_of_archavon.h; IcecrownCitadel/icecrown_citadel.h; ChamberOfAspects/RubySanctum/ruby_sanctum.h.

Important exceptions:
- Obsidian Sanctum script order is Sartharion=0, Tenebron=1, Vesperon=2, Shadron=3; SQL row order differs. Drakes alive for hard-mode victory versus separately defeated drakes needs an explicit required/optional policy. No decision made.
- Trial's four difficulties share five source states; Northrend Beasts final Icehowl credit and Faction Champions spell 68184 are aggregate events. Faction champion boss_faction_champions.cpp L125 excludes pets from its DONE notifications; that notification alone is not whole encounter completion. Verify accepted final event, all members and variants.
- Ulduar uses spell credits for Assembly (65195), Hodir (64899), Thorim (64985), Freya (65074), Algalon (65184). Hodir source boss_hodir.cpp L350–351 explicitly sets DONE then casts credit rather than requiring a lethal hit. Verify other spell paths and hard-mode behavior; do not assume all optional bosses required.
- ICC base rows map 12 source indices, not 15: Sister Svalna index9 and gauntlet/trash 13/14 are outside the base SQL roster. Gunship credit 72959 and Valithria credit 72706 are spells. boss_valithria_dreamwalker.cpp L325–342 emits credit on healing to full, before later scripted despawn/loot sequence. No damage-only participation metric. Verify accepted completion, not a cast or proximity alone.
- Ruby Sanctum source indices 0,1,2,6; Halion introduction states 3–5 are not source boss credit rows. boss_halion.cpp L633–643 marks introductory states DONE; no award for those. Physical and twilight Halion deaths require one reviewed encounter identity; no double grant.
- Exact Map.cpp L2979–2983 redirects heroic ICC (631) and Ruby Sanctum (724) encounter lookup to corresponding normal 10/25 difficulty lists, without changing difficulty_fixed. ObjectMgr.h L953+ itself looks up exact map/difficulty. Offline parser intentionally does not pretend to emulate this native runtime behavior: observed-scope coverage is raw mapping only, missing heroic rows do not prove absent heroic encounter credit. Future effective catalogue must verify exact loaded list and native fallback with actual runtime difficulty/lockout retained, including any IP changes; never reuse a normal lockout as heroic completion evidence.

Offline audit now reports WOTLK per-observed-scope source index coverage, explicitly sparse ICC/Ruby indices, missing scope (null), unexpected credits, and no inferred difficulty fallback. It refuses credit-type mismatches. All 23 base raid names have source rosters (223 source records including difficulty variants; 130 Wrath rows across 9 names). Restored Vanilla Onyxia/Naxxramas, custom installed overlays, final native completion paths, actual personal participation and required/optional policy remain unresolved. Zero runtime-approved entries. World DB/DBC evidence #93 and shared writer #91 remain mandatory. No new IDs, rewards, runtime modifications, publication or production.
