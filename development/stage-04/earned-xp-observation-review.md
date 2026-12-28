# Stage 4 earned XP milestone observation — isolated native seam

20 December 2026. The owner-approved Unbroken Soul percentages and permanent
retention are recorded separately in unbroken-soul-boon-review.md. This
checkpoint is observation only, not entitlement creation or native boon
delivery. No new gameplay policy for dungeon finder, PvP or custom XP sources.

## Exact source review
Core bffb3f51adbaf73db2546c6d432cbcd8651998e4 Player.cpp 2415–2495:
GiveXP rejects invalid/dead/locked XP, obtains realm/trial cap and lets
OnPlayerLimitXPLevel reduce it, calculates native rested/RaF XP and
consumes the required XP after GiveLevel accepts an increase. GiveLevel
2499–2605 can be called separately by other services, emits generic
OnPlayerLevelChanged after native updates and callbacks, and does not
itself spend XP. Generic callback or a saved level cannot prove an earned
milestone. Source-specific OnPlayerGiveXP runs BEFORE GiveXP and may
produce zero or an award that never levels; no stale source flag or
time-window correlation should authorize an award.

Actual current workflow IP pin b7403970e618c8e1807e3b2dd54fcf8c6a88ed5a,
IndividualProgressionPlayer.cpp 313–366: OnPlayerLimitXPLevel handles
realm-independent per-character and bot caps (60/70), and OnPlayerGiveXP
handles existing cap suppression. An observed level step must respect
the actual resulting cap; this alone cannot prove IP permission at
durable commit or establish all custom account exclusions.

## Disposable patch, not a production core commit
earned-xp-observation.patch generated from exact pinned files. Existing
four-argument GiveXP entry point retained, forwards with source 255
(unclassified). Five reviewed native paths pass explicit source:
KillRewarder, PlayerQuest normal/dungeon-finder, exploration, battleground.
The new method retains native XP arithmetic/cap/rested/RAF/veto behavior,
emits a const-player observation only after a successful exact one-level
step within cap and local XP deduction. Other callers remain unclassified;
generic GiveLevel alone does not emit it. This is a test seam, not a
security boundary against arbitrary modules or nested callbacks.
XP field final persistence is later; callback is not an atomic receipt.
No global source state, no inferred source from victim or proximity, no
new XP rate or removal of existing hooks. Core repository unchanged.

Workflow applies patch only in disposable checkout using git apply --check,
adds the exact three caller translation units to previous five, and builds
a macro-gated staff-only observation script. In module the trace requires
existing development mode, schema ready, GM connected nonrandom account,
in-world matching level and snapshot with HC lifecycle. Logs only milestone
source/old/new/cap/classification, no character identity, writes or grants.
Candidate shape requires 59->60, 69->70 or 79->80, effective cap and sufficient
XP, living active HC and observed kill/quest/exploration source. Dungeon
finder/PvP/unclassified/unknown are held for review, not disqualified from
future approved policy. No claim from this log or test flag. Default
build does not register the observer.

## Mandatory next work and tests
- Verify patch application and exact-head native compilation, then use
  disposable characters for actual XP-source traces, IP cap, denied level,
  generic GiveLevel/GM/purchased progression, multi-level XP, no XP,
  reentrant callback and death during level effects. Native trace does
  not prove original XP legitimacy or complete continuous qualification.
- Review known custom XP callers, source-specific eligibility and all
  actual source/identity/ordering dependencies before selecting durable
  event authority. Must record authoritative death and earned level in
  verified order; same-second timestamps alone insufficient.
- Shared writer Issue #91 still blocked. No automatic entitlement from
  this observation, no parallel writer, no historical backfill, no
  runtime boon delivery, no production, stable merge or Stage 5.


## Read-only level ledger diagnostic checkpoint

The dormant level evidence table is not an entitlement ledger: it stores
identity, catalogue revision and timestamps, not a verified native source
or durable service receipt. ChallengeLevelEvidenceRead.h decodes a bounded
nullable result and distinguishes unavailable, invalid, confirmed empty
and held nonempty evidence. Even a structurally consistent row returns
HoldForReview, never a verified boon tier. Duplicate levels, overlong
result sets, partial sentinel rows, wrong identity/run, invalid level,
and events after failure are refused; uncertain revision and equal
timestamp boundaries are held. No historical import or inferred grant.

