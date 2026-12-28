#!/usr/bin/env python3
"""Read copied WDBC assets only. Output inventory, never allocate or edit IDs."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

# Six widths from pinned core DBCfmt.h. SpellIcon is client-side and
# absent from that core loader; its two-field layout is a review hypothesis.
LAYOUTS = {"Spell.dbc": 234, "SpellIcon.dbc": 2, "SpellDuration.dbc": 4,
           "CharTitles.dbc": 37, "Achievement.dbc": 62,
           "Achievement_Criteria.dbc": 31, "DungeonEncounter.dbc": 23}
MAX_BYTES = 128 * 1024 * 1024


def inspect(data, name):
    if name not in LAYOUTS or len(data) < 20 or len(data) > MAX_BYTES:
        raise ValueError("unknown asset or invalid length")
    magic, count, fields, width, strings = struct.unpack_from("<4s4I", data)
    if (magic != b"WDBC" or fields != LAYOUTS[name] or width != fields * 4
            or not count or not strings or 20 + count * width + strings != len(data)):
        raise ValueError("unexpected WDBC layout: " + name)
    ids, duplicates, zero = set(), set(), 0
    bits = {}
    for i in range(count):
        offset = 20 + i * width
        eid = struct.unpack_from("<I", data, offset)[0]
        if eid == 0:
            zero += 1
        if eid in ids:
            duplicates.add(eid)
        ids.add(eid)
        if name == "CharTitles.dbc":
            bit = struct.unpack_from("<I", data, offset + 36 * 4)[0]
            bits.setdefault(bit, []).append(eid)
    result = dict(sha256=hashlib.sha256(data).hexdigest(), records=count,
                  fields=fields, bytes=len(data), min_id=min(ids), max_id=max(ids),
                  duplicate_ids=sorted(duplicates), zero_id_records=zero,
                  occupied_ids=sorted(ids))
    if name == "CharTitles.dbc":
        result["title_bits"] = [{"bit": bit, "ids": values}
                                for bit, values in sorted(bits.items())]
        result["duplicate_title_bits"] = [bit for bit, values in sorted(bits.items())
                                          if len(values) > 1]
    return result


def inventory(folder):
    result = {}
    for name in LAYOUTS:
        path = folder / name
        if path.is_symlink() or not path.is_file():
            raise ValueError("missing or nonregular copied asset: " + name)
        with path.open("rb") as stream:
            data = stream.read(MAX_BYTES + 1)
        result[name] = inspect(data, name)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--server-copy", required=True, type=Path)
    parser.add_argument("--client-copy", type=Path)
    args = parser.parse_args()
    try:
        server = inventory(args.server_copy)
        report = {"status": "review-only", "server": server,
                  "note": "Raw copied file occupancy only; no SQL overrides, patch precedence, native validation or allocation authority."}
        if args.client_copy:
            client = inventory(args.client_copy)
            report["client"] = client
            report["identical_bytes"] = {name: server[name]["sha256"] == client[name]["sha256"]
                                         for name in LAYOUTS}
        print(json.dumps(report, indent=2, sort_keys=True))
    except (OSError, ValueError, struct.error) as error:
        parser.exit(2, "inventory refused: " + str(error) + "\n")


if __name__ == "__main__":
    main()
