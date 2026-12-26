"""Compose all currently planned Challenge Modes DBC changes offline.

No I/O, no installation, no final reservation or SQL authority. Inputs are
exact copied owner bytes (or synthetic fixtures) with caller-pinned hashes.
Never use a stale full Spell.dbc candidate as the base.
"""
import struct
from stage_spell_dbc import append_spell, split_spell, digest
from stage_achievement_title_dbc import append_review, split, reconstruct_original, text_register
from expanded_achievement_title_draft import load_expanded_records, load_non_hardcore
from hardcore_achievement_title_draft import load_proposal
from tarnished_soul_draft import draft_record
from unbroken_soul_display_proposal import proposed_record
from audit_reward_assets import inspect

MODIFIED = ("Spell.dbc", "Achievement.dbc", "CharTitles.dbc")
REFERENCES = ("Achievement_Criteria.dbc", "SpellIcon.dbc")
REQUIRED = MODIFIED + REFERENCES

def raw_rows(name, data):
    info = inspect(data, name)
    if info["duplicate_ids"] or info["zero_id_records"]:
        raise ValueError("invalid identity in " + name)
    n, f, w, s = struct.unpack_from("<4I", data, 4)
    strings = data[20+n*w:]
    if strings[0] or strings[-1]:
        raise ValueError("invalid string block")
    return list(struct.iter_unpack("<"+"I"*f, data[20:20+n*w])), strings

def text_at(strings, offset):
    if not 0 < offset < len(strings):
        raise ValueError("missing icon path")
    end = strings.find(b"\0", offset)
    if end < 0:
        raise ValueError("unterminated icon path")
    return strings[offset:end].decode("utf-8")

def compose_review(originals, expected_hashes, *, occupied_spell_ids, occupied_achievement_ids,
                   occupied_title_ids, occupied_title_bits, first_order=161):
    if set(originals) != set(REQUIRED) or set(expected_hashes) != set(REQUIRED):
        raise ValueError("complete five-file baseline required")
    for name in REQUIRED:
        if digest(originals[name]) != expected_hashes[name]:
            raise ValueError("stale baseline: " + name)
    # External occupancy inputs are supplied evidence only; empty is not
    # approval or proof that effective overlays have been checked.
    for values in (occupied_spell_ids, occupied_achievement_ids, occupied_title_ids, occupied_title_bits):
        if not isinstance(values, (set, frozenset)):
            raise ValueError("explicit occupancy sets required")
    recipes = load_expanded_records(first_order)
    achievement_rows = split("Achievement.dbc", originals["Achievement.dbc"])[2]
    by_id = {row[0]: row for row in achievement_rows}
    orders = {row[40] for row in achievement_rows if row[38] == 81}
    if orders.intersection(range(first_order, first_order+52)):
        raise ValueError("occupied achievement display order")
    criteria, _ = raw_rows("Achievement_Criteria.dbc", originals["Achievement_Criteria.dbc"])
    references = {row[1] for row in criteria} | {row[3] for row in criteria if row[2] == 8}
    icons, strings = raw_rows("SpellIcon.dbc", originals["SpellIcon.dbc"])
    icon_paths = {row[0]: text_at(strings, row[1]) for row in icons}
    for entry in load_proposal()["raids"]:
        source = by_id.get(entry["iconSourceAchievement"])
        if not source or source[42] != entry["icon"]:
            raise ValueError("raid icon source drift")
    for entry in load_non_hardcore()["achievements"]:
        if icon_paths.get(entry["icon"], "").casefold() != entry["texture"].casefold():
            raise ValueError("non-hardcore icon path drift")
    for words, _ in recipes["Achievement.dbc"]:
        if words[42] not in icon_paths:
            raise ValueError("missing achievement icon")

    # Reuse reviewed spell recipes, and append to the fresh original only.
    spell = originals["Spell.dbc"]
    n, records, original_strings, _ = split_spell(spell)
    spell_changes = []
    for words, localized in [draft_record()] + [proposed_record(level) for level in (60,70,80)]:
        if words[133] not in icon_paths:
            raise ValueError("missing Soul icon")
        spell, change = append_spell(spell, digest(spell), words, localized, occupied_spell_ids)
        spell_changes.append(change)
    n2, records2, strings2, _ = split_spell(spell)
    if n2 != n+4 or not records2.startswith(records) or not strings2.startswith(original_strings):
        raise ValueError("unrelated Spell.dbc change")
    if struct.pack("<4s4I", b"WDBC", n, 234, 936, len(original_strings))+records2[:len(records)]+strings2[:len(original_strings)] != originals["Spell.dbc"]:
        raise ValueError("spell rollback mismatch")
    candidates = {"Spell.dbc": spell}
    manifests = []
    for name, ids, bits in (
        ("Achievement.dbc", occupied_achievement_ids | references, set()),
        ("CharTitles.dbc", occupied_title_ids, occupied_title_bits),
    ):
        candidate, manifest = append_review(name, originals[name], expected_hashes[name], recipes[name], ids, bits)
        if reconstruct_original(name, candidate, manifest) != originals[name]:
            raise ValueError("rollback mismatch")
        candidates[name] = candidate
        manifests.append(manifest)
    manifest = {
        "status": "REVIEW ONLY - NOT INSTALLABLE",
        "original_sha256": dict(expected_hashes),
        "candidate_sha256": {name: digest(data) for name,data in candidates.items()},
        "modified": list(MODIFIED),
        "unchanged_references": list(REFERENCES),
        "added_records": {"Spell.dbc":4,"Achievement.dbc":52,"CharTitles.dbc":3},
        "spell_changes": spell_changes,
        "achievement_title_changes": manifests,
        "pending": ["effective SQL and ID reservations", "current duration/cast/range dependencies",
                    "client patch precedence", "actual native loading and gameplay", "shared writer", "owner deployment approval"],
    }
    lines = ["DBC RECORD CHANGES — REVIEW ONLY, NOT INSTALLABLE",
             "Spell.dbc original SHA256: "+expected_hashes["Spell.dbc"],
             "Spell.dbc candidate SHA256: "+digest(spell)]
    for change in spell_changes:
        lines += ["", f"ID {change['added_id']} — ADDED", "Before: ABSENT", "After:"]
        for i, value in enumerate(struct.unpack("<234I", bytes.fromhex(change["new_row_hex"]))):
            text = change["new_strings"].get(str(i))
            lines.append(f"  Field {i}: {value}"+(" | "+repr(text) if text is not None else ""))
        lines.append("Raw row hex: "+change["new_row_hex"])
    return candidates, manifest, "\n".join(lines)+"\n\n"+text_register(manifests)
