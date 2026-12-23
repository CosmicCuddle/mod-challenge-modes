# Machine-confirmed payment settlement — joint review proposal
23 December 2026. Coordination #91 comments 8007378081 and 8009430715. No migration, callable ABI or runtime activation approved.

Existing character_pricing_schema.sql resolution 0 is open, 1–3 require human reviewer and nonblank note. Preserve all existing rows and meanings. Propose distinct machine-confirmed terminal outcome (candidate 4, not reserved until agreed), null human reviewer, exact immutable machine evidence reference. Do not overload human notes or invent reviewer GUID. Unique generated open_guid must continue blocking all service kinds until terminal transition commits.

## Required evidence and ordering
1. Original open attempt, character, service kind 4, frozen quote/run and exact single-item intent match the writer's canonical receipt; positive exact debit and durability postimage, original owner reconciliation and terminal authority verified by existing writer. No client assertions, inferred balance differences or new owner registry.
2. Durable evidence binds attempt ID, canonical intent/receipt identity, original owner lifetime and reconciliation evidence. Exact types, uniqueness, foreign-key feasibility and retention depend on shared writer schema; do not invent a competing receipt table or copy credentials/session secrets.
3. Under existing owner gate, lock exact journal row and validate still open, compare immutable evidence, persist evidence reference and terminal state in one guarded transaction. Only after positive durable terminal acknowledgement may the existing writer release authority. No release on timeout, ambiguous commit, mismatch or failed reconciliation.
4. Repeat same confirmed terminal observation is read-only idempotent; conflicting receipt or terminal outcome holds for review. No second debit, repair, refund or fabricated human review. If crash after terminal commit before release, reconcile exact terminal receipt under shared writer recovery before release. If crash before terminal commit retain open journal. No age-based expiry.
5. Human outcomes 1–3 remain unchanged; machine path must not bypass human review of ambiguous legacy attempts. Existing rows without exact evidence remain open or retain historical terminal status.

## Migration review gates
Agree exact receipt and reconciliation ABI, durable reference storage and atomic transaction ownership first. Then prepare additive migration with explicit old/new CHECK constraints, preserve unique open_guid, verify existing rows and old readers, refuse mixed-version writers. Test disposable upgrade and rollback; rollback after machine terminal rows exist must preserve evidence and cannot blindly restore old constraint. No live SQL in this proposal.

## Acceptance matrix
Positive exact repair receipt; missing/wrong attempt, guid, service, intent, receipt, owner or reconciliation; stale/duplicate terminal authority; concurrent human resolution; transaction rollback; lost acknowledgement before/after commit; restart before release; unrelated journal unchanged; unique open attempt retained until commit; historical 1–3 unchanged; no fake reviewer; ordinary/free/guild repair behavior unchanged. Native gameplay and combined core/module testing remain mandatory.
