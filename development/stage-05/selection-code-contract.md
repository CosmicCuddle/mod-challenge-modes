# Stage 5 — provisional selection code contract

Source: owner-supplied v1.4 pp12–15, particularly p14; subsequent approvals remain controlling. Development only. This is not a released ABI or actual Shrine input implementation.

## Canonical format
NXC1:<catalogue-version>:<comma-separated stable rule IDs>:<pricing>

- ASCII, at most 192 bytes (provisional engineering bound, not a measured client limit).
- Positive uint32 catalogue version as canonical decimal, no sign or leading zeros; exact current version required by catalogue inspection.
- One or more exact existing stable textual rule IDs, in registry order, comma-separated. No numeric legacy mask, aliases, duplicates, whitespace or empty token.
- Pricing is "-" when Cost of Living is absent; otherwise exactly seven decimal integer quarter values in stable native category order: Riding, Mount, ClassTraining, ProfessionTraining, Vendor, Flight, Repair. Each must match current published allowlist; bounds 4–20. No arbitrary settings, overrides, reward IDs, character identity or authority.
- Example synthetic version42: NXC1:42:hardcore,slow-xp:-
- Example synthetic version42: NXC1:42:cost-of-living:10,10,12,8,6,8,8

No checksum in this development format: a code is untrusted choice data, not a signed permission. Another valid combination may be deliberately encoded by anyone; actual server catalogue checks and explicit confirmation are required. A future checksum may detect transcription mistakes, not authorize use. Exact immutable version/content release management remains unimplemented; never reuse a version for changed effective rules or parameters.

## Validation
Encode only Candidate from existing Builder::Inspect. Decoder bounds size first, strict decimal syntax/overflow/narrowing, exact IDs, duplicate/unknown refusal, exact rate count; then independently validates version/publication/whole-combination review and option allowlists. Re-encode and compare to ensure canonical order/representation. Failed result exposes no selection. Candidate remains untrusted and does not imply native eligibility, activation, reward or transaction permission.

## Native entry audit (read-only, Stage6 gate)
Pinned core bffb3f51adbaf73db2546c6d432cbcd8651998e4:
- GossipDef.cpp serializes IsCoded and box money/text; native coded popup exists.
- Actual MiscHandler.cpp L89+ HandleGossipSelectOptionOpcode reads string for coded item, checks sender GUID and dispatches nonempty string to creature/gameobject script and AI coded handlers; empty code falls into ordinary selection. NPCHandler.cpp contains an obsolete commented-out implementation, not the runtime path.
- Gameobject path checks map object lookup; no explicit Shrine distance or exact session-bound code dialog established by this audit. No proof of client text box length, paste, truncation, trailing packet bytes or localization. Handler passes C string to script, so length/terminator boundaries need explicit native review. Do not infer that 192 fits the client or all native admission checks are covered.
- Stage6 must review zero-money coded menu, exact menu/action/source/session/range, empty/invalid input refusal, no accidental ordinary selection, full native input/packet bounds and client testing, server-resolved immutable catalogue and actual character eligibility, final explicit confirmation and durable enrollment. No binding now.

## Tests
Run50779775318 job156702881266 SUCCESS: 215 structurally valid synthetic combinations round-trip, 119 individual rate round-trips, malformed/oversized/noncanonical/duplicate/unknown/stale/unpublished/unreviewed and invalid rate refusal; all carried Stage5 and pricing/snapshot tests pass. Synthetic catalogue permits structural selections only for test purposes, not approved gameplay combinations.

Next: shared catalogue export and cross-language parity tests before static builder UI; difficulty scoring still proposed. Stage4 mandatory return, #91/#93 unresolved. No public release, Pages publishing, Shrine activation, production, stable merge or Stage6.
