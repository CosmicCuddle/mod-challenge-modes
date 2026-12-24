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
