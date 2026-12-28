# Stage 5 — historical builder requirements comparison

The accessible planner is Naxxramas_Expanded_Challenge_Modes_v1.3(2).pdf (14 December 2026), pp.7–10. It is historical reference only, not a replacement for owner-approved v1.4. The exact v1.4 text remains unavailable. In particular, v1.3 describes an administrator-facing editor and no player editing of numeric rules; do not assume that describes the newer Public Challenge Builder.

## Reusable confirmed policy
- Existing stable rule registry, immutable snapshot and server-side checks remain authoritative.
- Cost of Living: seven independent categories, 1–5 in exact quarter steps, approved explicit preset {10,10,12,8,6,8,8} quarters, native effective discounted copper calculation, no guild-funded repairs while enrolled. These are separately approved Stage 3 decisions, not inferred from v1.3.
- New ChallengePriceDraftReview.h accepts internal typed category and wide integer quarter values only; exactly one of each category when selected, no effective pricing fields when disabled. Rejects invalid input before narrowing, does not accept overrides, credentials, reward parameters or write requests. Uses the existing native arithmetic for hypothetical price preview. Cost enrollment remains unavailable.
- Historical usability reference: labelled inputs with numeric values, keyboard support, conflict explanations, responsive preview, retained draft values and reset. Reconcile exact current requirements before constructing the actual public UI or wire format.

## Unresolved until v1.4 recovered
Audience and authorization split, player-defined versus administrator-defined settings, code generation/import and version rules, difficulty labels and reward presentation, custom preset lifecycle and final confirmation. The v1.3 JSON example is not a supported public interchange format. Do not use its provisional conflict checks or older rollout sequence as authoritative.

No public manifest, code, UI, SQL export, persistence or enrollment is enabled. Stage 4 remains open, #91/#93 outstanding. No production or publication.
