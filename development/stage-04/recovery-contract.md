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

## Native Spirit Healer preview (no recovery execution)

Audit exact Stage 3 core: HandleGossipHelloOpcode validates NPC and conditions but runs AI after ordinary script dispatch; HandleSpiritHealerActivateOpcode independently validates the healer and calls SendSpiritResurrect (50% restoration, sickness flag, configured durability loss, corpse bones and graveyard movement). Existing post-veto alive check prevents those side effects for failed Hardcore. Generic creature gossip select invokes AI before script callback, so do not rely on that hook alone. Stage 4 core bffb3f51adbaf73db2546c6d432cbcd8651998e4 adds two default-allow PlayerScript interception hooks before ordinary Spirit Healer gossip/activation and early gossip selection (after existing Cost of Living reserved dispatch, before AI). No resurrection code changes. Module preview is compiled only with NAXX_CHALLENGE_RECOVERY_PREVIEW=1 and further restricted to the existing staff-only development setting, valid socket/non-random account, ghost, reachable actual Spirit Healer, native conditions and exact durable eligible death. Opening and advancing uses attachment-local monotonic menu sequence, separate overview and final menus, same NPC/session/map/instance/death/run identity, 30s monotonic expiration, zero BoxMoney, explicit cancel, no extra packet data; stale/duplicate cannot confirm new menu. Final confirmation is explicitly labelled preview and performs no writes, resurrection or aura. Existing death gate and reward behavior unchanged. Current proposed menu prefix/option IDs require installed custom-collision review; client rendering, nonparticipant and bot delivery, cross-session stale context, continuous interaction, all native routes and actual durable recovery remain unverified. No public activation, no new policy for sickness/durability, no receipt writer, no automatic recovery. Focused CI compiles two module and three core units with preview macro and exact dependency pins; pure tests cover menu transitions. Do not treat preview or compile as gameplay acceptance.


## Superseded preview and complete frozen-state revalidation

20 December 2026. New healer interaction clears the attachment's previous
preview and context before checking eligibility; this includes refused
interactions. Retains monotonic sequence and existing exact menu/NPC/session
checks. ReadPreviewDeath now compares full frozen nonpricing snapshot:
selected mask, schema, ordered slot/handler version, binary32 XP bits,
disable level, item quantity and all four reward maps. Requires the newly
loaded snapshot to still be supported and every rule lifecycle/status/end
time/death level to match the cached state. Unintegrated pricing profiles
are refused, not silently dropped. No change to public rules; staff preview
only. Reload still is not an atomic write fence or proof of ownership.

Native consequence review: pinned core bffb3f51adbaf73db2546c6d432cbcd8651998e4
NPCHandler.cpp SendSpiritResurrect invokes ResurrectPlayer(0.5f,true), checks
alive before applying configured durability, consumes corpse into bones
and may move the character to the corpse's closest graveyard. Player.cpp
ResurrectPlayer checks all resurrection vetoes before mutation, restores
health/mana/energy and clears rage, updates zone/visibility and item auras,
calls OnPlayerResurrect with mutable sickness flag, then applies ordinary
level/config-dependent sickness. These are multiple side effects, not a
durable service receipt. OfflineResurrect also removes corpse and sets a
login flag; must remain outside recovery permission. Existing saved-alive
failed login and ordinary resurrection veto unchanged. Active IronMan has
its independent resurrection veto, and the supported isolated fixture
already refuses Hardcore+IronMan overlap. Do not weaken either.

Owner decision required before actual recovery consequences:
- A (recommended): apply normal configured Spirit Healer sickness and
  durability rules to the one deliberate recovery. Tarnished Soul remains
  permanent cosmetic only (no additional stat penalty). Retain existing
  corpse and graveyard behavior and other compatible challenge rules.
- B: waive ordinary sickness and durability for this one recovery only.
  Tarnished Soul still cosmetic; ordinary future deaths retain existing
  mechanics. Same corpse/graveyard behavior.
Neither choice is implemented or approved by this record. No new gold fee,
stat penalties, automatic legacy recovery, or blanket gate bypass.
Unknown historic death level remains held; shared durable writer, asset
identity, exact effect/receipt, crash/relog safety and integrated gameplay
are still mandatory. The preview does not resurrect.


## Owner decision — Option A approved (20 December 2026)

CosmicCuddle explicitly approved Option A for isolated Hardcore recovery
development. The standard Spirit Healer consequences are now the selected
rule, superseding the previous pending A/B choice: ordinary configured
resurrection sickness and durability loss, ordinary corpse/graveyard
handling; permanent cosmetic Tarnished Soul with no additional stat
penalty, no new fee. Preserve failed Hardcore history and compatible
challenges; no automatic bot or unknown historical death recovery.
Preview text reflects this choice but explicitly states no resurrection.
The isolated preview also reads the existing enrollment marker and
Challenge Modes payment fence; missing/unknown marker or pending/unknown
payment refuses the preview. This precaution is not an attached-player
writer lease or an atomic fence. Normal resurrection gates unchanged.

### Concrete execution boundary and acceptance (not yet implemented)

Use the existing native Spirit Healer consequence path once, rather than
duplicating or hardcoding sickness, durability or graveyard logic. A future
authorized entry must be scoped to the exact attached character, session,
original death, current ghost, final confirmation, reachable healer and
single operation; independently preserve every other resurrection veto.
Never turn a pending receipt into a general permission to resurrect.
The current SendSpiritResurrect returns void and ResurrectPlayer can return
without effect; alive afterward alone does not certify durability, corpse,
movement or a durable save. No execution is permitted until reviewed
attached-player ownership, exact effect receipt and safe failure recovery
are available. Do not replay the entire native service after an ambiguous
commit, since durability can be applied again. Do not mark delivered merely
from an accepted receipt or from a living character. Recovery does not
convert the original failed rule to completed or reactivate Hardcore.

Isolated acceptance matrix (not run):
1. Compare ordinary Spirit Healer and approved recovery for identical
   cloned ghost fixtures at level 11, 19, 20 and 60 (configured sickness
   threshold and rate captured, ordinary death damage already applied);
   check health/powers, sickness aura/duration, equipped and bag durability,
   corpse and destination. Native callbacks may affect these, so compare
   observed behavior rather than invent a fixed result.
2. Cancel, expired/replayed confirmation, changed healer, logout, failed
   marker/DB read, open service payment, denied other-rule resurrection,
   level-10 or unverifiable original death: no effect or receipt mutation.
3. Interrupt before acceptance, after durable acceptance, at each native
   effect boundary, during save/commit and after durable delivery before
   acknowledgement. Compare persisted character/receipt/corpse/durability
   state after restart. Unknown outcomes held for reconciliation, never
   speculative resurrection, repeat durability loss or automatic refunds.
4. Delivered recovery: validate exact receipt and original death, no HC
   title reinstatement, other active rules and unrelated reward history
   preserved, cosmetic aura only after independently approved assets;
   later normal death retains existing resurrection behavior.
5. Ordinary non-HC and bot routes remain unchanged. No automatic bot
   acceptance; no public activation or production testing. Use disposable
   instances, backed-up synthetic characters and exact source/asset pins.

The current DBC and installed SQL evidence, shared writer integration
(#91), actual native delivery, durable ordering and gameplay acceptance
remain unresolved. No schema change, new writer, resurrection call, aura
application or production deployment in this checkpoint.
