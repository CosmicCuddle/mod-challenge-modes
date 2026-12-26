# Achievement difficulty handler review
24 December 2026. Source pin 3d32a260a20a10550ef35a0ecd1dea85d940508f. Stage4 policy workflow 51617877028 completed success; 110 assertions in new test. No native gameplay acceptance.

ChallengeModes.cpp:
- 1725–1726: existing XP defaults 0.50 and 0.25 match approved minima.
- 1763–1771: legacy XP multiplication; snapshot path delegates to final hook. Final hook composition still requires review.
- 2032–2042: self-crafted requires signature and exact creator GUID.
- 2061–2067: quality <= ITEM_QUALITY_NORMAL.
- 2118–2135: legacy quest and dungeon-finder quest sources permitted, pet kill XP preserved. Do not change these exceptions.
- 2185–2239: Iron Man talent, quality, enchantment and class skill exceptions; full handler review pending.
- 520–560: configured disableLevel completes rule after durable level and existing claims. New achievement cannot infer continued restriction from selected bit or current level. Earlier disableLevel than milestone disqualifies; equal boundary requires verified event ordering before completion, not automatic rejection or award. Preserve existing completion and configured reward behaviour.

Difficulty predicate is dormant; fullRestrictionsVerified is externally supplied evidence, not native proof. No changes to XP or completion handlers. Remaining: final XP composition, active lifecycle and exact milestone ordering, Semi-Hardcore and Iron Man complete review, economy native coverage, durable delivery.


## 25 December 2026 — effective economy and presentation review
Pinned Stage4 1fb519623cf9970c75b54f27b27ae83fb053931a. Native synthetic DBC loader51775534379, catalogue audit51775534355 and policy51775534357 all passed. Extend draft non-Hardcore achievement descriptions to communicate approved natural milestone/progression requirements and actual minimum settings, without altering names, icons, category, IDs, points, grants or the existing Hardcore recipes. Descriptions are review wording, not final client publication.

Native source review ChallengeModes.cpp 1254–1329: free offers unchanged; fixed Tauren rite NPC3690 spell90068 unchanged; exact reviewed trainer overrides are applied before automatic classification, except Pet/Unknown; automatic riding/profession/class mapping, pet excluded, unresolved refuses. 1343–1422: copper component only, reviewed exact NPC/item override precedes automatic mount classification, unresolved refuses. 1425–1499: per-leg taxi quotes, personal repair funding, neutral-tier repair quote currently used; hypothetical boon quotes remain staff-only shadow. Preserve all approved exceptions and ordinary effective discounts. The approved per-category minimum settings are necessary, not proof of correct effective classification: e.g. a genuine class offer misclassified to profession can receive 2x instead of 3x despite all seven profile rates meeting preset. A verified correction of erroneous automatic classification is not inherently an easier setting. Do not categorically disqualify all overrides or legitimate discounts. Require reviewed authoritative offer classification, immutable override revision and native quote/charge coverage before attesting fullRestrictionsVerified; no new pricing rules or automatic eligibility from profile validity. Combined earned Soul repair discount remains approved after CoL, not a reason by itself to disqualify.

Native restrictions corroborated: SemiHardcore creature-death callback uses penalty latch and reconciliation, legacy equipped item removal/carried gold reset; death by itself does not invalidate otherwise active rule. SelfCrafted signature+creator; common or lower equipment; IronMan pre-resurrection veto, talent denial, quality, enchantment apply denial/removal allowed, class-skill exceptions, trade skill handling and consumable/food restrictions. No claim complete live enforcement or cross-module coverage. Native XP and economy handler review still not equivalent to durable continuous restriction evidence. No live or core changes.
