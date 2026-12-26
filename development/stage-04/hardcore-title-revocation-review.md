# Hardcore title ownership and death revocation — Stage 4 review

Owner requirement: revoke Hardcore-only titles on authoritative death, not
on optional recovery; achievements and unrelated titles must remain.
No new title ID or bit allocated. Existing configured titles are NOT
presumed exclusive.

## Pinned native evidence

Core bffb3f51adbaf73db2546c6d432cbcd8651998e4:
- Player.h KNOWN_TITLES_SIZE=3, MAX_TITLE_INDEX=192; CharTitlesEntry
  (DBCStructure.h) has distinct ID and bit_index. Player::HasTitle and
  SetTitle use the bit. Chosen title is also a bit, with zero sentinel.
- Player.cpp lines 14979–15013: SetTitle(title,true) clears the selected
  title if matching, removes that bit, sends title-lost packet, updates
  OWN_RANK criteria. No raw bitfield SQL needed for ordinary native removal.
  Native removal is in-memory; ordinary character save serializes all
  known title words and chosen title (16532/16571,16672/16711).
- AchievementMgr.cpp lines 643–648 retroactively grants achievement title
  rewards during loading; lines 2356–2358 grants on completion. Do not use
  an ordinary achievement_reward title for a revocable Hardcore title,
  or delete the achievement to suppress replay.
- Existing ApplyDevelopmentTitleClaims in ChallengeModes.cpp validates
  claim identity but replays titles even after failure. This is intentional
  for historical earned entitlements generally, but unsuitable for new
  exclusive Hardcore titles. Do not blanket-delete/suppress legacy claims.
  Existing level and login hooks call title claims reconciliation.
- Loaded quest definitions also contain title grants; external custom
  scripts, GM tools, modules, historical snapshots/configs and client data
  can grant or alias title bits. A DBC name alone establishes no ownership.

## Implemented safety checkpoint

Dedicated new title candidates must use an exact reviewed DBC ID and
nonzero bit within native capacity. Dormant loaded collision screen compares
ID/bit and counts all loaded DBC entries sharing that bit; refuses any loaded
achievement or quest reward referencing the ID or another rule in the
supplied snapshot referencing the ID/bit (also refuses missing other
title definitions). This is a one-time review helper, not a per-player scan
or authorization. Still need independent review of all historical/other
snapshots, configs, SQL and scripts, exact server/client hashes and asset
reservation. No global scan registered. Existing snapshot admission and
title-claim replay now refuse out-of-range title bits before native mutation;
valid configured titles keep their prior behavior.

## Proposed integration sequence (not activated)

Use a reviewed exclusive new title catalogue; link each title to verified
earned claim and active Hardcore lifecycle. On committed original death
and on login reconciliation, plan idempotent native removal only for those
exact exclusive assets. Preserve claims, achievements, boons and other
titles. For the new exclusive catalogue, route grant/replay through the
same authoritative lifecycle so a failed character never receives a title
from a historical claim. If chosen title still references a removed bit,
clear only that selection. Unknown, colliding or invalid assets held for
review. Do not modify historical configured title policies by inference.
Do not bypass shared writer, actual death/save ordering or owner asset
approval. Do not add competing raw SQL title edits.

Acceptance requires actual DBC/server/client identity, title already
selected/unselected, simultaneous unrelated titles, multiple exclusive
titles, stale title claims, pre/post-death save and restart, achievement
replay, GM/other module interactions, recovered character, and bot/ordinary
behavior. Verify no new achievements below level 60. No gameplay execution,
revocation, reward grants, asset edits, migration or production changes
in this checkpoint.
