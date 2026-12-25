# Actual private R2 DBC loader readback — 25 December 2026

Owner's existing R2 review ZIP was available locally, SHA256 2568b54298cb74acfe9ac7d1d62a07b6bc710d1489b724325b7b1848a6ee6e01. Extracted only to a disposable local directory; all 11 entries listed in SHA256SUMS.txt matched. No upload of raw assets, no owner source modification, no database or worldserver execution.

## Native implementation provenance
Fetched exact DBCFileLoader.cpp and DBCFileLoader.h from coordinated core candidate 184608beb62469b89ddd1e02657dac4d81d16de9. Locally transcribed and checked actual Git blob identities with git hash-object (the initial cpp transcription differed in a diagnostic string; corrected before compile):
- src/common/DataStores/DBCFileLoader.cpp 973bc238c26acfb91a9aa248bdcd55140108aea5
- src/common/DataStores/DBCFileLoader.h 6838c3261ba78bc577f490182c7955083ede30f6
- format strings for SpellEntryfmt, Achievementfmt, CharTitlesEntryfmt and AchievementCriteriafmt copied verbatim from fetched src/server/shared/DataStores/DBCfmt.h blob8759b1bd61fccbe5f3bd032d282e6f237ea3ce86 (full fmt header not compiled).

Compiled exact loader cpp/h with g++ -std=c++20 -O2 -Wall -Wextra -I. DBCFileLoader.cpp probe.cpp -o probe in local sandbox. Minimal local Define.h adapters define uint32/int32/uint8 and standard includes; Errors.h ASSERT maps to enabled C assert; ByteConverter adapter static_asserts little-endian host and leaves EndianConvert unchanged on that host. These adapters are not exact production dependencies; no full native DBCStorage/SpellInfo, overlay, server startup, client rendering or gameplay claim.

Standalone probe invokes Load, AutoProduceData, AutoProduceStrings and GetFormatRecordSize for all four actual binary files; validates exact raw shape/count and unique IDs; every loaded row has correct native sparse index; compares every retained numeric field bit-for-bit and retained string text to the raw record; requires all 59 proposed IDs. Exact run output:
```
PASS review_candidate/Spell.dbc rows=50069 indexed=50069 numeric=7760695 strings=1602208 candidateIDs=4
PASS review_candidate/Achievement.dbc rows=1872 indexed=1872 numeric=14976 strings=29952 candidateIDs=52
PASS review_candidate/CharTitles.dbc rows=145 indexed=145 numeric=290 strings=4640 candidateIDs=3
PASS unchanged_reference/Achievement_Criteria.dbc rows=7657 indexed=7657 numeric=99541 strings=0 candidateIDs=0
```
All 59,743 rows checked; 7,875,502 numeric and 1,636,800 retained string comparisons. SpellIcon.dbc not native server load tested, remains unchanged checked reference. Prior structural/manifest/rollback proof retained. No actual current SpellDuration/Range/CastTimes files supplied for this test; no dependency/client test implied. R2 ZIP unchanged, review only; final installed overlay and actual server/client loading, final allocations and entitlement writer still outstanding.

## Joint XP cap review
DEV-01 checkpoints265–266, Issue91 comment8066785865. Verified shared core branch head184608beb62469b89ddd1e02657dac4d81d16de9, exact diff vs80542db includes only PersonalXPAwardCap.h Compose helper, Player.cpp monotonic cap composition call and combined_xp_cap_test.cpp. Run51788065413 job160102738436 completed success (syntax gate; other job skipped). Composition min preserves realm/trial and both cap outputs, calls each once; no independent award or change to quest-money computation. Standalone test source covers attempted increases, zero ceiling, reduced-cap overflow/veto. This is not actual combined Player execution. Unreduced legacy path still unchanged and lacks explicit Challenge zero-threshold/veto guard; IP1a88f7 default-off PersonalXPAwardCap option and nonpositive bot behavior remain unresolved, as in previous review. Do not equate adding dispatcher with verified IP progression enforcement; do not flip config. No core edits or extra writer.

Next: joint native caller review and exact protected payment ownership, real combined Player/quest/pet gameplay, actual full startup and current client/SQL overlay verification. No production, stable merge, Stage6/7 or extra spending. Full completion before installation; provide active workflow links.