ReadLevelEvidenceDiagnostic in ChallengeRunStorage.h uses one SELECT
joining requested character, Hardcore run/rule, original death and only
Hardcore level rows. It checks all parent fields against the expected
snapshot lifecycle, limits results to four (four is invalid, not silently
truncated to three), and checks nullable column shape. A failed query
remains unavailable. This is a statement-level observation, not shared
writer ownership, transaction locking, schema certification or proof of
original earned event. No schema or existing LoadRun/login behavior changes.

The existing staff-only XP trace may optionally invoke the diagnostic
with ChallengeModes.DevelopmentLevelLedgerDiagnostic=true (default false)
in a disposable database where character_milestone_schema.sql is present.
The compile-time observation macro, development setting, staff/socket,
schema readiness and existing snapshot checks still apply. Pass revision
0 because no delivery revision is accepted. Log only status/count. No
runtime read unless this explicit fixture opt-in is used; no per-tick
queries, title/aura grant or character mutation. Native SQL execution
against actual fixture data and failure/restart traces are still pending.
The prior isolated compile passed all eight TUs; this is a new code
checkpoint requiring its own test verification.


## Disposable exact-SQL integration test

20 December 2026. Previous diagnostic code-head native CI passed all eight
translation units. The existing disposable Stage 4 MySQL regression now
extracts the exact C++ string-literal SELECT from ReadLevelEvidenceDiagnostic
(rather than maintaining a parallel SQL approximation) and verifies all
13 returned columns. It checks missing evidence table (SQL error 1146),
valid active parent with two Hardcore milestones and an unrelated Slow XP
milestone excluded, failed parent with no evidence, missing original death,
completed parent, non-Hardcore run, missing parent, retained evidence
after failure, equal-second death boundary and deliberately inconsistent
post-death/wrong-activation row. The deliberately inconsistent fixture is
removed afterward; before/after snapshots compare all existing relevant
tables and both new evidence tables. The disposable schema creation
continues to refuse a pre-existing test database. Storage CI also triggers
on changes to ChallengeRunStorage.h, so extraction or query changes cannot
silently drift from the fixture.

This exercises the actual SQL query on synthetic MySQL data and remains
separate from native C++ execution. It does not certify the adapter's
live DB connection, original earned-event provenance, shared writer,
durable save ordering, boon grants or real gameplay. No production query
or migration is authorized. Actual native trace/receipt integration and
all prior release gates remain outstanding.

Initial exact-SQL CI attempts 50677347003 and 50677362298 reached the
read-only parity snapshot after passing the earlier schema tests, but failed
in the Python fixture: a binary raid digest was decoded as UTF-8. Commit
1286ccd135b0dd25edaaa0baa81ccf9301faea6e changes only the fixture projection
to HEX(evidence_digest), preserving every byte of the comparison. No native
SQL, storage data, or gameplay fix was needed for that failure. Re-run
the exact corrected code before marking the integration test passed.


## 25 December 2026 — paired milestone attempt observation

Reuse existing earned-XP seam, not a competing collector. Previous observer runs after GiveLevel's ordinary callbacks, including Challenge Modes completion. The disposable core patch now emits an additional read-only diagnostic before GiveLevel and after the attempted step (phase 0 before; 1 exact accepted step after local XP deduction; 2 no increase; 3 unexpected increase). A process-local atomic sequence correlates phases across threads, is neither durable nor authenticated, and is not a claim key. Only level 60/70/80 attempts are traced under NAXX_CHALLENGE_LEVEL_OBSERVATION=1. The existing post-step hook, XP arithmetic and veto remain intact. No native repository edit.

Existing staff-only observer registers the new hook and requires explicit ChallengeModes.DevelopmentXPAttemptDiagnostic=true (default false), development enrollment, ready schema, staff live socket and nonrandom account. It logs each snapshot rule's current lifecycle, phase, level, source and cap without character/account identity or persistent storage. A missing or unmatched phase, nested callback, logout or lifecycle change cannot authorize a reward. No automatic translation of this trace into trusted Transition inputs, and no new XP eligibility rules. Trace may help test equal-level completion before/after; no approved native collector or writer.

Pinned workflow IP b7403970e618c8e1807e3b2dd54fcf8c6a88ed5a differs from previously inventoried 40b101f750152edbd8d21a5a7ff19a7454baeb3a. Its OnPlayerLimitXPLevel applies bot cap or normal 60/70 effective progression cap, skipping excluded accounts and disabled IP; hasPassedProgression also respects realm progressionLimit and paid effective progression. This is not independently authenticated permission; no hardcoded tier fallback, IP mutation or new bot restriction. Playerbots candidate 346243e842e1d32147af2050cfd624ea7c0bfdc6 remains workflow pin. Need current live provenance, source audit, native compile and actual disposable before/after traces, including veto, equal cap, nested and interrupted events, before granting. Previous isolated independent IP permission workflow 51674816107 passed. No changes to core, IP or PB repositories or live realm.


