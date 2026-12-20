# Stage 3 controlled acceptance checkpoint

Owner: CosmicCuddle. This is an isolated development test plan, not enrollment,
release or production authorization. Preserve every Stage 2 carried obligation
in [runtime-acceptance.md](../stage-02/runtime-acceptance.md).

## Current exact candidate

- Core `e99916e1e5556f8e0c764c794df89bcee9eba400`; module gameplay baseline
  `e38e0493181bde7a95d132c4dd36249e3f9e5a40`.
- Pricing and native run [50558111692](https://github.com/CosmicCuddle/mod-challenge-modes/actions/runs/50558111692)
  and [50558111658](https://github.com/CosmicCuddle/mod-challenge-modes/actions/runs/50558111658)
  passed. Native job 156002107944 checked exact patches, disposable SQL,
  snapshot invariants and 31 selected translation units.
- A complete Stage 3 link has not yet been established. The new one-shot
  full-worldserver workflow reuses Stage 2's previously successful runner,
  configuration and CLI smoke boundary with exact current native-workflow pins
  and both pricing patches. No install, artifact publication, realm launch,
  credentials or live database access. A green full link is not gameplay
  evidence; no automatic repeated full build on ordinary source pushes.
- Not a complete installed-stack reproduction: custom Naxxramas Core, actual
  server module inventory, actual SQL/DBC/client data and evolving Character
  Services integration still need compatible exact pins.
- Coordination #91 remains blocked awaiting the shared writer response.
  Payment journal is unwired, interruption log records are not durable
  receipts, and Cost of Living enrollment stays disabled.

## Controlled acceptance cases (all unexecuted gameplay)

Use isolated synthetic characters, separate disposable databases and an
approved test-only seeding path after review. Do not bypass the production
enrollment gate or test on the live realm. Record exact refs, fixture, expected
and observed amounts, before/after service state, relevant sanitized logs and
pass/fail/blocked. No real player or financial details in repository evidence.

| Case | Expected evidence |
|---|---|
| Native price categories | Compare ordinary and pricing character at same effective discounted base; verify exact 2.5/2.5/3/2/1.5/2/2 preset, independent rates, zero and overflow cases. |
| Trainer and custom rite | Actual taught spell/skill, prerequisites, failed teach, sufficient and insufficient funds; pet-only exception and Greater Plainsrunning actual row/quest gate remain unchanged. |
| Vendor | Exact BuyCount bundle times quantity, stock, alternate/duplicate offers, capacity, mixed copper/token/honor/arena, actual delivery and uncertain receipt; no automatic retry or cheat-funded purchase. |
| Repair | Single and all, exact item identities and total, insufficient funds, changed durability, guild refusal, cancel/expiry/stale menu, ordinary free maintenance. |
| Native flight | Stock 3.3.5a gossip rendering and round trip; quote/confirm/cancel, actual full debit, startup reversal, route progress and reconnect no repeat debit, instant restriction and ordinary/scripted travel unchanged. |
| Interruption | Normal arrival, forced teleport, cross-map failure, BG transfer, invalid resume and logout; logs distinguish observations, no automatic post-departure refund or inferred compensation. |
| Delegated bots | Real chat routing, exact name:ID, wrong bot/master/session/service, two bots with equal IDs, ordinary bot receiving broadcast, expiry, no funds change on quote, no automatic follower/repair spend. |
| Persistence | Pending journal, committed vs refused vs uncertain outcome, relog/restart, other writers and reviewed disposition; blocked until #91 compatible API and ownership/ordering are proven. |
| Preservation | Full Stage 2 matrix, IP gates, custom scripts and SQL/DBC, installed-stack pins, legacy/ordinary character behavior, backup and rollback. |

## Exit boundary

Full link is an independent development gate only. Final runtime and durable
payment acceptance remain mandatory; no production enrollment, stable merges,
deployment or Stage 4 commencement. Do not expand speculative infrastructure
or continually rebuild an unchanged candidate while waiting for #91.
