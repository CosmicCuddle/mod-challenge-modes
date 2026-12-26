# Expanded achievement owner binary re-verification — 25 December 2026

Read-only inspection of three owner-provided conversation uploads, now directly accessible in the isolated working container. These exact bytes match previously recorded historical hashes. This resolves the evidence availability qualification in Coordination #93 comment8063065582 for these three files only. No assertion about currently deployed client/server files.

| File | SHA-256 | WDBC records / fields / record bytes / string bytes | Total bytes |
|---|---|---|---|
| Achievement.dbc | 486714a3fad33ac00d9669255d480b2d772449ed5a1acf5ee75b5856e95e99db | 1820 / 62 / 248 / 128915 | 580295 |
| Achievement_Criteria.dbc | f5f4ae8b98cf6daddecf0f1d9ede28000adbc2d21856c38a5b6f8d369181ca3c | 7657 / 31 / 124 / 96456 | 1045944 |
| SpellIcon.dbc | 2b12326641dba1554878b3f53c993e1211e50b3839ccdbeca378a23e7b3248db | 3226 / 2 / 8 / 125712 | 151540 |

Verified WDBC signature, exact file lengths, unique row identities, boundary nulls in string blocks; decoded all Achievement localized name/description/title string offsets and all SpellIcon path offsets. SpellIcon two-field layout is client-data inspection, not native server loader proof. Core source pin bffb3f51adbaf73db2546c6d432cbcd8651998e4 DBCStructure.h / DBCEnums.h / DBCfmt.h corroborates achievement and criteria fields.

## Candidate ranges
52 distinct IDs: 6300–6302, 6310–6334, 6340–6363. Results:
- Achievement raw field0 (ID): 0 matches.
- Achievement field3 (parent): 0 matches.
- Achievement field61 (referenced/shared criteria): 0 matches.
- Criteria field1 (owning achievement): 0 matches.
- Criteria requiredType field2=8, linked achievement field3: 0 matches among 812 complete-achievement criteria.
- 44 numerical overlaps with independent criterion row IDs (field0), not achievement ID collisions. No criteria records to edit/delete.
- Category81 has 161 existing rows, maximum order160; proposed order161–212 unused in this baseline.

## Icon verification
All 25 raid icon source achievement field42 pairs exactly match the existing proposal at bb296f58a0df27be8686c081cce7ef622c7df850; all target SpellIcon IDs resolve. Original source spell icon strings retained (including existing capitalization and trailing space for Archimonde); existence of a texture path record is not proof the effective client MPQ contains/loads the texture. Three Hardcore milestone icon IDs3273/3274/3275 resolve to Achievement_Level_60/70/80. All eight non-Hardcore proposed ID/path pairs matched case-insensitively: 121 Spell_Holy_Resurrection;335 Trade_BlackSmithing;2100 INV_Helmet_03;1784 INV_Misc_PocketWatch_01;2680 INV_Misc_PocketWatch_02;3421 Achievement_Quests_Completed_01;1463 INV_Shield_06;2801 INV_Misc_Coin_01. All under Interface\\Icons\\. No SpellIcon modification needed for this baseline.

## Limits and next gates
Current CharTitles.dbc not accessible among the three uploads: no fresh title ID178–180 / bit143–145 verification. Historical owner SQL collision evidence remains as recorded; recheck current effective overlays, client/server patch precedence, and cross-project reservations before allocation. Coordination issue searches for 6340/6310 returned #93 only, no competing reservations found there, not an exhaustive proof of global availability. Keep IDs provisional; no binary modification, migration, deployment, or public raw asset. Final native loader/presentation tests against actual consolidated candidate and shared writer still required. Latest description workflows51775956579/51775956602/51775956601 passed (synthetic only).