## Quest provenance diagnostic and Playerbots audit — 25 December 2026

Native workflow 51767702243 job 160037453972 succeeded at e36e7f8; all three observation patches applied, all eleven selected translation units compiled. Policy workflow 51767702220 succeeded.

Pinned Playerbots 346243e842e1d32147af2050cfd624ea7c0bfdc6:
- XpGainAction.cpp Execute has its former additional XP call commented out; its legacy GiveXP helper still directly calls GiveLevel and sets XP. Do not infer dead-code status globally from this file.
- PlayerbotFactory.cpp Prepare (792–803), Randomize (826–865) and ClearEverything (1658–1670) call GiveLevel directly. Randomize has existing maintenance guard; Prepare and ClearEverything do not locally check it. No new bot guard or policy introduced; caller audit remains.
- InitQuests (3919–3954) directly completes and rewards quests using the bot itself as giver. InitInstanceQuests (3957–3970) and InitAttunementQuests (5750–5784) restore original level/XP after quest grants. A transient quest XP step is not sufficient proof of earned progression. Existing staff/nonrandom diagnostic gate is not a proof of actual player control.
- Pinned IP b7403970e618c8e1807e3b2dd54fcf8c6a88ed5a IndividualProgression.cpp UpdateProgressionState uses hidden quests 66000+stage and RewardQuest with the character as giver. A quest-source tag alone cannot distinguish administrative/progression marker grants from genuine quest completion. No assumption that those marker quests actually grant positive XP.

Extend existing disposable GiveXPWithSource seam with quest ID and self-issued reward observation from PlayerQuest.cpp RewardQuest (quest_id and questGiver == this). Other sources keep default zero/false, which is absence of quest metadata, not positive proof of origin. The paired milestone attempt diagnostic logs those fields; existing post-step hook, thresholds, XP math and normal quest behavior unchanged. Self-issued rewards may be legitimate; do not globally reject them or change eligibility without reviewed policy and source provenance. Quest identity and giver form are diagnostic only, not authenticated event identity. No new client packet, SQL, grant, live core or bot/IP change. Recheck native patch application/compile and real disposable traces before using this evidence.


## Native loop refusal tests — 25 December 2026
Quest provenance native run51768400007 job160039706130 succeeded; all observation patches applied and eleven selected TUs compiled. Existing native hook test suite only directly dispatched the successful XP observation. Extend its probe for paired attempt metadata, enable the existing level-observation macro only in its disposable unit-test build, and exercise actual Player::GiveXPWithSource at a fixture milestone with a deterministic OnPlayerCanGiveLevel veto. Assert same nonzero diagnostic attempt, before/no-increase phases, exact quest identity and self-issued flag, no accepted XP-step event, unchanged level, and existing veto XP clamp. A direct GiveLevel request must not emit XP evidence. Separate zero-XP and effective-cap test expects no attempts, accepted events or veto calls. No normal level completion or DB mutation in fixture; successful natural level progression still requires a fully initialized disposable realm and actual source/retention proof. This is one existing hook-test workflow, not a new test infrastructure or a production build. Native test execution pending. No grants.

## 25 December 2026 — XP call return observation
Prior lifecycle workflow51782304089 and native51782304106 passed. Pinned core cs_quest.cpp 505–512 GM online reward command invokes RewardQuest(quest,0,player), same self-issued context as some legitimate quests, IP markers and PB automated quest rewards. Do not use self-issued flag as global disqualifier or positive source proof. Existing phase1 is before final Player_XP write. Add phase4 after the existing cap/overflow handling and final in-memory XP write, only for last exact milestone attempt in one GiveXPWithSource invocation. A later attempted milestone clears earlier return candidate even if vetoed. No XP arithmetic, caps, veto, existing step dispatch or gameplay change. Cache correlates matching exact postimage, observed level >= milestone and <= cap, same character/source/quest/activation/snapshot and unchanged lifecycle. Refuses lower level, changed snapshot/lifecycle, duplicate/missing phase, no accepted step. Earlier milestones in a multi-milestone call remain step-only; intentional conservative diagnostic limitation. This is not proof of retained level after an outer RewardQuest or Playerbots factory returns, authenticated permission, thread ownership, continuous restrictions, persistence or grant. Tests cover readback and refusal, existing native veto tests expect two phases unchanged. Patch context checks sequentially against pinned core, actual compilation and successful retained natural level fixture pending. No core repository changes or new writer.
