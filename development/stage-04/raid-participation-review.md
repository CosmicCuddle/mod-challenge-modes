# Hardcore raid reward — native participation and completion review

20 December 2026 — isolated Stage 4, no runtime registration or reward activation.

## Verified native boundaries

Core bffb3f51adbaf73db2546c6d432cbcd8651998e4:

- `src/server/game/Entities/Player/KillRewarder.cpp` lines 210–315:
  OnPlayerRewardKillRewarder is a per-player native PvE reward candidate,
  not proof of active contribution. Group selection includes members within
  reward distance, including dead players/corpses. Solo path differs.
  It precedes instance encounter credit and subsequent boss AI handling.
- `src/server/game/Entities/Unit/Unit.cpp` lines 13833–13919:
  death state, creature AI JustDied and OnPlayerCreatureKillCredit are
  separate; killer/owner/loot recipient attribution is not a full roster.
- `src/server/game/AI/ScriptedAI/ScriptedCreature.cpp` lines 668–681:
  BossAI::_JustDied attempts DONE then saves instance data. It is not
  per-character or a synchronous durable character receipt.
- `src/server/scripts/EasternKingdoms/BlackrockMountain/MoltenCore/boss_ragnaros.cpp`
  lines 203–207 uses _JustDied; Onyxia's Lair boss_onyxia.cpp uses BossAI;
  Northrend/Naxxramas/boss_kelthuzad.cpp lines 254–260 and
  Outland/BlackTemple/boss_illidan.cpp lines 679–684 call BossAI::JustDied.
  These are representative script paths, not verified encounter catalogue
  mappings, actual kill tests or proof of all restored Vanilla variants.
- `src/server/scripts/Northrend/IcecrownCitadel/boss_valithria_dreamwalker.cpp`
  lines 325–345: HealReceived reaches full health, marks internal success,
  schedules Dream Slip; lines 380–397: scripted spell clears effects,
  despawns Valithria, kills a trigger and spawns chest. Neither damage to
  a boss nor a direct player killing blow is a universal completion or
  participation criterion. Exact encounter credit mapping must be verified.
- Map::UpdateEncounterState/GlobalScript::OnAfterUpdateEncounterState is
  a candidate native observation boundary only; see prior handover.
  Do not equate instance-wide masks, boss DONE, a database bind, loot,
  nearby group membership, or historical progression quest with a
  personal completed encounter.

IP 40b101f750152edbd8d21a5a7ff19a7454baeb3a maps original Onyxia and
Kel'Thuzad to distinct boss entries; progression must remain authoritative.
Challenge candidate 927d805fb427c64b36d217ccc9876074387ef8a3 currently
rejects random-account or headless enrollment in ChallengeEntryAccountAllowed.
That entry guard is not a reliable classifier of human/controlled-altbot
participation during a raid. Do not infer that every ordinary bot is enrolled,
change existing bot admission, or reject a human for grouping with bots.

## Owner decision needed before actual reward wiring

A. Recommended: one permanent reward per reviewed raid identity on
   personal completion of all catalogue-required encounters in one verified
   lockout. No automatic repeat award on resets or difficulty changes.
   Treat original Vanilla and WotLK versions as separate catalogue identities.
   No damage/healing meter threshold: legitimate support roles must qualify.
   Use verified encounter-specific participation, live Hardcore eligibility
   and IP permission; proximity/loot alone insufficient. Optional encounters
   explicitly defined in catalogue; uncertain evidence held, not fabricated.
   Disconnect/rejoin, substitute members, custom difficulty and enrolled
   controlled-altbot reward treatment remain to be reviewed.
B. Simpler: one reward on participation in a reviewed final completion
   encounter, even when joining a partially completed lockout. Same identity
   and lifecycle protections; does not represent full raid clearance.

Neither option approved by this document. Do not hardcode full-clear,
same-lockout, contribution metric, final boss, bot entitlement, optional
encounters, or final catalogue without owner decision. A candidate bitmask
framework exists, but flags and fixture identities are not actual provenance.

## Next bounded work

After the owner decides, establish required encounter identities from the
exact world encounter definitions and DBC/client/server assets, including
restored Vanilla variants and scripted credit. Define reviewed per-player
evidence, encounter-attempt/reset identity, life/death ordering, controlled
altbot behavior and retention with single existing durable writer. No new
writer, global damage collector, raw SQL, runtime activation or historical
backfill. Existing Cost of Living and recovery gates remain. Native policy
and five-unit compilation have passed at 927d805; no in-game acceptance.


## Owner approval and next decision (21 December 2026)
Option A above was explicitly approved on 20 December; the historical statement that neither option was approved applies to the original proposal only. Preserve one permanent reward per stable raid identity, all reviewed required personal encounters within one lockout, separate restored/later identities, no repeat per difficulty/reset, no role-specific threshold. The [remaining gameplay decision package](raid-full-clear-policy-decision.md) proposes explicit optional-boss, disconnect/rejoin and controlled-alt participation handling for owner review. No approval inferred for those new details. Current candidate evidence join cannot prove completion-time presence from a single earlier participation observation; native lifecycle/provenance and shared writer remain required. No actual reward catalogue, code changes or runtime approval.
