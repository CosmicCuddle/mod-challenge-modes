# Native milestone achievement delivery boundary

Pinned core bffb3f51adbaf73db2546c6d432cbcd8651998e4, AchievementMgr.h blob268084e840919047bfa1157616d52ecd3484edbf and AchievementMgr.cpp blob210d7818eceb8d3ddf2c6a78a26688846f2f1c4c.

CompletedAchievement (2284 onward) returns void; GM mode, RBAC, before-completion hook, counter flag and already-achieved checks can refuse completion. HasAchieved (2452) observes the in-memory map only. Completion sends earned notification, records date and dirty flag, invokes completion hooks, updates linked criteria and additional saving mask, and can grant native reward titles or separately commit mail. Do not attach native achievement_reward rows to the dedicated milestone assets.

SaveToDB (567–620) appends delete/insert to caller transaction, clears dirty flag before transaction outcome and invokes save hooks. Therefore neither HasAchieved nor SaveToDB return establishes durable success. Do not call completion as a speculative transaction, manually insert competing SQL or assume failed commit restores dirty state.

Proposed isolated acceptance boundary: independently verified exact level event and approved loaded asset; preserve immutable earned claim independently of current Hardcore lifecycle; require writer-owned durable receipt and reconciled native state before reporting delivery complete. Distinguish already present native state from independently verified persisted completion. If state uncertain, hold rather than repeat. Do not revoke achievements on death. Native notification timing and hook side effects require owner writer review, not an assumed generic callback.

Tests required: GM/RBAC/hook refusal, duplicate event, crash before commit, failed commit, crash after commit before reconciliation, relog, death after earned event, unrelated achievement preservation, absence of linked reward side effects. No implementation of native grant or new writer here. Coordination #91 remains dependency. Prior exact title planner CI runs51431355553 and51431355602 completed success; not gameplay proof.
