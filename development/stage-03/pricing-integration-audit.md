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

## Trainer candidate checkpoint
- Profile migration and native regression run 50537949133 job 155939009356 passed, including all earlier SQL regressions, additive v2 pricing profile tests and 19 selected native units.
- Isolated core branch naxxramas/challenge-stage-03-pricing at f28a451580377850b77c6e50d3b83be41a17659a adds a final trainer price hook after existing trainer list mutation and after purchase offer modification, before affordability/debit. Earlier hook IDs and refund/direct-learning behavior retained. A final price veto removes a displayed offer or refuses purchase; ordinary characters return unchanged.
- Module 2a2566a82eca046f9d5d49304c4a2c68a7900f2b resolves active snapshot profile, uses actual spell/effect/skill-line metadata and bounded learn-spell traversal. Explicit riding skill grant takes precedence, profession evidence or tradeskill trainer selects profession, remaining class offers select class; pet-only offers unchanged. Unknown/mixed riding+profession/unsupported wrapper cases refuse rather than guess. Free offers stay free. No enrollment yet, so no runtime exposure of incomplete policy.
- Draft classification decisions (class mount wrapper granting riding, ambiguous mount trainer offers, pet scope) require catalog and owner review before activation. Existing list-only offer mutations may differ from buy-time offer policy: actual display/debit parity and direct MultiBot Bridge trainer paths still require verification. Hook placement alone is not proof of quote parity.
- Policy run 50538437349 passed with classification cases. Native workflow 49d2e17d4a29fbc8a0cfec548418f6c90c549d79 pins new core and selects 20 TUs incl Trainer.cpp. Run 50538437518 in progress at observation. No production modifications or stable merges. Next investigate mount item classification and shared vendor bundle quotation, retaining ordinary purchase path.

## Vendor and mount candidate — Part 02
- Core 64b1cfe11ea9f55a904f2b799589b7ea6cda98aa adds final per-BuyCount copper quote/veto in inventory list and purchase path; unchanged ordinary total rounding, existing stock/conditions/IP/extended-cost/refund processing retained. Opt-in uses checked quote-times-requested-count and refuses the existing overflow clamp instead of silently reducing quantity. No changes to item templates or sell/buyback.
- Module candidate classifies a mount-tagged item only with mounted spell evidence, or a learned mount from actual learn-spell metadata. Unknown/cyclic/unsupported evidence refuses the draft paid offer. Direct-use temporary mounted effects on other goods are not classified as learned mounts. Actual standard/custom item catalogue and all wrapper variants still need review.
- Zero-copper offers remain unchanged. Mixed copper + extended-cost offers conservatively refuse in this disabled candidate pending scope approval; not a proposed permanent gameplay restriction. No activation until approved mixed-cost and rounding policy, administrator overrides and all seven price categories are ready. Quote parity requires actual 3.3.5a client and bot route tests.
- Latest pre-vendor native trainer run 50538520124 completed success. New policy/native tests queued by this candidate; do not claim pass before results. No deployment, production changes, stable merges or publication.

