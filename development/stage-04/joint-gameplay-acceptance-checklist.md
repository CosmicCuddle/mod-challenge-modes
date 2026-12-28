# Joint gameplay acceptance — owner test sheet (prepared 28 December 2026)

Owner: CosmicCuddle. Status: NOT READY TO EXECUTE. All boxes below are untested on the joint release candidate. This is a short client-facing acceptance sequence, not an installation procedure, new scope approval, or substitute for the detailed engineering matrices. No production data, live accounts, or GM-granted achievement evidence. Both projects use one frozen build and one reviewed asset package.

## Before giving the owner a test build — developer responsibility

- [ ] Character Services supplies the actual managed owner lifecycle and protected mutation interface; both projects' required native operations are connected. Temporary login/enrollment/payment holds are replaced by working protected routes, never bypassed.
- [ ] Corrected compatibility patches from Challenge 10b7a494 pass normal git apply --check on exact checkouts; full joint worldserver and necessary auth/client test infrastructure compile and start; exact refs, binary hash, module inventory, config and data hashes recorded. Existing combined run52278992183 stopped at patch preflight, not compilation.
- [ ] Actual login, save, logout, reconnect, pets, dirty-state and competing transactions work in a disposable realm; first native owned-item repair confirmed with one debit and one durable effect; negative/rollback/restart tests completed by developers before asking owner to exercise gameplay.
- [ ] Rebase and consolidate BOTH projects' DBC/client changes and custom SQL against latest approved originals, validate collision/loader/overlay and existing features, prepare tested backup/restore. Use disposable fresh schemas and synthetic characters; no live import or live credentials.
- [ ] Record actual approved candidate and configuration below; provide short copy-ready installation/test instructions and synthetic account access through a safe channel, not in this repository.

Candidate refs: TBD. Build/run link: TBD. Server/client data hashes: TBD. Test realm and approved test config: TBD. Character Services acceptance record: TBD (DEV-01 owns).

## Phase A — Character Services first

Use the dedicated Character Services acceptance plan from DEV-01 (not replaced by this summary). Confirm normal character login/logout, existing Chronomancer Vezrath services, reference-character requirements, purchases and controlled relog delivery, XP caps, progression and travel rules. Confirm payment, progression and inventory survive relog/restart exactly once. Do not proceed to B on an unresolved ownership or persistence failure.

## Phase B — Challenge Modes (owner-facing smoke)

Use a fresh ordinary level-1 control and fresh eligible challenge characters, preferably same race/class and comparable equipment, trainer reputation and progression for comparisons. Choose a class with a pet for an additional pet/save regression and a DK only when the approved level-55/IP eligibility fixture is provided. Developer supplies synthetic precondition characters for long milestones and raid cases; no GM level-up can count as the qualifying event. Suggested race/class is a fixture choice, not a gameplay rule. Use distinct characters for incompatible modes. Record PASS, FAIL or BLOCKED plus one screenshot or a brief observation per row; developers capture sanitized logs, exact event/receipt and SQL before/after separately.

| ID | Owner action | Expected outcome |
|---|---|---|
| B01 | Ordinary character: quest, kill, equip, train, buy, repair, fly, die and resurrect; relog | Established ordinary rules and prices unchanged, no unwanted enrollment or lost data |
| B02 | Fresh eligible character: compare web builder code with Shrine preview, cancel, then confirm valid choice; relog | Exact chosen modes/rates preserved, no change on preview/cancel, one enrollment only, no later toggle; invalid/stale code and incompatible selection rejected |
| B03 | Slow/Very Slow and Quest XP Only on separate or approved combined runs: compare identical quests, kill, explore and personal XP settings | Approved XP ceilings and quest-only sources; IP cap and legitimate modifiers respected; no personal rate bypass; pet behavior preserved |
| B04 | Self-Crafted and Item Quality on eligible fixtures: equip own crafted vs others' gear, permitted vs higher quality; relog | Restrictions match selected immutable rules; ordinary control unaffected |
| B05 | Iron Man: attempt prohibited equipment/talent/enchant/profession/consumable/group and resurrection paths | Approved restrictions enforced; incompatible modes never silently substituted |
| B06 | Semi-Hardcore: creature death with worn gear, carried gold and spare bag gear; compare PvP death | Only original approved penalty applied; no duplicate penalty, no replacement gear loss on relog; approved PvP behavior preserved |
| B07 | Hardcore: level-10 and level-11+ death fixtures; attempt ordinary resurrection, then healer preview/cancel/final two-step recovery on eligible character | Death recorded once; no ordinary bypass or below-threshold recovery; permanent HC failure, normal approved recovery consequences, Tarnished Soul cosmetic only; other modes remain |
| B08 | Cost of Living: ordinary comparison for riding, mount, class, profession, vendor, flight and repair; quote/confirm/cancel, insufficient gold | Preset 2.5/2.5/3/2/1.5/2/2 times effective discounted copper, correct rounding, free services unchanged, no charge on refusal/cancel, actual confirmed delivery |
| B09 | Cost of Living with approved custom rates and classified exceptions; vendor bundle/mixed currency, repair-all/guild, flight reconnect | Frozen rate/override applied only to correct category and copper; no duplicate charge or delivery; guild/flight exceptions as approved |
| B10 | Eligible naturally earned level milestone and reviewed raid completion fixtures; check titles, achievements and Soul before/after Hardcore failure | Dedicated permanent claims exactly once; qualifying level event and personal raid proof required; earned achievements/Soul retained, exclusive HC titles revoked, no post-failure accrual; no GM/login/restoration backfill |
| B11 | Compare Soul effects on a character with verified level60 boon and reviewed raid claims, then relog/death | Level60 durability5%, repair2%, reputation1%; highest level tier and earned raid increment applied per approved rule, not stacked lower tiers; CoL before repair discount; cosmetic mark no stat penalty |
| B12 | Eligible manually played bot/alt fixture and ordinary bot: trainer/vendor/repair/flight and delegated commands; auto-refresh/gear/resurrection | Authorized exact owner confirmation only; no automated bypass or broadcast consent on wrong bot, ordinary supported bot operations unchanged |

