# Stage 5 — protected catalogue successor preparation (offline only)

This is a narrowly scoped development review tool, not a publishing service, administrator authentication system or installed-release authority. Owner approval of Revision 2 difficulty is isolated only. No public catalogue or production release is authorized.

## Historical formats

The exact schema 2 reader is retained privately from commit e611f784955f990958f398662bcdf292ad7bc838, blob 5c1378aafc9225bf1fe6e550ee129b15f7fadf13, with a provenance comment. The offline reviewer uses the reader appropriate to each record, hashes original canonical content without conversion, and carries preset revisions and retirement across the schema transition. A return to schema 2 after schema 3 is refused. The current player/administrator loader still accepts schema 3 only. No public schema 2 release is known; the test history is synthetic. Keep historical readers outside the player archive.

## Trusted successor check

`reviewSuccessor(history,candidate,trustedCheckpoint,expectedCandidate)` requires the full ordered version/digest checkpoint and independently reviewed candidate version/digest. It recomputes every historical digest, refuses omitted/reordered/modified records, validates the current candidate schema, checks exact consecutive version and preset lifecycle, and compares candidate digest. Returned status is development-successor-reviewed-only; it is not an approval, signature, published manifest or server permission. No initial empty history is accepted by this successor API. A separately approved initial anchor is required for genesis.

Canonical content SHA-256 (sorted object keys, preserved array order) identifies the parsed manifest, not exact raw file bytes, the compiled worldserver, the effective configuration, or an authenticated owner. Trusted checkpoints and expected identities must come from independently protected review records, not from the submitted history/candidate. The helper does not authenticate those inputs; callers able to substitute all inputs could obtain a matching result. No persisted history, atomic update, concurrent publisher fencing or release credentials are implemented.

## Remaining publication boundary

Before a real release: establish protected owner authorization and independent approved source/build/config/manifest evidence; retain the initial anchor and append-only digest history; verify actual installed supported/enabled rules and approved published choices; bind reviewed exact artifact bytes; enforce one successor atomically; coordinate server and website identity with fail-closed enrollment during mismatches. Plan rollback as a new reviewed successor and preserve all existing run snapshots/rewards. Stage 6, #91, #93 and mandatory Stage 3/4 integration remain open. No hosting, live server or database actions in this checkpoint.