## Flightmaster candidate — Part 02
- Exact preflight vendor/mount native run 50539241525 job 155943054101 SUCCESS, pricing policy 50539241513 SUCCESS.
- TaxiHandler SendTaxiMenu sends source, GUID, availability mask only; no fare fields in stock SMSG_SHOWTAXINODES. Existing ActivateTaxiPathTo ceils discounted route total/first leg, then movement generator recomputes and debits later legs using faction template discount. Reconnect uses characters.taxi_path text (faction plus remaining nodes). No client-visible multiplied quote demonstrated.
- Core 4a27ade8e938b3b899004c064212d07465bae688 adds opt-in NPC-only frozen per-leg quote hook; ordinary and scripted/spell flights retain original path. Quoted route checked for total affordability/overflow before initial debit; instant flight consumes total and standard flight first leg then saved subsequent fares. New tagged taxi_path encoding retains current already-paid leg for alignment; NextTaxiDestination removes matching leg; old format unchanged. No DDL. Candidate rollback requires no in-progress tagged routes before reverting core; old parser cannot interpret new marker. Exact route persistence and movement behavior remain untested.
- Module computes each leg from native effective discounted copper and frozen Flight profile; no repeated multiplication at resume. Per-leg rounding vs aggregate rounding remains provisional. Native compile expanded to 23 selected units, focused arithmetic tests for free legs, neutral, overflow, invalid and rounding. Existing per-leg charging can still be affected by funds spent during transit; no change to charge timing or safe mid-flight cancellation invented. Require approved resolution of payment timing, actual balance changes/interruptions, path start failure/refund, reconnect/map transition/BG interaction and accurate client quote/confirmation before activation. Stock taxi UI cannot be assumed to display changed price. Enrollment remains disabled; no production changes.

## Repair candidate — Part 02
- Existing NPCHandler passes guild flag by value to OnPlayerBeforeDurabilityRepair and calls central DurabilityRepair(All). Native paid single repair computes durability DBC loss, NPC discount and global repair rate, clamps zero to one, then withdraws guild money or checks/debits personal money before modifying item. Repair-all iterates items; ordinary personal return total is zero, guild return total tracks withdrawal. Keep these ordinary semantics unchanged.
- Core 348b03c8a7354bdd262542980b902685d3879997 adds paid funding veto at entry of both single and repair-all, plus final effective per-item price hook before any withdrawal, personal debit or durability change. No forced conversion of guild request to personal; non-NPC genuinely free calls with cost=false bypass new hooks. Module uses frozen Repair category and denies guild funding even neutral 1x, consistent with approved policy. Missing profile and overflow refuse. Focused arithmetic and funding tests, no new test framework. Ordinary partial repair-all behavior preserved in candidate; player-visible cost and aggregate/partial policy remain to verify. Paid direct bot routes receive central hook, but free factory maintenance and bot authorization still require integration review. Native compile pin updated; no actual gameplay or activation.

## Bot pricing compatibility candidate — Part 02
- Flight and repair exact native runs 50540154815 and 50540374240 completed SUCCESS. Pinned Playerbots TrainerAction directly debits/learns except existing Plainsrunning rite; BuyAction and RepairAllAction temporarily grant gold and restore previous balance. Bridge builds separate trainer quotes and direct learning; vendor calls native debit after raw precheck. TaxiAction already routes NPC flights through ActivateTaxiPathTo. Stage 2 maintenance flag covers guarded factory paths; manual Maintenance/BiS/AutoGear entry points additionally restricted only for active pricing.
- Core 8ebc219213862b573bd6eff3fd11364757db1a78 adds snapshot-derived in-memory RequiresNativeNpcServicePricing (not persisted independently) and native QuotePayableSpell/TryTeachQuotedSpell using current interaction/eligibility, existing custom offer, final price hook, price equality at purchase, native debit/refund path. Ordinary TeachSpell retains original behavior. Native accepted purchase is not proof every learned wrapper succeeded; delegated reporting and cast outcome need actual gameplay checks. No change to ordinary bots or trainer data. Preserve fixed 150000-copper Greater Plainsrunning rite (spell 90068 / NPC 3690) and existing offer gate, unless owner explicitly changes that service.
- Scoped patches in this repository applied only to exact disposable Playerbots and Bridge revisions, after existing Stage 2 Bridge patch. Active pricing bypasses temporary gold grants, delegates trainer purchases to native path, checks actual funds and quote, updates vendor prechecks; paid bot repairs use actual balance delta for display. Existing ordinary gold cheat and other currencies unchanged. Not yet upstreamed to respective integration branches; final installation packaging required. More bot routes, including direct budget and free maintenance paths, actual IP restrictions and quote display acceptance remain to review. New native workflow checks patch application and 26 selected translation units. No enrollment enabled.
