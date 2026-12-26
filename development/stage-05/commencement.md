# Stage 5 — Public Challenge Builder: authorized isolated commencement

Owner decision, 21 December 2026: Option B is approved, provided we circle back to Stage 4. Stage 4 is open and incomplete. Stage 5 may proceed independently, not waive any earlier gate.

## Baseline and limits
- Start from Stage 4 tested module 384578a17b7253d3dbd3b903bbf69fc62c6ef3a2. Preserve the separate Stage 4 branch and draft PR #4 for blocked work.
- Stage 1 complete; Stage 2 and 3 scoped development accepted only. Stage 4 preparation passed full link, eight native tests and disposable realm startup. No actual recovery, boon awards or live enrollment.
- Shared writer Coordination #91 and asset/reference #93 remain blocked. Stage 4 must be revisited before release; reconcile exact reviewed Stage 4 changes into Stage 5 without overwriting either workstream.
- Original approved v1.4 document is not accessible in this session (conversation and Library title search returned no results). Seven-stage roadmap and previously approved rules from rolling handover remain controlling. Obtain the exact specification and reconcile builder-specific requirements before implementation of new public behavior. Do not infer requirements or invent a selection-code contract.

## Existing implementation to reuse
- ChallengeRuleRegistry.h contains nine stable selectable IDs, legacy slots 0–7 plus Cost of Living slot 9. Slot 8 is a death marker, never a choice.
- Existing conflict rules: Hardcore/Semi-Hardcore, Slow/Very Slow XP, Self-Crafted/Iron Man. Internal registry is not public publication approval. Preserve additional verified admission restrictions, handler versions and existing custom compatibility.
- ChallengeRunSnapshot.h has immutable internally validated ordered snapshots, schema versions 1–3, frozen rule parameters and pricing profile. Internal snapshot format is not a public selection-code format. Runtime lifecycle and rewards are separate; do not permit public input to supply reward IDs, custom prices, authority, character IDs or writes.
- The builder must not duplicate authoritative server validation or expose a way to bypass admission, IP, payment fence, lifecycle, bot restrictions, config availability or approved combinations.

## Independent first checkpoint
1. Recover exact v1.4 builder pages and all approved amendments; separate owner requirements from provisional engineering proposals.
2. Derive a read-only catalogue/selection validation contract from current server registry, including versioning, invalid selections and configuration availability. Do not publish a manifest or promise public compatibility until reviewed.
3. Review proposed public selection encoding, integrity/canonicalization and server-side rejection of unsupported/malformed/stale selections with the owner before public use. Do not treat a code as authority, enrollment, receipt or permission.
4. Implement and test independently in this branch after specification reconciliation. Keep website publishing, Shrine, actual enrollment, production integration and Stage 6 outside current authorization.

## Return gate
Check #91 and #93 in active sessions, acknowledge replies in the same issues. Revisit Stage 4 for shared durable writer, recovery, earned milestones, raid identity/participation, exact reward assets and real gameplay; incorporate verified Stage 4 changes through review. No final release or acceptance without these and carried Stage 2/3 obligations. No production deployment, stable merge or publication.
