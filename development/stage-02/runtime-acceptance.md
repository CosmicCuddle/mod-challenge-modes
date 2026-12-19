# Stage 2 isolated runtime acceptance

Owner: CosmicCuddle. This is a development checklist, not deployment approval.
Do not connect to the production databases, use live credentials, copy live
characters without permission, run make install, or merge stable branches.

## Evidence gates
- [x] Prior candidate full worldserver build linked (run 50482729634, candidate af7e257c54705a4b13be2dfd99a695f1306c56a9, core db94df1bc84844124f971e550fc6b14c222d3952; exact remaining pins in that workflow).
  SHA-256: `1c693736b771fb481fde2ebdfb5b6bf730b01388bffdf1c3cc32f2f67e86ff90`.
  Binary was not retained as an artifact.
- [x] Repeat link and CLI smoke checks passed (run 50487801365, core 2630a2c0767e66ff5a991a1ab292748fb4733bb2, workflow 752ffd4ac5c5deda479a5ce13a8154d98631dfe2). SHA-256: `e95accccc160033ace171a01015cd1e75aa3ecd1ff5bc4f9027c70e1aff2a487`.
- [ ] Disposable realm startup workflow prepared (7499b5b1fcae80499df1aea67e0cbf166afe7e5b). Pinned v20.0 public client-derived data with checksum; fresh local auth/world/characters/Playerbots schemas, limited ephemeral account. Startup and clean shutdown must be observed; this does not exercise client gameplay.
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
