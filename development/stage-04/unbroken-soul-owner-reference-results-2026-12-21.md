# Stage 4 — Unbroken Soul reference results and display recipes, 21 December 2026

Owner supplied complete 25-row combined reference query results for proposed IDs90071/90072/90073 (query commit 5d5493caf1e39f10c53c1b816e48d23660b41743). Compared exact expected and actual check-name sets: 25/25 present, all counts zero, no duplicate/missing/extra checks. Owner-supplied results only; no live database connection, independent provenance, or exhaustive reference coverage. Do not repeat this export.

- conditions: 0
- creature_addon: 0
- creature_template_addon: 0
- creature_template_spell: 0
- item_template: 0
- playercreateinfo_cast_spell: 0
- playercreateinfo_spell_custom: 0
- quest_template: 0
- quest_template_addon: 0
- smart_scripts: 0
- spell_area: 0
- spell_bonus_data: 0
- spell_cooldown_overrides: 0
- spell_custom_attr: 0
- spell_dbc: 0
- spell_group: 0
- spell_linked_spell: 0
- spell_pet_auras: 0
- spell_proc: 0
- spell_ranks: 0
- spell_required: 0
- spell_script_names: 0
- spell_target_position: 0
- spell_threat: 0
- trainer_spell: 0

Prior numeric DBC/SQL occupancy and direct-reference scans remain; proposed three IDs not yet allocated. Recommend provisional isolated allocation subject to explicit owner approval and remaining checks, using already verified icons3273/3274/3275, duration21, cast1 and range1. 5f01cac8b2e95ae6693991f5bfe610365b52a756 adds review-only explicit inert row recipes with positive-intended attributes0x80000000 (no forced negative), death-persistent0x00100000, self dummy aura, distinct level rank/tooltip, approved benefit percentages, no native mechanic modifiers. Not a native proof of positivity or harmlessness; actual aura possession must never grant benefits. Highest verified earned tier alone displayed; coexists with Tarnished Soul after recovery, retain earned benefits and stop accrual on failure. No unapproved raid reward values. bfe9be053e78b8a30ad8025005d8eaaf246a8acd adds synthetic tests for exact fields, text and unreviewed tiers; 79f82317965abd8a8db10e8f219cf8b24b766ca1 audit CI. Observed CI [{"id":50882937819,"name":"Challenge Modes Stage 4 recovery policy","status":"completed","conclusion":"success","job":157059015843,"lines":["2026-12-21T19:40:27.0642916Z PASS: exact recovery preview snapshot and unsupported pricing refusal","2026-12-21T19:40:27.0644108Z PASS: registry, snapshot ownership, invalid inputs, final XP composition and anti-bypass ceiling","2026-12-21T19:40:27.8531722Z PASS: seven independent pricing categories, 17 quarter rates, exact copper, quantity, overflow and repair funding","2026-12-21T19:40:28.9505763Z PASS approved Unbroken Soul retention, tier, repair, durability and reputation calculations","2026-12-21T19:40:29.4059491Z PASS approved personal raid participation, verified reconnect, absence, controlled-alt eligibility, same-lockout and replay refusal","2026-12-21T19:40:29.9862931Z PASS: Stage 4 startup syntax and eight refusal gates; no database client executed"]},{"id":50882937833,"name":"Challenge Modes Stage 4 catalogue audit","status":"completed","conclusion":"success","job":157059003610,"lines":["2026-12-21T19:40:24.5118602Z test_three_distinct_inert_rows (test_unbroken_soul_display_proposal.UnbrokenDisplayProposalTests.test_three_distinct_inert_rows) ... ok","2026-12-21T19:40:24.5121727Z test_unreviewed_tier_refused (test_unbroken_soul_display_proposal.UnbrokenDisplayProposalTests.test_unreviewed_tier_refused) ... ok","2026-12-21T19:40:24.5125314Z Ran 28 tests in 0.011s","2026-12-21T19:40:24.5126109Z OK"]}].

Prior pending Tarnished Soul diagnostic selected-unit compile run50882035908/job157055842670 now verified SUCCESS, actual eleven PASS lines including ChallengeModes.cpp 19:38:21 UTC and IndividualProgressionPlayer.cpp 19:38:31 UTC. Native compilation only, no actual private asset loading or full new worldserver link/startup/gameplay. Existing policy run50882035903 success retained.

Next owner approval for exact provisional ID/icon pairs and highest-tier display semantics. Then private additive staging on exact Tarnished Soul candidate with original and previous candidate backups, preserve all unrelated rows and strings; outstanding reservations/references, effective client/native testing, shared writer #91 and all prior gates retained. No new DBC output, backup, allocation, grant, production, stable merge, Stage6 or publishing this checkpoint.