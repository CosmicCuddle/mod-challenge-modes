# Stage 3 — Cost of Living integration audit

Owner: CosmicCuddle. Specification v1.4, pp. 2, 5, 6, 7 and 13–15.
Stage 2 scoped acceptance approved; all its outstanding tests remain mandatory.
No production installation or stable merges. Draft name and rates are not approved defaults.

## Pricing contract
Seven independent quarter-step values (4..20 = 1.00..5.00x), immutable per run.
Neutral default in the internal policy is not a published preset. Apply exactly
one category after ordinary effective copper pricing; zero remains zero;
overflow refuses rather than wraps or caps. Guild-funded repair is refused,
not silently converted into personal payment. Preserve unrelated prices,
reputation, IP gates, custom trainer offers, sell/buyback/refund and other
currencies. Mixed-cost treatment and special custom service opt-ins need
confirmation. No global NPC/template or discount rate edits.

## Verified core candidate: 2630a2c0767e66ff5a991a1ab292748fb4733bb2
| Path | Verified existing behavior | Proposed integration / risk |
|---|---|---|
| Trainer.cpp SendSpells / TeachSpell | Reputation then OnPlayerModifyTrainerOffer, affordability, debit; direct-learning failure refunds moneyCost | Final shared category pricing after existing legitimate offer, preserve deny/verify flags. Audit later list mutation and class mount/riding wrappers. |
| ItemHandler.cpp HandleListInventoryOpcode / Player.cpp BuyItemFromVendorSlot | List sends floor(BuyPrice*discount) per BuyCount bundle; purchase currently floors quantity*BuyPrice*discount; gold component uses IsGoldRequired | Shared enrolled bundle quote and checked quantity multiplication; rounding distinction needs owner review. Preserve ordinary path, extended cost, conditions and actual-paid refund contract. |
| Player.cpp ActivateTaxiPathTo | Sum raw routes; ceil(total*discount), ceil(first*discount); instant debit total, regular first then later legs | Audit later leg debit, client DBC-derived display and custom spell taxis. Persist/derive consistent fare without double charging or charging spell transports. |
| NPCHandler.cpp HandleRepairItemOpcode / Player.cpp DurabilityRepair(All) | NPC discount hook, guildBank by value, per-item DBC costs and global rate then minimum one copper; repair-all loops; personal return amount currently differs from guild total | Refuse guild requests before any repair; enforce central cost path incl direct bot calls; preserve genuine free non-NPC repairs. Client-derived repair quote and partial repair-all semantics require actual client verification. |
| Player.cpp GetReputationPriceDiscount | Creature overload calls faction overload and both script hooks | Do not use shared discount hook for category pricing; double application and unrelated service risk. |
| MultiBotBridge pinned candidate | Direct trainer debit/learn, vendor prechecks, free maintenance repair | Audit exact quote/charge adapters before allowing enrolled altbot interactions; existing nonparticipant maintenance preserved. |

## Implementation checkpoint
Pure policy and exhaustive rate/category arithmetic tests committed. No new
rule ID, schema or gameplay hook is active yet. Next: design versioned
supplemental profile persistence compatible with existing Stage 2 snapshots,
then implement category classification with verified item/spell data and
transaction-specific pricing hooks. Do not silently change old rule IDs,
legacy flags or existing snapshots. Need resolve list/charge rounding and
client-local taxi/repair quote feasibility before claiming full coverage.
