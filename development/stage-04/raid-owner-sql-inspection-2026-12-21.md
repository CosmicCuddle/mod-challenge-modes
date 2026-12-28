# Stage 4 — Owner SQL encounter evidence, 21 December 2026

Read the owner-supplied 628-row instance_encounters result (quoted TSV, SHA256 2787e857ba9b710b76bb855c788d2671bbeee32774eb36cee474800df7d0c300) and 16-row dungeonencounter_dbc result pasted inline. Re-read supplied DungeonEncounter.dbc (SHA256 af174dff3933fc5263be204f6ccfa9388dfb7f19ad54563ae65e1a1a1aa95e73). Independently joined actual bytes with supplied SQL in local Python; compared all 223 pinned source credit identities (type and entry), zero mismatches. No DB connection, writes or raw file commit. Source environment not independently verified.

Raw 612 DBC identities plus 16 SQL-only identities = 628 numeric effective identities, every credit ID maps and every identity has a credit. All 239 reviewed raid rows (223 base +16 restored) across 36 map/difficulty scopes and 23 maps; 25 raid variants by stable identity including the two restored identities, difficulty variants not distinct reward identities. No duplicate IDs, same-scope bits or same-scope credit identities within reviewed raids. No missing credit rows. Raw ICC/Ruby fallback still requires native verification. Numeric join not proof native loader accepts rows or actual completion.

| Restored encounter ID | Map | Difficulty | Bit | Credit type | Credit entry |
|---:|---:|---:|---:|---:|---:|
|895|249|2|0|0|301000|
|1001|533|2|0|0|351009|
|1002|533|2|1|0|351007|
|1003|533|2|2|0|351006|
|1004|533|2|3|0|351008|
|1005|533|2|4|0|351005|
|1006|533|2|5|0|351020|
|1007|533|2|6|0|351036|
|1008|533|2|7|0|351035|
|1009|533|2|8|1|59450|
|1010|533|2|9|0|351028|
|1011|533|2|10|0|351003|
|1012|533|2|11|0|351004|
|1013|533|2|12|0|351000|
|1014|533|2|13|0|351018|
|1015|533|2|14|0|351019|

Restored Onyxia single bit0; restored Naxx all bits0–14. Four Horsemen row1009 uses spell59450 (same credit as later variants, distinguish by actual scope). Restored anchors 301000 and 351019 match previously reviewed IP source hypothesis; attempted repository search for 351009 returned empty, not proof of missing source. Full restored boss-name/script-order join and accepted runtime credit still unverified; do not equate bit and script index or claim complete live roster. All restored required encounters remain subject to exact native review and approved default policy. 239 numeric raid records not runtime-approved entries. #91 shared writer unchanged; #93 supplied raid SQL evidence now present, still needs effective asset overlays, references, client matching and custom reservations. No new IDs or rewards, no production, stable merge, public publishing or Stage6.

The audit parser now accepts either fully quoted fields or plain TSV, rejects malformed/mixed quoting and retains numeric/duplicate checks. Local actual-byte reconciliation used independent Python, not a claim that the updated repository CLI ran against the owner files.