Level70/80 and later expansion raids remain explicit engineering acceptance obligations on suitable isolated progression fixtures. Do not unlock expansions or change live Vanilla cap60 just to run owner smoke. For full raid catalogue, all approved compatible combinations, difficulty cutoffs, unusual currency/flight cases, and interruption/concurrency coverage, use existing engineering matrices linked below. Owner need not replay every fixture or destructive fault injection manually.

## Phase C — Cross-project interactions

| ID | Action | Expected outcome |
|---|---|---|
| C01 | Existing eligible Character Services purchase, then permitted Shrine enrollment (and reversed order where approved) | Same authoritative character/account, no competing or lost transaction, original eligibility and frozen run preserved |
| C02 | Approved alt progression/reference selection on ordinary and challenged fixtures, relog and reach IP cap naturally | No unauthorized unlock or XP/Hardcore restriction bypass; original services still work according to approved eligibility rules |
| C03 | Cost of Living repair and Character Services request on same character in controlled sequence; developer exercises competing requests | Exact one debit/receipt per accepted operation, competing held requests refused without fallback; ordinary unrelated character unaffected |
| C04 | Hardcore death/recovery and active compatible rules followed by normal logout/reconnect; include pet fixture and approved Character Services checks | Original death and earned rewards retained, no unintended resurrection, money/item/pet/progression state intact |
| C05 | Restart disposable realm after completed operations and verify all earlier observations | No duplicate reward/payment, no stale restriction, no lost character data, expected ordinary parity |

Stop on any lost/duplicated gold, item, spell, reward, progression, unexpected resurrection, login loop, or uncertain transaction. Do not repeat purchases or use GM correction to conceal an error. Preserve evidence and notify developers. A blocked scenario is not a pass. Do not move to production merely because this short owner smoke passes.

## Carried engineering requirements (no waiver)

- [Stage 2 runtime matrix](../stage-02/runtime-acceptance.md): full mode combinations, snapshot, legacy migration, all XP, native equipment/bot hooks.
- [Stage 3 runtime matrix](../stage-03/runtime-acceptance.md) and [first repair](shared-writer-first-repair-acceptance.md): seven prices, receipts, cancellation, concurrency, recovery and exact ownership.
- [Recovery](recovery-contract.md), [Tarnished Soul](tarnished-soul-contract.md), [achievement evidence](achievement-native-evidence-contract.md), [raid boon](raid-boon-writer-integration-contract.md): all approved lifecycle and persistent reward cases, with later approved decisions prevailing over dated proposal wording.
- [Stage 5 scoped acceptance](../stage-05/scoped-acceptance-review.md), [Stage 6 initial enrollment](../stage-06/initial-enrollment-readback.md), [startup/export](../stage-06/disposable-startup-export-acceptance.md): actual catalogue/version/selection parity, protected confirmation/readback, approved private/public publication gates.
- DEV-01's full Character Services plan and actual installed-stack inventory, consolidated assets, collision checks, backup and rollback, explicit final acceptance remain mandatory. No new deployment, additional expenditure or test dispatch authorized by this sheet.

Result record: ID | candidate | fixture alias | expected | observed | PASS/FAIL/BLOCKED | sanitized evidence link | issue/repair/retest reference. Keep real account IDs and credentials out of shared evidence. Developers own the evidence and remediation; owner can give short observations.
