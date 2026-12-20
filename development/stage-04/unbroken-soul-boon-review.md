# Unbroken Soul — owner review of initial permanent boon schedule

20 December 2026 — Stage 4 isolated planning, no gameplay values approved
by this document. Owner requested permanent boons at 60/70/80, liked
durability-loss and repair-cost reductions, requested lower starting
reputation and repair rates climbing by expansion, and small additional
rewards per completed raid. Option A standard recovery is separately
approved; it does not settle permanent boon retention.

## Proposed modest schedule (not implementation defaults)

| Highest verified earned Hardcore level | Durability loss reduction | Repair cost reduction | Positive reputation gain |
|---|---:|---:|---:|
| 60 | 5% | 2% | +1% |
| 70 | 10% | 4% | +2% |
| 80 | 15% | 6% | +3% |

Highest earned tier replaces lower tier, never stacks tier auras. No
automatic qualification from current level, GM level, purchased progression,
legacy records, or character transferred to a new tier. Raid rewards remain
separate from these proposed numbers; do not increase these percentages
for each raid without an explicit approved schedule. No new achievement
below level 60. Dedicated titles always revoked at authoritative death.

Recommendation: retain earned mechanical boons after Hardcore failure
because they are permanent achievements, but end further accrual on failure;
Tarnished Soul is the recovery mark and Unbroken Soul is not an assertion
of active Hardcore. Alternative: revoke mechanical boons on failure,
preserving earned achievement history. Owner must select. Cosmetic mark
never adds a penalty. Normal configured Spirit Healer recovery (Option A)
must not be silently changed by the proposed boon. Recommend normal
recovery calculation without reduction on that single recovery; later
ordinary eligible events use earned benefit if retention is approved.

## Native integration constraints verified against core
bffb3f51adbaf73db2546c6d432cbcd8651998e4

- Player.cpp 4846–4890 DurabilityLossAll and DurabilityLoss apply percentage
  losses per item, minimum one point. 4890–4949 DurabilityPointsLossAll,
  DurabilityPointsLoss and DurabilityPointLossForEquipSlot handle integer
  wear/restoration and broken-item stat transitions. A naive integer
  reduction of every single-point event makes all wear free. Recommend
  first scope percentage-based ordinary loss only, preserving existing
  minimum-one behavior, preventive auras and all fixed/scripted point
  changes. Do not claim reduced combat wear without a separate reviewed
  fractional carry or probability policy. No new hooks installed.
- Player.cpp 4950–5011 ResolveDurabilityRepairPrice applies ordinary
  discount and realm rate, minimum native one copper, then the existing
  final repair hook. Cost of Living's exact quote and confirmation must
  use a single deterministic combined result; recommend apply earned
  repair reduction after approved Cost of Living effective price, floor
  once at the final discount step, preserve zero and minimum one copper
  for nonzero input. Guild repair funding restrictions unchanged. Native
  OnPlayerGetReputationPriceDiscount affects vendor/trainer/taxi as well
  as repair; do not use it for repair-only bonus. No double-discount or
  new independent charge/receipt path. Actual hook order and bot/native
  parity still required.
- ReputationMgr.cpp 323–478 uses OnPlayerEvaluateReputationReward for
  primary and spillover legs before realm gain rate, rounding, caps and
  application; IP 40b101f750152edbd8d21a5a7ff19a7454baeb3a
  IndividualProgressionPlayer.cpp and IndividualProgressionCapitalReputation.cpp
  already consume that hook for capital restrictions and grey quest policy.
  Native spillover basis captured before primary adjustment. Recommend
  bonus only on allowed positive incremental primary quest/creature
  reward, after IP evaluation, no bonus on losses, denied/zero rewards,
  absolute standings, admin or unknown sources, or spillover. Preserve
  existing caps/rounding and never bypass an IP veto. Existing mutable
  hook order does not prove it runs after IP; need a narrowly reviewed
  composition path rather than relying on module load order. No runtime
  changes or new generic reputation multiplier.
- Verify exact installed data, durable earned level evidence, retention,
  asset IDs, title exclusivity, combined pricing and existing IP rules
  before enabling. Use disposable fixtures for each tier, denied/grey
  reputation, negative/zero amounts, capped standings, min repair copper,
  max money, ordinary/nonparticipant/Playerbot and other challenges,
  death/recovery/relog and crash. No tests claimed for proposed numbers.

Owner review: approve or amend schedule, percentage-only durability scope,
positive-primary reputation scope, single recovery exception, and whether
earned mechanical boons survive death. No fee, new penalty, grant,
revocation, DBC/SQL changes, production or Stage5 authorized here.


