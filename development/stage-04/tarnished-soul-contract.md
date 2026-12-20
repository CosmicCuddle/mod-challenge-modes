# Tarnished Soul — cosmetic-only development contract

Owner-approved: visible permanent mark of Hardcore recovery, 0% stat penalty.
No new gameplay effect, no player-selectable spell, no automatic resurrection.
Original v1.4 unavailable this session; confirmed rules retained from handover.

## Evidence and ID safety

Coordination Reference-Library/DBC/Spell-2026-12-04.md and manifest:
owner-provided Spell.dbc SHA256 42cb15b6da6dc5a0761eb90bc227207e42682943886f60f4c72a83200dc418df,
50,036 records, max ID 90066. 13 December Plainsrunning inventory has same
hash; it is not proof of current installed server/client bytes. Last CSV shard
contains Rockbiter 90059–90066. Naxxramas Core bf92bf0aa4caefb7ce0e43514151386043ffcd2c
documents custom racial/Warrior spells 90050–90057 and prior review identified
Plainsrunning 90067/90068. Do not assume next ID free. No ID reserved and no
DBC or SQL edits. Before allocating, inspect actual current server/client
Spell.dbc, SpellIcon.dbc and duration records, all custom pending reservations,
SQL incoming/outgoing linked/proc/script/pet/area/group references, core and
module spell scripts and generic aura callbacks. Confirm exact asset hashes
and owner-approved ID; preserve existing rows and known-working client patches.

## Proposed spell shape (not an installable DBC row)

One non-passive self-targeted APPLY_AURA / DUMMY effect (6 / 4), zero amount,
no periodic tick, trigger, additional effects, mechanic, dispel type, family
flags, proc, costs or stacking. Permanent duration, forced negative visible
aura, non-cancelable, persists through death, approved icon and client text.
Name: Tarnished Soul. Proposed tooltip: "Your Hardcore journey ended. You
returned to life and permanently left Hardcore. This mark has no effect on
your abilities or attributes." Exact DBC flags and client visibility require
native proof; DUMMY does not alone establish harmlessness. Core
bffb3f51adbaf73db2546c6d432cbcd8651998e4 HandleAuraDummy calls pet aura lookup
and contains spell-specific side effects. Native shape inspection is
read-only, checks current SpellInfo attributes, effect, targeting, duration,
outgoing linked/proc/pet/area and related area lookups. It is not an exhaustive
SQL/reference audit or proof of harmlessness. Do not cast until reviewed.

## Receipt-driven persistence

Permanent authority is a validated delivered recovery receipt, not an aura
row. Pure PlanMark requires reviewed exact assets, valid native shape and
delivered state; one matching self application with one stack stays;
missing mark on stable living attachment may be restored once. Unexpected
mark on unrecovered character, conflicting caster, duplicate applications,
bad stack/shape/assets or invalid receipt holds for review, never removes
another spell blindly. While dead, absent mark is deferred to safe later
reconciliation; intended death-persistent flag still needs tests. No native
cast or timer implemented, no mark on merely pending recovery, no recovery
authorization. Future controlled hooks after durable delivery/login/
resurrection and bounded removal reconciliation must avoid cast recursion,
global scans and reapplying unrelated auras. Check actual native AddAura
application flags, persistence, incoming linked/proc/area/script effects,
client icon/name/tooltip, dispel/cancel, death/relog/restart, visible aura
slot pressure, duplicate prevention, stat/damage/healing/movement/XP and
proc parity, other challenges and Playerbots. No production, new enrollment
or shared-writer bypass.
