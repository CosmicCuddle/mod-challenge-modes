# Shared core convergence — source-backed release blocker review

25 December 2026. All four combined module workflows at 6ba8acba5d26c3692726efec2ce793211f1f0c75 succeeded: native51784819460, recovery policy51784819581, browser51784819551, selection51784819511. These are scoped native objects and synthetic tests, not a combined current-stack worldserver link. Owner requires fully completed release before installation, with direct links for running workflows.

## Exact core comparison
Repository CosmicCuddle/azerothcore-wotlk. Challenge pinned bffb3f51adbaf73db2546c6d432cbcd8651998e4, CSA checkpoint262 pinned 853ef83cfda62fd24ff10638e15bd2c9a62997cb, common base f55887e37531ced1d91974222dae8c95a936bd7b. Recursive Git blob trees complete: Challenge24 changed paths (16 Challenge-only), CSA152 changed paths, eight differing shared paths. Counts compare these committed core pins, exclude module-local observation patches and other custom installed changes. No merge attempted.

Shared differing paths (all under src/server):
- database/Database/DatabaseWorkerPool.cpp and .h
- game/Entities/Player/Player.cpp, Player.h, PlayerStorage.cpp
- game/Scripting/ScriptDefines/PlayerScript.cpp and .h
- game/Scripting/ScriptMgr.h

Challenge-only paths under src/server/game: Entities/Creature/GossipDef.cpp/.h, Trainer.cpp/.h; Entities/Player/PlayerTaxi.cpp/.h; Handlers/ItemHandler.cpp, MiscHandler.cpp, MovementHandler.cpp, NPCHandler.cpp, TaxiHandler.cpp; Mails/Mail.cpp/.h; Movement/MotionMaster.cpp; Movement/MovementGenerators/WaypointMovementGenerator.cpp/.h. Nonoverlap by path is not semantic compatibility; these files call changed shared APIs. Do not automatically copy them to CSA or overwrite either branch.

## Critical persistence incompatibility
At Challenge module 6ba8acba5d26c3692726efec2ce793211f1f0c75, ChallengeModes.cpp has seven DirectCommitTransactionWithResult calls. CSA core exact DatabaseWorkerPool.h lacks that API; its DirectCommitTransaction at626–642 uses RAII and AdmitDirectCharacterWrite, classified elements, gate, outstanding count and returns void. The fence at1473–1487 refuses before execution and records publication. Never replace acknowledged writes with this void API or restore an old unfenced implementation; neither a returned call nor later readback alone proves original acknowledgement. Existing shared async one-shot/fenced transaction APIs require agreed typed caller, ownership, effect/receipt, original acknowledgement and reconciliation. No alternative writer or ABI introduced.

| Module line | Existing isolated write | Required integration review |
|---|---|---|
|309|title/talent/achievement claim insertion|exact durable claim and delivery/readback; distinguish prior existing awards|
|571|completion status after stored-level evidence|ordered original run and lifecycle receipt; lost acknowledgement hold|
|664|Hardcore death insert + failed status|original death identity, no duplicate failure or reward accrual|
|739|Semi-Hardcore worn item destruction, money reset, SaveInventoryAndGoldToDB + pending clearance|native effect and dirty queue reconciliation; no full-row stale overwrite or retry|
|760|Semi-Hardcore pending intent + item identities|durable intent before destructive effects|
|895|enrollment snapshot + legacy mirror + marker|original owner lane and immutable exact snapshot; no speculative activation|
|1218|login marker commissioning|pre-resurrection/load/admission ordering, no unauthorised marker write|

These seven callsites are in ChallengeModes.cpp only, not an exhaustive all-files write inventory. Preserve original isolated implementation while release path remains unavailable. Existing character schema/migration and loader must be reviewed as a unit.

## Other direct source conflicts
- Challenge PlayerScript has11 added native XP/load/pricing/healer/gossip hooks; CSA adds4 different personal XP cap/quest money/quest eligibility/natural origin hooks. Need coherent enum/dispatcher/caller composition; cannot retain one header alone. CSA Player.cpp at reviewed pin lacks OnPlayerLimitXPLevel and Challenge pricing hooks. Final XP order and Individual Progression personal cap/quest money behavior need one matched regression, preserve both implementations' approved intent.
- CSA PlayerQuest.cpp688 and732 uses RewardQuestWithOrigin; direct generic wrapper labels Unknown; actual typed origin distinguishes validated client turn-in/admin path. AltProgressionNaturalOrigin.h has RewardScope for exact kill victim/leader and representative IP quest/raid proofs; MayCertify always false. Reuse compatible existing source observations rather than inventing another origin authority or treating IP-specific milestone predicates as general Challenge eligibility. No claim all XP/reward callers covered. Challenge local earned-XP/durability/reputation and raid observation patches must be rebased and reviewed after core alignment, not applied blindly.
- Challenge native Player.h contains NPC repair plan and confirmation methods; CSA contains ManagedRepairFixture exact preimage/local image and owner attachment checks. First shared integration remains single owned damaged item, server-confirmed copper quote. Keep NPC interaction, ordinary/free repair, guild rules and native stats, exact frozen quote, receipt and original owner reconciliation. No raw SQL bypass.

## Next actionable gate
Share exact incompatibilities in existing Coordination #91. Jointly agree intended core convergence base and the existing writer caller interface; CSA continues ownership, Challenge retains domain logic. Preserve all eight shared files' custom changes, explicit review of 16 nonoverlap paths and local patches, compatible IP/PB/CSA pins, then authorized isolated build/test and full acceptance. No core edits, no build triggered this checkpoint, no Stage6/7 start, deployment or release. CSA separate full link51782304791 observed still compiling (job160084313186); it is not a Challenge-inclusive build. Actual feature integration, final catalogue, DBC R2 native/client verification and gameplay remain outstanding.
