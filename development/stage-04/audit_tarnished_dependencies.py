"""Read-only Tarnished Soul cast/range dependency review, no game mutation."""
import hashlib
import math
import struct
from pathlib import Path
import json
import sys

MAX_BYTES = 16 * 1024 * 1024


def read_id(path, fields, wanted=1):
    if path.is_symlink() or not path.is_file() or not 20 <= path.stat().st_size <= MAX_BYTES:
        raise ValueError("expected regular copied DBC within size limit")
    data = path.read_bytes()
    magic, count, cols, width, size = struct.unpack_from("<4s4I", data)
    if (magic != b"WDBC" or not count or cols != fields or width != fields*4
            or not size or 20+count*width+size != len(data)):
        raise ValueError("unexpected DBC layout")
    ids = set()
    found = None
    for offset in range(20, 20+count*width, width):
        row = data[offset:offset+width]
        eid, = struct.unpack_from("<I", row)
        if eid in ids:
            raise ValueError("duplicate DBC ID")
        ids.add(eid)
        if eid == wanted:
            found = row
    if found is None:
        raise ValueError("required dependency missing")
    return found, {"sha256": hashlib.sha256(data).hexdigest(), "records": count,
                   "id": wanted, "fields": fields}


def inspect(cast_path, range_path):
    cast, c = read_id(cast_path, 4)
    ranges, r = read_id(range_path, 40)
    c["cast_ms"], = struct.unpack_from("<i", cast, 4)
    values = struct.unpack_from("<4f", ranges, 4)
    r["range_min_hostile"], r["range_min_friendly"], r["range_max_hostile"], r["range_max_friendly"] = values
    r["flags"], = struct.unpack_from("<I", ranges, 20)
    if not all(math.isfinite(x) for x in values):
        raise ValueError("nonfinite range")
    return {"cast": c, "range": r,
            "status": "candidate static dependencies match" if c["cast_ms"] == 0 and all(x == 0 for x in values)
            else "review required",
            "scope": "raw copied rows only, not effective native SpellInfo or gameplay"}


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("provide copied SpellCastTimes.dbc and SpellRange.dbc")
    print(json.dumps(inspect(Path(sys.argv[1]), Path(sys.argv[2])), indent=2))
