# Stage 2 isolated runtime acceptance

Owner: CosmicCuddle. This is a development checklist, not deployment approval.
Do not connect to the production databases, use live credentials, copy live
characters without permission, run make install, or merge stable branches.

## Evidence gates
- [x] Prior candidate full worldserver build linked (run 50482729634, candidate af7e257c54705a4b13be2dfd99a695f1306c56a9, core db94df1bc84844124f971e550fc6b14c222d3952; exact remaining pins in that workflow).
  SHA-256: `1c693736b771fb481fde2ebdfb5b6bf730b01388bffdf1c3cc32f2f67e86ff90`.
  Binary was not retained as an artifact.
- [x] Repeat link and CLI smoke checks passed (run 50487801365, core 2630a2c0767e66ff5a991a1ab292748fb4733bb2, workflow 752ffd4ac5c5deda479a5ce13a8154d98631dfe2). SHA-256: `e95accccc160033ace171a01015cd1e75aa3ecd1ff5bc4f9027c70e1aff2a487`.
- [x] Disposable realm fresh import and actual worldserver/Challenge Modes readiness observed in run 50499582324, job 155819716321. v20.0 client data verified, Individual XP normalized locale SQL imported successfully, all 10 English messages and 20 Spanish translations verified. World Initialized in 36 seconds; both readiness markers present in post-shutdown console logs. Playerbots created 50 synthetic AddClass accounts/500 characters; no live data.
- [x] Automated startup observation, loopback listener and clean process exit passed in run 50510132559, job 155852365747. No client gameplay tested.
- [x] Focused actual PlayerScript callback tests using synthetic TestPlayer fixtures: run 50531763267, job 155919640901, all four tests passed. Covers dispatch of XP, completed/failed lifecycle handling, Hardcore/Iron Man resurrection vetoes, talent veto and maintenance flag. Test-only seeding is not database enrollment, actual resurrection, or a full gameplay session.
- [ ] Stage 2 supplemental schema applied only to disposable characters; record backup and restore procedure.
- [ ] Record config, character GUID, scenario, expected/observed outcome, server log and DB before/after. Never publish credentials.

## Functional scenarios
| Area | Acceptance case |
|---|---|
| Ordinary characters | Existing quest/kill XP, equipment, repair, resurrection, character services and bot maintenance unchanged. |
| Entry | Level 1/55 DK, valid account gate, headless/random-account refusal, pending services, invalid or conflicting selection, stale confirmation, duplicate enrolment. |
| Snapshots | Confirm selection then change config/restart; original rules/parameters remain. Unmarked legacy rows unchanged; marker-only login refused. Partial schema fails closed. |
| Hardcore | Creature/PvP/environment death recorded once, exact death level, failure independent of other rules; no corpse/teleport side effects after denied resurrection. No Stage 4 recovery. |
| Semi-Hardcore | Creature death loses original worn gear/gold only; PvP and ordinary deaths preserve original semantics; replay after interrupted save cannot destroy replacement gear. |
| Iron Man | Resurrection, talent, gear, enchant, profession, consumable and group restrictions; no prohibited combination silently accepted. |
| Gear rules | Self-Crafted creator identity, normal quality cap, equip/use paths and relog. |
| XP | Quest/DF quest versus kill/explore/BG, slow/very slow and combined quest rule; personal rate increase capped, legitimate Dynamic XP and AutoBalance preserved; IP level caps and pet XP; rested/RaF and direct XP paths. |
| Rewards | Four reward kinds, frozen params, repeated levels/relog/restart, failure/completion, mail claim atomicity and interrupted delivery. |
| Bot/Bridge | No auto-enrolment; guarded refresh/autogear/maintenance/teleport/resurrection; normal nonparticipant operations unchanged. |
| Character Services | Pending standard flags reject enrolment; ordinary purchases and prices unchanged; review final separate Alt Progression release pins before combined deployment. |
| Safety | Simulated DB error/commit uncertainty, disconnect and restart; no false confirmation, duplicate reward, missing-run bypass or unrelated row damage. |

