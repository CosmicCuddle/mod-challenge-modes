# New challenge achievements and Hardcore titles — Stage 4 development design

## Owner requirements

20 December 2026: no achievements for reaching levels below 60; new level
milestone catalogue 60/70/80, including other challenge modes. Hardcore
titles stripped at authoritative Hardcore death, even if the player remains
a ghost, no restoration on relog or recovery. Historical achievements and
unrelated titles preserved. Additional per-raid Hardcore rewards, expansion
cap Unbroken Soul boons and conditional Tarnished Soul variants remain
design items; numerical amounts and names are not final. Do not rewrite the
existing configured milestone rewards or remove historical records.

## Evidence audit

Core bffb3f51adbaf73db2546c6d432cbcd8651998e4:
- Player::SetTitle(title,true) clears the selected title if it matches,
  clears the known-title bit, sends title lost packet and updates OWN_RANK.
  CharTitles ID and bit_index are separate; collision checking both required.
- AchievementMgr.cpp load of historical completed achievements retroactively
  grants native achievement_reward title IDs. CompletedAchievement grants
  native title rewards again on achievement completion. Do NOT attach
  Hardcore-exclusive revocable titles to ordinary achievement_reward rows.
- Module b566319f2757d74edcc681c3ca0dd36424e506c0
  ReconcileDevelopmentEntitlements captures active-rule configured milestones
  at persisted level and ApplyDevelopmentTitleClaims replays every existing
  title claim even after failure. This is an existing Stage 2 fixture behavior
  that must be addressed explicitly for dedicated new titles and reviewed
  existing title allocations before release; not blanket remove or rewrite
  existing shared title IDs. Existing achievements may have legacy thresholds.
  New catalogue must not use generic level inference as proof of past survival.

## Proposed architecture

Separate permanent evidence from derived ownership. New milestones require
exact verified event at 60/70/80, same activated run, continuous eligible
challenge state at event and actual IP entitlement (not just current level
or expansion bit). No historical backfill or synthetic grant from admin
level change without explicit review. Future one-time durable claim key must
include character/run and stable catalogue entry/version, with exact event
evidence and authoritative lifecycle. Raid and combination evidence require
separate specifications; no assumption final boss equals full clear.

Hardcore title display is an independently reconciled projection of that
claim plus still-active Hardcore status. Failed durable rule authorizes
revocation of reviewed exclusive Hardcore-only title identities even if a
title leaked without a claim; no native achievement title reward link, no
regrant after death. Other title sources remain untouched. Invalid/missing
evidence, shared bit/index or uncertain completed/legacy Hardcore lifecycle
must hold for review. Original failure/death record is revocation tombstone;
no need to delete historical achievement or claim. Exact durable save order
and ownership protocol still required; clear selected title via native API
on verified death and reconcile before visible gameplay after login,
with no title restoration by other scripts or commands. Audit all sources,
including GM commands, quest and achievement rewards, old snapshot config,
load/relog and client title masks before activation. Preserve custom
CharTitles and achievement categories; no new DBC IDs/SQL yet.

## Current scope

ChallengeMilestoneRewardPolicy.h is pure planning/validation only: tests
cover all 0–255 levels, invalid evidence and title grant/keep/revoke/no
replay, unrelated and uncertain cases. No runtime title stripping, award,
backfill, schema migration or DBC mutation. Existing configured rewards
remain unchanged, unresolved replay path mandatory release gate. Need
verified DBC assets and cross-module review before new IDs. No stable merge,
production change or Stage 5. Shared durable writer work remains deferred.

## Dormant evidence storage candidate

Additive development/stage-04/character_milestone_schema.sql defines level evidence with unique character/rule/60|70|80 and Hardcore raid evidence with unique character/stable raid key (not per difficulty, reset or revision). This is the proposed one-award-per-raid identity; final raid/difficulty catalogue remains open. Both capture catalogue revision and original activation timestamp; raid includes expansion and nonzero 32-byte evidence digest referencing separately retained verified completion evidence, not proof by itself. No DBC IDs, reward amounts, final raid definitions or grant records. Original failed rule is still the title revocation authority; retain all evidence on death. Fixture only guarded insert requires active rule and matching activation, exact saved milestone level, tests rollback, duplicates across catalogue revisions, pre-60 rejection, orphan/wrong run/failed/completed refusal and post-death history. Privileged writes can bypass joins; future reader must verify catalogue, original run, exact event order, durable lifecycle, evidence source and reject ambiguity (same-second death/event is not sufficient ordering). No runtime writer/reader, no schema readiness gate change; tables remain optional/dormant until reviewed integration. Existing schema untouched; no historical backfill or migration deployment.
