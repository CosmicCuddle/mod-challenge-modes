# Private Alpha preparation — NOT installation instructions

21 December 2026 | Owner: CosmicCuddle

Purpose: prioritise a playable, bounded first private test without waiving any of the seven-stage release requirements. Owner requested continuation after the Alpha recommendation. This authorizes preparation only, not public enrollment, production changes, stable merges, Stage 6 (Shrine/publishing), or bypass of shared writer. Stage 4 achievement/title and raid work remains on its dedicated branch.

## Source boundary
- New branch naxxramas/alpha-preparation was created from exact Stage 4 head 4e5b306347adacd66c98986c39be1d42713fca37 and verified identical before documentation. This is a frozen preparation baseline; do not treat branch name as a tested release or reset the installed checkout.
- Stage 2 a3b506f47071ba684a9b6a263962bcf8b7c1f141 is an ancestor (206 commits ahead, 0 behind). Stage 3 latest 685f1a65027a061f278249447f3c430c1eb51985 diverges by one Stage 3 commit from bd230858f89a391b72609e4b34be3a5e6431a1c4; reverse comparison shows only development/stage-03/shared-writer-single-repair-review.md added. Preserve that decision and read it in source; no missing Stage 3 code in this comparison.
- Stage 5 768b2eb89aecbf0c3d7d6beaeff95dec01851548 diverged (117 ahead/69 behind, common 384578a17b7253d3dbd3b903bbf69fc62c6ef3a2). It is a separately accepted isolated builder, not required for first server smoke; do not replace Stage 4 with it. Integrate later through reviewed diff, matching selection catalogue and native server validation; no Shrine or public publishing.
- stack-lock.json records exact historical Stage 4 realm-startup recipe (8 dependency repos, 7 ordered patch Git blob identities, 4 additive development schemas and pinned stock client-derived data). This is not the actual installed full stack or latest CSA integration; reconcile current installed inventory before any user-hosted test.
- #91 verified still blocked; no new acknowledgement or competing writer. No reward activation via display spells.

## Proposed Alpha acceptance gates (none silently accepted)
| Gate | Required evidence | Status |
|---|---|---|
| A0 | Exact source baseline, patch identities, excluded branches and blocked scope | Preparation recorded |
| A1 | Full link worldserver + dbimport, fresh disposable schemas, stock data checks, no enrollment, listener and clean stop on exact candidate | Historical recipe passed earlier, rerun exact candidate pending |
| A2 | Inspect actual module configurations and every enrollment/payment/recovery/claim path; prove unsafe features cannot execute with restricted test scope, including bot/legacy routes | Pending; don't assume a preview flag disables all money or reward paths |
| A3 | Compare complete installed core/module revisions and dirty state, custom SQL/DBC files, exact matching client data; create isolated realm and backups/rollback plan | Pending owner-hosted test authorization; no live checkout operations |
| A4 | Controlled ordinary character and fresh authorized staff-only test character: selection, rule enforcement, XP caps, gear and relog/restart; preserve ordinary character and bot behavior; simulate failure only on disposable data | Pending exact A2/A3 proof and owner approval |
| A5 | One pinned private pull/compile package, additive SQL migration and restore plan, config diff, explicitly optional private DBC/client patch and scope/readme | Pending A1–A4 readiness; no release |

First smoke A1 uses pinned historical CI recipe with ChallengeModes.Enable=1 and ChallengeModes.DevelopmentSnapshotRead=0, loopback-only worldserver port18085, fresh DBs, 13 empty challenge tables, MaxPlayerLevel60, no player login. Explicitly set both Soul diagnostics to false in future Alpha fixture (default false), no NAXX_CHALLENGE_TEST_FIXTURES in worldserver. Prior stage-04 script checks ready schema and clean stop; not client gameplay. Do not enable enrollment simply by toggling DevelopmentSnapshotRead: staff fixture path permits writes and existing claims, and native payment/legacy paths must be reviewed first.

## Proposed restricted gameplay scope, after A2/A3
Prioritize ordinary controls and composable XP/equipment rules (Slow, Very Slow, Quest XP only, Item Quality, Self-Crafted) using synthetic fresh character and no active milestone reward config, with exact permission/eligibility tests. This is a proposed test subset, not verified enabled/disabled behavior. Hardcore/Iron Man death/resurrection, Semi-Hardcore destructive loss, Cost of Living payment paths, recovery, permanent grants, new achievements/titles and raid rewards excluded from first playable cohort until their respective native and durable writer gates pass. Existing ordinary gameplay unaffected must be proven. Preserve feature code and all approved behavior; no permanent removal, no waiver of later tests. Review exact configuration and all routes, not just hide UI. Existing four Soul candidate files preserved privately; stock-data smoke does not include them.

## Stop conditions
Never issue git pull, reset, install, schema SQL, config copy, or DBC replacement against live checkout. If any dependency or patch differs, stop and review, don't force. No live secrets or copied player records in CI. No build claimed for new branch. No current paid-service compatibility from old CSA pin. First deliverable is preparation branch and manifest; next targeted scope review and exact isolated startup. Approval required before owner-hosted test and Stage6.