## Owner approval and isolated implementation — 20 December 2026

CosmicCuddle explicitly approved the above percentages and compatibility
rules, including permanent retention of earned mechanical benefits after
Hardcore failure. The preceding proposal is now approved for isolated
development. Highest verified earned tier replaces lower tiers; no new
accrual after failure. Tarnished Soul remains cosmetic, Hardcore-specific
titles are removed on death, and ordinary Spirit Healer recovery remains
unmodified. No percentages allocated to raid rewards yet.

ChallengeUnbrokenSoulPolicy.h implements the fixed approved schedule and
highest-tier selection using exact stored event identity and independently
verified entitlement evidence. Failed lifecycle retains verified pre-death
milestones; a same-second death boundary is held, not assumed. Current
character level is not an entitlement. Corrupt/uncertain evidence returns
an explicit invalid/hold status, not a revocation decision. No current
level or historical achievement backfill. Only active HC may accrue.

Repair computation uses the existing Cost of Living quote, rejects any
funding or overflow refusal before applying the reduction, floors the
final discount, keeps free prices free and positive prices at least one
copper. Personal boon does not discount guild-funded repairs (engineering
safeguard: do not use a personal benefit to alter shared guild funds).
Percentage durability adjustment is before native minimum-one rounding
and excludes recovery, fixed and scripted/unknown loss; no direct item
mutation. Positive incremental primary quest/creature reputation may
receive the bonus only after contextual IP permission, preserving other
sources, spillover, negative/zero and absolute amounts; no IP veto bypass.

The header is included for native compile only; regression tests exercise
the approved schedule, retention, stale/corrupt evidence and calculation
boundaries. Actual verified level evidence writer/reader, exact native
effect hook ordering, guild/ordinary/bot parity, final assets and
durable delivery still need review. No actual grant, pricing change,
resurrection, spell, SQL change, production or Stage5.


## Native repair quote shadow integration — 20 December 2026

The existing final repair-price callback now uses QuoteRepair with Tier::None
for Cost of Living participants. This is the existing quote/funding/cap
calculation with no boon applied. Nonparticipants retain the original
unchanged price. InspectRepairQuotes compares hypothetical 60/70/80
values against the accepted baseline and refuses a mismatch rather than
double-scale it. No real tier is selected from level, cached snapshot,
ledger, title or aura. Test coverage includes exhaustive neutral parity
over repair multiplier quarters 4..20, 0..1000 copper, personal/guild
funding and money-limit cases, invalid profile, zero/minimum one copper,
and mismatched/overflow baseline.

Under the existing compile-time observation macro only, an explicit
DevelopmentBoonRepairDiagnostic setting (default false) enables staff-only
shadow logging on an actual item repair price callback, provided the
development snapshot setting, schema readiness, attached in-world GM
socket/nonrandom account and HC snapshot checks pass. Log native and
current copper and hypothetical tier quotes; those amounts are never
charged. No query, new grant, new command, payment journal, durability
mutation or fixture entitlement. A rejected Cost of Living quote still
returns false before the diagnostic. The same native callback serves
quote and charge paths, so the diagnostic may run multiple times per
item/request; each line is an observation, not proof of a charge.
Other modules may still modify or veto the final price. No real client
trace, repair execution, default-build test or durable delivery yet.
No new gameplay policy, core patch, schema, production or stable merge.


## Native durability shadow and optional schema safety — 20 December 2026

Pinned core bffb3f51adbaf73db2546c6d432cbcd8651998e4:
Unit.cpp 13859 native death loss, Player.cpp 872 environmental fall loss,
NPCHandler.cpp 278 Spirit Healer percentage loss. Player::DurabilityLossAll
4846–4869 traverses equipped and optionally carried items; DurabilityLoss
4872–4890 computes points with native minimum one; fixed point combat wear,
scripted changes, preventative auras and item stat transitions are separate.
The disposable durability-observation.patch (applied after the XP patch)
labels the three known call sites, keeps original DurabilityLossAll
signature as unknown source, and adds a const-player observation before
the existing loop. No native loss calculation or item mutation changes.
Default module build has no observation listener. The optional development
macro plus DevelopmentBoonDurabilityDiagnostic (default false) registers
staff-only shadow comparisons for attached GM/nonrandom HC snapshots.
Native death/fall fractions yield hypothetical tier percentages. All
healer events remain neutral in this diagnostic because the native callback
cannot yet certify the exact deliberate recovery; this is not a decision
to remove the approved bonus from future ordinary healer events.
Unknown/scripted/fixed paths remain unchanged. No real tier selection,
discount, equipment changes, new entitlement or durable writes.

