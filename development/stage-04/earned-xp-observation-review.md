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