## Open policy decisions
Temporary Iron Man exclusions and talent reward combinations; final XP rate
ordering; eligibility for manually played altbots/selfbots; partial-schema
operational response. Obtain owner approval before finalising policy. Full
build with pinned relevant modules is not a reproduction of the entire live
server; compare complete installed module inventory before release.

No progression to Stage 3 until Stage 2 acceptance and owner approval.

## Focused test harness status and remaining acceptance
- Native regression run 50524739667 passed. PlayerScript run 50524739522 compiled the focused test source, but failed linking the unit_tests executable: Playerbots TKHelpers references boss_kaelthas RTTI. The ordinary worldserver target already links modules, scripts and game; the stock unit-test target does not link scripts. The disposable workflow 5ae16f40c32acea95d0064d8b8e7da6fb5e168c3 appends the real scripts library to unit_tests only. No raid or gameplay modifications, no stubs. The corrected retry 50531763267 succeeded; all four assertions/cases executed successfully.
- Four callback cases completed. End this focused test-harness round; do not add more unrelated infrastructure.
- Before public enrollment: obtain owner decisions on provisional Iron Man conflicts, personal XP ceilings, manually played altbot/selfbot eligibility and partial-schema admission. Confirm the authoritative specification and preserve all established custom features.
- Actual character testing is still required: a fresh level-1 ordinary control and enrolled character, combined XP behavior, relog/restart immutability, death/resurrection and reward delivery, plus the relevant bot/character services regressions. A synthetic callback or startup test alone does not certify these.
- Stage 2 acceptance and Stage 3 commencement remain separate owner decisions. The staged final release tests must carry forward every unresolved scenario; no silent waiver or production deployment.

## Owner review — proposed scoped development acceptance (not yet approved)

All four focused actual ScriptMgr callback tests passed, and native regression
run 50531763238 passed. The full relevant-module worldserver startup and fresh
database import were already verified by run 50510132559. These results support
review of the Stage 2 development baseline, not a claim of final gameplay or
production certification.

Provisional policy recommendations for owner review:
1. Retain existing conflict pairs and reject Iron Man combined with Hardcore,
   Semi-Hardcore, Self-Crafted or Item Quality; reject combinations with talent
   milestone rewards while Iron Man applies. No silent replacement of rules.
2. Preserve server-controlled Dynamic XP/AutoBalance and IP caps. For Slow or
   Very Slow XP, clamp only personal XP increases above the incoming amount;
   lower personal rates remain valid. Quest-only filters nonquest XP before
   final challenge scaling; a bonus challenge must not cancel the slow cap.
3. No random-account or headless enrollment; permit eligible manually played
   non-random characters only through the eventual approved Shrine flow.
   Automated maintenance must not bypass active restrictions or failed HC.
4. Keep conservative fail-closed admission on partial or unverifiable schema;
   require repair/reconciliation instead of silently dropping restrictions.

The owner may approve these policies and scoped Stage 2 development acceptance
with the entire outstanding in-game acceptance matrix explicitly carried into
Stage 7 (and relevant intermediate stage checks). No testing obligations are
waived. Alternatively complete character-level testing before Stage 3. Until
explicit approval, Stage 2 remains active; no Stage 3 implementation, public
enrollment, stable merge or production installation is authorized.

## Owner decision — scoped acceptance
CosmicCuddle approved: "I approve the five proposed gameplay policies, scoped acceptance of Stage 2 and commencement of Stage 3 — Cost of Living. Carry forward all outstanding gameplay and regression testing without waiving any requirements. Preserve all existing custom modifications. No production deployment or stable merges."
Stage 2 development baseline accepted within this scope. In-game scenarios, migration, full installed-stack validation, backup/rollback, and final release acceptance remain mandatory. Public enrollment remains disabled. No change to proposed Cost of Living rates or name approval status.