Separately, pinned MySQLConnection.cpp 700–708 aborts on ER_BAD_FIELD_ERROR
and ER_NO_SUCH_TABLE. ReadLevelEvidenceDiagnostic now checks metadata for
all four required InnoDB tables and sixteen columns before its data SELECT.
Missing/partial schema returns Unavailable without issuing the optional
data query. Presence only, not full type/key/schema certification or
concurrent-DDL protection. Never run during schema migration. Actual
metadata SQL tested in disposable schemas for absent table, full schema
and intentionally missing column, without modifying existing fixture
records. No production DB operation. Still need native runtime traces,
exact durability effect application and shared writer/receipt provenance.


## Native post-IP reputation shadow — 20 December 2026

ReputationMgr.cpp at pinned core bffb3f51adbaf73db2546c6d432cbcd8651998e4
has two primary application paths: SetReputation evaluates the existing
contextual hook, retains the original spillover basis, applies separately
evaluated spillover, then calls ApplyOneFactionReputation if a primary
faction exists and is not spillover-only. SetOneFactionReputationWithContext
also evaluates the contextual hook first. IP's capital policy participates
in that evaluation; module ordering is not assumed to place an independent
mutable hook after IP.

The disposable reputation-observation.patch adds const-player/by-value
amount observation at the primary application boundary in those two
paths, only after successful contextual evaluation. The native amount,
spillover logic, rates, rounding, rank caps and final standing veto remain
unchanged. No observation on denied contextual evaluation or direct
spillover legs; the observed amount is before final native application,
not a receipt or evidence of an actual gain. No core repository commit.
The patch follows XP and durability patches in the disposable CI checkout.

Under the existing observation macro, DevelopmentBoonReputationDiagnostic
(default false) plus staff/snapshot/schema/connectivity checks enables
shadow comparisons. Only positively identified quest or creature source
with nonzero source ID, incremental positive primary amount is increased
in the hypothetical calculation. Spell, account-sharing, bot seed,
administrative, unknown, absolute and negative/zero amounts stay neutral;
no IP veto bypass. Source IDs are contextual observations, not proof of
legitimacy. No real boon selection, grant, faction mutation or persistence.
Regression tests cover the three approved percentages, exclusions and
nonfinite/overflow refusal. CI also compiles ReputationMgr.cpp and
IndividualProgressionPlayer.cpp alongside the nine prior native units.
Real disposable faction traces, cap/rounding/grey quest and spillover
parity, exact installed IP state, earned receipt and actual effects still
require verification. No production, stable merge or Stage 5.


## Full executable and bounded native test gates — 20 December 2026

The previous eleven selected translation units passed at code head
f134a196332df3b34cc594ea80955275f857c4d3. The Stage 4 full-worldserver
workflow uses the same eight dependency pins and five disposable patch
steps as the selected-unit workflow, and the established Stage 3 full
link/CLI procedure. Build with the staff-only observation and recovery
preview macros, not synthetic fixture seeding. No deployment, install,
database connection, release artifact, or realm startup. Trigger only
on its workflow file or manual dispatch, not every ordinary code push.

A separate unit_tests-only workflow reuses the previously successful
Stage 2 test harness and real scripts-library linkage. It copies the four
original tests and four new focused tests to disposable core, defines
NAXX_CHALLENGE_TEST_FIXTURES only for this test build, and checks actual
ScriptMgr XP and reputation observation dispatch, the native zero-loss
durability wrappers, and unchanged ordinary repair dispatch. The probe
does not stand in for an actual earned-level event, actual IP faction
evaluation, item wear or a debit. No synthetic reward tier, command,
database record or staff diagnostic enablement in the test. It does not
build or distribute a worldserver with test fixture seeding enabled.

Required later disposable realm checks: verify actual stage-4 startup
with appropriate schema and data, connected eligible staff snapshot,
observed quest/kill/explore steps and cap denial, actual repair quotes
versus debits, native death/fall/healer/fixed durability paths, positive
primary versus grey/denied/capped/spillover reputation and relog behavior.
Use reviewed fixture data only; don't enable active reward effects without
the trusted earned-event and durable writer authority. Both new CI gates
require results before marking passed. Carry forward all earlier custom
data, assets, raid, title and recovery acceptance obligations. No Stage 5.
