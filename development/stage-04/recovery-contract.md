# Stage 4 — Hardcore Recovery development contract

Owner: CosmicCuddle. 20 December 2026: owner agreed to proceed independently,
defer the shared payment integration and carry it forward as a mandatory
release requirement. Scoped Stage 3 development checkpoint, not complete
gameplay acceptance. Stage 3 base bd230858f89a391b72609e4b34be3a5e6431a1c4, core
e99916e1e5556f8e0c764c794df89bcee9eba400. Preserve the Stage 2 and Stage 3
runtime acceptance checklists and #91; no payment journal execution, new
writer registry, stable merge, enrollment, deployment or release.

## Confirmed requirements

The authoritative v1.4 review is recorded in the rolling handover: recovery
only after a death at level 11 or above; any Spirit Healer; deliberate second
confirmation; permanently leave Hardcore, preserve other compatible rules;
permanent visible cosmetic Tarnished Soul, 0% stat penalty; no automatic bot
recovery. Failed/unrecovered characters remain blocked from ordinary
resurrection. Record death level at the authoritative death event, never
infer it from later level. Preserve existing legacy deaths and reward records.
The original v1.4 PDF was not rediscovered in this session: older v1.3
retrieval corroborates the confirmed rules, but does not replace v1.4.

## First isolated policy

Existing Stage 2 StoredRuleState uses Active/Failed/Completed and records
deathLevel and endedAt from the durable death row. Do not conflate recovery
with ordinary completion: failed remains failed for rewards/history. New
pure policy models a separate acceptance/delivery receipt linked to original
death evidence; before receipt, only a verified failed level >=11 may be
offered recovery. Pending acceptance is not permission for ordinary
resurrection; delivered is a separate verified outcome. Missing or malformed
evidence fails closed. No runtime caller, database table, resurrection, aura,
or change to existing live gates in this checkpoint. The representation is
an engineering candidate, not a certified crash recovery mechanism.

## Pending decisions and integration

Confirm original v1.4 and any subsequent owner decisions about native Spirit
Healer sickness/durability, legacy deaths with unknown death level, previously
completed Hardcore rewards and exact recovery consequences before implementing
them. No guess or automatic historical eligibility. Allocate cosmetic spell
only after actual custom DBC/ID and client asset review. Audit native spirit
healer interactions, session/NPC/ghost/graveyard revalidation, one-use second
confirmation, attached writer/dirty state and crash recovery. Pending/delivered
transition requires reviewed durable ownership and service-specific receipt;
do not bypass existing resurrection vetoes or introduce a competing writer.
Test threshold, cancel, duplicate, relog, restart, other active rules, bot
non-auto acceptance, normal resurrection and aura persistence. No public
activation. Stage 5 not authorized.

## Additive receipt schema checkpoint

One new development-only table, no changes to earlier schemas, reward claims or legacy settings. Primary key is character GUID, FK requires an existing authoritative death record; stored death level/time must match that original row when reading/transitioning. CHECKs enforce level >=11, monotonic timestamps, pending phase 1 (no delivered timestamp) or delivered phase 2 (timestamp required). The FK alone cannot prove repeated death identity or failed lifecycle, and privileged SQL can bypass conditional transition policy; mismatches must fail closed, not auto-repair. Disposable SQL fixture exercises exact identity guarded acceptance, rollback/commit, one receipt, stale/duplicate refusal, conditional terminal delivery, unchanged other rules and history, and detectable corruption. Simulated SQL delivery is NOT native resurrection or durable service proof. No production writer, native reader, schema admission changes or aura yet. Future runtime binding needs verified ownership and actual effect acknowledgement; do not invent a replacement for shared writer. Old binaries must not be used against recovered characters without a reviewed data-preserving rollback plan.

## Read-only native validation checkpoint

LoadRun now selects six receipt columns in the same original snapshot query, joining on the requested character rather than an individual milestone or rule. Strict nullable decoding uses explicit SQL phase 1/2 mapping, exact GUID, valid timestamps, threshold and original death level/time. Reject inconsistent repeated joined rows and receipts without a run or valid failed Hardcore lifecycle. Store read-only state and receipt alongside the existing snapshot without changing failure, reward or resurrection gates. Startup schema readiness includes 11 InnoDB tables/67 expected columns; a Stage 3-only partial schema fails closed under the previously approved partial-schema policy. All-zero absent schema retains existing behavior. This is only a table/column/engine readiness check, not proof of every key/constraint or concurrent writer ordering. No automatic reconciliation or resurrection even if a delivered row exists. Existing saved-alive failed login refusal remains deliberately unchanged until verified delivery integration. Old binaries must not be used for actual recovered characters. Focused native compile uses exact Stage 3 pins and both existing patches; no full link or gameplay claim. Pure decoder tests cover malformed partial join, wrong GUID, unknown phase, missing/invalid timestamp, out-of-range level, and original identity mismatch.
