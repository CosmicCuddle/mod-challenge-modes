# Stage 5 — release preparation evidence checklist (21 December 2026)

Scope: isolated development only, as authorized by CosmicCuddle. This completes the offline release-preparation design and verification work, not protected publication or acceptance of Stage 5. Original authority: v1.4 pp7–15, later scoped approvals, v1.4-reconciliation.md. No actual release exists.

## Verified development evidence

| Requirement | Evidence | Status |
| --- | --- | --- |
| One native-derived catalogue, versioned and restricted to published subset | ChallengeBuilderCatalogue.h / ChallengeBuilderManifest.h; exact native/browser fixture parity | Isolated verified; installed values absent |
| Reviewed exact selection, pricing and difficulty labels | Selection workflow 50797244022, owner scoped Revision 2 approval; 2304 parity cases and 512 reserved bit refusals | Isolated verified |
| Separate administrator draft surface and player preview package | Browser workflow 50797380625, deterministic four-asset ZIP and desktop/mobile Chromium; no external requests | Isolated verified; protected authentication and publication absent |
| Immutable historical content, stale and retired identifiers | Successor workflow 50799076527, original schema 2/3 history and independent expected digests | Isolated verified; real persisted history absent |
| Raw manifest and exact player artifact bytes | catalogue-artifact-review.mjs; test with synthetic native-derived successor and the four actual checked-in preview files | Offline verification implementation; see workflow evidence in handover |

The artifact verifier consumes exact UTF-8 JSON manifest bytes and exactly four named player assets (index.html, builder.css, builder.mjs, catalogue.mjs) as bounded Buffers, compares their SHA256 digests to independent expected identities, then reuses the successor/history check for the parsed manifest. Reject missing/extra assets, changed bytes even if JSON semantics match, invalid encoding, oversized inputs and canonical candidate mismatch. Manifest limit 256 KiB; each player asset limit 1 MiB, provisional engineering bounds. This does not verify a ZIP container, archive extraction, path safety or actual served files; the existing preview package has its separate exact allowlist test. No filesystem/network operations in the verifier. No credentials or config contents required. Independent trust remains essential: matching caller-provided digests do not prove authorization, nor does this validate JavaScript safety. Test identities are not real release evidence.

## Required before any publication

| Evidence or decision | Current status |
| --- | --- |
| Explicitly approved initial catalogue anchor, immutable history and protected owner authorization | Absent; no implicit genesis or self-approval |
| Exact installed fork/core/module commits, build identity, effective nonsecret rule/config/XP parameters and current enabled handler evidence | Not verified for live realm; Stage 4 isolated compilation is not production |
| Exact owner-approved combinations, prices, presets and effect copy matching current installed behavior | Synthetic examples only; difficulty approved for isolated integration only |
| Protected release storage, concurrent publisher fence and atomic successor check | Not implemented; offline checks do not provide these |
| Exact reviewed final artifact bytes, server/site identity matching and fail-closed mismatch gate | Offline byte verification only; actual server/site integration Stage 6+ |
| Backup and rollback by new reviewed successor preserving existing run snapshots and rewards | Design requirement only; no live deployment |
| Actual hosting, URL, access control, final desktop/mobile public checks | Not approved or performed |

## Acceptance review scope

CM201–202 public hosting/link/access deferred. CM203 native-derived catalogue verified in isolation, live identity outstanding. CM204–205 selection/filter/difficulty/summary/reset tested locally; original independent slider interface requirement still needs explicit reconciliation (current price controls are exact allowlist selects, administrator permits discrete values by checkbox). CM206–207 canonical code validation/parity isolated; actual client/gossip limit and server input validation deferred. CM208 local authoring and offline identity review verified; protected authentication/atomic publication not complete. CM209–210 native Shrine admission/confirmation/durable activation and persistence deferred. CM211 fork baseline established, final integrated regression and deployment gates outstanding. This is a provisional mapping using the prior full v1.4 reconciliation, not a fresh full PDF audit. Do not claim final acceptance or an approved public site.

Stage 3/4 return, #91 shared writer, #93 asset evidence remain open. Next: reconcile remaining independent slider requirement, exact rule effect/compatibility presentation and acceptance evidence; then request scoped Stage 5 decision if appropriate. No production, stable merge, Stage 6, release, or new gameplay authorization.
