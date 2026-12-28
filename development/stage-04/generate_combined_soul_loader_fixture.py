"""Synthetic combined Soul fixture only; no owner files or database."""
import struct
import sys
from pathlib import Path
from stage_spell_dbc import append_spell, digest, FIELDS, WIDTH
from tarnished_soul_draft import draft_record
from unbroken_soul_display_proposal import proposed_record
from generate_tarnished_loader_fixture import dbc

def generate(folder):
    folder.mkdir(exist_ok=False)
    original = [0] * FIELDS
    original[0] = 17
    original[136] = 1
    candidate = dbc([original], FIELDS, b"\0Synthetic original\0")
    for words, strings in [draft_record()] + [proposed_record(level) for level in (60, 70, 80)]:
        candidate, _ = append_spell(candidate, digest(candidate), words, strings, {19})
    (folder / "Spell.dbc").write_bytes(candidate)
    (folder / "SpellDuration.dbc").write_bytes(dbc([[21, 0xffffffff, 0, 0xffffffff]], 4))
    (folder / "finite.SpellDuration.dbc").write_bytes(dbc([[21, 1000, 0, 1000]], 4))
    # Each Soul must be individually present, harmless and correctly localized.
    for i in range(4):
        for label, field, value in (
            ("missing", 0, 30+i), ("icon", 133, 92),
            ("effect", 71, 2), ("amount", 80, 1),
            ("trigger", 116, 17), ("stack", 49, 2),
            ("name", 136, 1), ("flags", 4, 0),
        ):
            bad = bytearray(candidate)
            struct.pack_into("<I", bad, 20 + (i+1)*WIDTH + field*4, value)
            (folder / f"bad-{90070+i}-{label}.dbc").write_bytes(bad)
        if i:
            bad = bytearray(candidate)
            struct.pack_into("<I", bad, 20 + (i+1)*WIDTH + 153*4, 1)
            (folder / f"bad-{90070+i}-rank.dbc").write_bytes(bad)

if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("expected new synthetic fixture directory")
    generate(Path(sys.argv[1]))
