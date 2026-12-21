# Restricted private Alpha — owner-hosted test readiness

21 December 2026. Exact candidate a6bc9141da009362c04ffb9e06e16e9a76f57c60. GitHub run 50896973592/job157107370295 completed SUCCESS. Actual logs: 20:55:50 eight refusal guards; 21:44:43 full worldserver and dbimport link, executable SHA256 d3098fd1ba4fd17ea650ba8952260bc9c972dcd4523d9359cbffb20ee4e94f39, CLI checks; 21:47:23 Individual XP normalized locale 10 messages/20 translations, 13 empty challenge tables, all32 reward maps empty; 21:48:29 startup and loopback listener; 21:48:30 clean shutdown. No retained executable artifact or character gameplay evidence. No private owner assets used. The branch at inspection differed only by README checkpoint 575072d06f619a8acb8dc1c6cfa384bf43839422.

## Next bounded action: current source inventory, read-only

Run the following from the actual AzerothCore source checkout root (directory containing modules and src), never the binary install folder. No network, git pull, config or DB access, file write intended. Git optional locks disabled. Output names/revisions/dirty counts only; no credentials or remote URLs. The core inventory is not executable provenance. Non-Git modules or nested Git roots need review. Do not change a checkout to make the output match.

```bash
if [ -d src ] && [ -d modules ] && git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  for d in . modules/*/; do
    [ -d "$d" ] || continue
    if [ -e "$d/.git" ]; then
      rev=$(git -C "$d" rev-parse HEAD 2>/dev/null) || rev=UNKNOWN
      if changes=$(git --no-optional-locks -C "$d" status --porcelain --untracked-files=normal 2>/dev/null); then
        dirty=$(printf '%s\n' "$changes" | sed '/^$/d' | wc -l)
      else dirty=UNKNOWN; fi
      printf '%s | %s | changes=%s\n' "$d" "$rev" "$dirty"
    else printf '%s | NON-GIT\n' "$d"; fi
  done
else
  echo 'Run from AzerothCore source root (src and modules).'
fi
```

## Minimum actual gameplay cohort, only after compatibility and isolated host approval

Fresh separate source/build/config/data/database directories and loopback or explicitly private access; no live characters/credentials, production migrations or copied custom assets without permission. Keep historical source pins as a test baseline, not replacement of current core. CSA shared writer #91 still blocked; restrict services and avoid competing character mutations until reviewed. No Stage6 Shrine changes; use existing fixture selection path only after confirming appropriate stock fixture object and permissions. Existing private DBC package not required by this cohort.

| Case | Expected | Evidence |
|---|---|---|
| Ordinary fresh non-enrolled character | Normal login, quest/kill XP, equipment and stock services; no challenge rows or marker | logs, before/after counts |
| Staff fresh level1 character, Slow or Very Slow | Explicit selection, one acknowledged run+marker, expected XP ratio to same baseline | exact selection, XP inputs/outputs, row counts |
| Quest XP only + Slow | Quest XP retained at composed rate; kill/explore blocked, pet XP once, IP cap remains | comparative XP, pet, level |
| Item Quality | Reject green+ equipment, retain allowed white/grey, no item destruction | item IDs/quality and equip observations |
| Self-Crafted | Existing equipment must comply before confirm; own creator proof, reject others, no forced removal | creator and equip outcomes |
| Relog/restart | Same frozen rules, no duplicate run/claim, config drift cannot silently change existing selection | persisted rule evidence |
| Unsafe masks / rewards / markers / pending payment / nonstaff | Refuse, no state mutation | refusal logs and counts |
| Ordinary controls and eligible bots | No challenge effects on ordinary characters | XP, equipment, maintenance results |

No destructive modes, paid challenge pricing, recovery, permanent rewards, public enrollment or publication. Do not use GM level commands as evidence of naturally earned progression. No actual client gameplay executed. Any discrepancy holds further activation. Owner approval required for isolated host execution; no live git pull. Preserve backups and all outstanding release gates.
