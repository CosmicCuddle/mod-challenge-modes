# Tarnished Soul — actual casting/range dependencies verified, 21 December 2026

Owner supplied requested SpellCastTimes.dbc and SpellRange.dbc copies. Read actual mounted bytes in local Python, verified WDBC magic, exact declared file length, field/record widths and unique IDs (no zero IDs). No modifications.

| Asset | Bytes | Records | Fields | SHA256 |
|---|---:|---:|---:|---|
| SpellCastTimes.dbc | 1141 | 70 | 4 | 919ca9b65cb144a3a9cf0ce10d2a25fcc7cdccf33c752ed376e086ff62f8ccec |
| SpellRange.dbc | 11480 | 64 | 40 | 82d261be5e42d90f62a13642a3fd8f421fe1b0056ad8ed7dea73cdf4f8c8cb7f |

Cast ID1 raw words (1,0,0,0), zero milliseconds. Range ID1 min hostile/friendly and max hostile/friendly all 0.0, flags0, display name Self Only, short name Self. Matches proposed static dependencies; reuse existing records unchanged. Existing actual candidate ZIP rechecked CRC and SHA256 8660b7cf134b8958c3e62bce17ee408602dca6ba16482591a070f7ddd0df9317; candidate SHA256 59a96613caf46cbbfa8f525c662930023bb890c18ca2c6c780416a350d4a847b. Exact record90070 fields28=1,40=21,46=1,133=3139. All four referenced raw dependency records now supported by supplied copies, no new record allocations or binary changes. Actual dependency scan independent Python, not new native CI. Previous 26 audit tests and native synthetic loader proof retained; no fresh gameplay/build/test claim.

Actual private native SpellInfo load, SQL/fixup effective shape, client rendering, no-stat/cost/proc/cancel/dispel and persistence tests remain. Owner described client match, effective patch precedence not independently verified. Remaining indirect/persisted references and workstream reservations, durable shared writer #91 still open. No live changes, no Stage6, no stable merge or publishing. No need to repeat any prior uploads or SQL exports. Next: prepare read-only native SpellInfo diagnostic validation on isolated trusted stack without publishing private assets; independent work on other Stage4 assets can proceed within approved semantics, no new IDs without review.
