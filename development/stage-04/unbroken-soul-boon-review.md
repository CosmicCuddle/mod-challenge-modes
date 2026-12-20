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
