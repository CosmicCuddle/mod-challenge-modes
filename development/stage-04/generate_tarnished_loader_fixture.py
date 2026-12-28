"""Generate tiny synthetic DBCs from the provisional approved recipe.

No owner game data, database, client, or server access.
"""
import struct
import sys
from pathlib import Path
from stage_spell_dbc import append_spell, digest, FIELDS, WIDTH
from tarnished_soul_draft import draft_record


def dbc(rows, fields, strings=b"\0"):
    return (struct.pack("<4s4I", b"WDBC", len(rows), fields, fields * 4, len(strings))
            + b"".join(struct.pack("<" + "I" * fields, *row) for row in rows)
            + strings)


def generate(folder):
    folder.mkdir(exist_ok=False)
    original = [0] * FIELDS
    original[0] = 17
    original[136] = 1
    base = dbc([original], FIELDS, b"\0Synthetic original\0")
    row, strings = draft_record()
    candidate, _ = append_spell(base, digest(base), row, strings, {19})
    (folder / "Spell.dbc").write_bytes(candidate)
    (folder / "original.Spell.dbc").write_bytes(base)
    (folder / "SpellDuration.dbc").write_bytes(dbc([[21, 0xffffffff, 0, 0xffffffff]], 4))
    (folder / "finite.SpellDuration.dbc").write_bytes(dbc([[21, 1000, 0, 1000]], 4))
    bad = bytearray(candidate)
    struct.pack_into("<I", bad, 20 + WIDTH + 133 * 4, 92)
    (folder / "wrong-icon.Spell.dbc").write_bytes(bad)
    bad = bytearray(candidate)
    struct.pack_into("<I", bad, 20 + WIDTH + 80 * 4, 1)
    (folder / "wrong-amount.Spell.dbc").write_bytes(bad)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("expected new synthetic fixture directory")
    generate(Path(sys.argv[1]))
