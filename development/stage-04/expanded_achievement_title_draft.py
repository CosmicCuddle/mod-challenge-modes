"""Synthetic/offline catalogue recipe composition, not DBC allocation.
Existing Hardcore draft preserved. Icon candidates are unverified against
current owner binaries. No new criteria, titles, native grants or writes.
"""
import json
from hardcore_achievement_title_draft import ROOT, draft_records, achievement_row, load_proposal

MODES = (
    ("semi-hardcore", "Against the Odds"),
    ("self-crafted", "Self-Made"),
    ("item-quality", "Humble Gear"),
    ("slow-xp", "The Long Road"),
    ("very-slow-xp", "The Endless Road"),
    ("quest-xp-only", "Questbound"),
    ("iron-man", "Iron Resolve"),
    ("cost-of-living", "The Price of Progress"),
)
SUFFIXES = ("Azeroth", "Outland", "Northrend")

def load_non_hardcore():
    return json.loads((ROOT / "non-hardcore-achievement-icon-candidates.json").read_text())

def expanded_records(hardcore, non_hardcore, first_order):
    rows = draft_records(hardcore, first_order)
    if first_order > 0xffffffff - 51:
        raise ValueError("expanded order overflow")
    if non_hardcore.get("status") != "isolated-icon-candidates-not-reserved":
        raise ValueError("not a candidate catalogue")
    entries = non_hardcore.get("achievements")
    if not isinstance(entries, list) or len(entries) != 24:
        raise ValueError("non-hardcore roster")
    used = {words[0] for words, _ in rows["Achievement.dbc"]}
    for i, entry in enumerate(entries):
        mode, prefix = MODES[i // 3]
        suffix = SUFFIXES[i % 3]
        level = 60 + 10 * (i % 3)
        expected = (6340 + i, mode, level, f"{prefix}: {suffix}")
        if (entry.get("id"), entry.get("mode"), entry.get("level"), entry.get("name")) != expected:
            raise ValueError("non-hardcore identity")
        if type(entry["id"]) != int or type(entry["level"]) != int or entry["id"] in used:
            raise ValueError("duplicate or invalid identity")
        icon = entry.get("icon")
        texture = entry.get("texture")
        if type(icon) != int or not 0 < icon <= 0xffffffff or not isinstance(texture, str) or not texture.startswith("Interface\\\\Icons\\\\") or "\0" in texture:
            raise ValueError("invalid candidate icon metadata")
        used.add(entry["id"])
        words, texts = achievement_row(entry, first_order + 28 + i, raid=False, category=81, points=0)
        texts[21] = f"Reach level {level} while eligible for {mode.replace('-', ' ').title()}."
        rows["Achievement.dbc"].append((words, texts))
    return rows

def load_expanded_records(first_order):
    return expanded_records(load_proposal(), load_non_hardcore(), first_order)
