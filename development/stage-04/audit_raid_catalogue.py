#!/usr/bin/env python3
"""Offline, read-only raid source audit; never produces an approved catalogue."""
import argparse
import csv
import hashlib
import json
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent
MAX_BYTES = 16 * 1024 * 1024
FIELDS = 23
MAPS = {"molten-core": 409, "blackwing-lair": 469, "zulgurub": 309,
        "ruins-of-ahnqiraj": 509, "temple-of-ahnqiraj": 531,
        "onyxia-wotlk": 249, "naxxramas-wotlk": 533,
        "karazhan": 532, "hyjal": 534, "magtheridons-lair": 544,
        "serpentshrine-cavern": 548, "tempest-keep-eye": 550,
        "black-temple": 564, "gruuls-lair": 565, "zulaman": 568,
        "sunwell-plateau": 580, "eye-of-eternity": 616,
        "obsidian-sanctum": 615, "ulduar": 603, "trial-of-the-crusader": 649,
        "vault-of-archavon": 624, "icecrown-citadel": 631, "ruby-sanctum": 724}
# Script indices represented by base SQL, NOT required encounter policy.
# ICC and Ruby Sanctum have additional non-roster script states.
WOTLK = {"eye-of-eternity": (0,), "obsidian-sanctum": tuple(range(4)),
         "ulduar": tuple(range(14)), "trial-of-the-crusader": tuple(range(5)),
         "vault-of-archavon": tuple(range(4)),
         "icecrown-citadel": (0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 12),
         "ruby-sanctum": (0, 1, 2, 6)}
TBC = {"karazhan": 11, "hyjal": 5, "magtheridons-lair": 1,
       "serpentshrine-cavern": 6, "tempest-keep-eye": 4,
       "black-temple": 9, "gruuls-lair": 2, "zulaman": 6,
       "sunwell-plateau": 6}
LATER = {"onyxia-wotlk": 1, "naxxramas-wotlk": 15}
# IP pinned source uses the 10-man heroic difficulty slot for restored 40-player raids.
# This is a source hypothesis to inspect, NOT installed mapping evidence.
RESTORED_DIFFICULTY = 2
RESTORED = {"onyxia-vanilla": (249, 301000), "naxxramas-vanilla": (533, 351019)}


def read_bounded(path):
    with Path(path).open("rb") as f:
        data = f.read(MAX_BYTES + 1)
    if len(data) > MAX_BYTES:
        raise ValueError("input exceeds audit size limit")
    return data


def number(text):
    if not text.isascii() or not text.isdecimal() or len(text) > 10:
        raise ValueError("invalid unsigned integer")
    value = int(text)
    if value > 0xffffffff:
        raise ValueError("integer outside uint32")
    return value


def tsv(data, columns):
    lines = data.decode("utf-8-sig").splitlines()
    # Accept plain TSV and the owner's database export with each field
    # enclosed in quotes. Refuse mixed/malformed quoting rather than repair it.
    def fields_of(line):
        fields = line.split("\t")
        if all('"' not in field for field in fields):
            return fields
        if all(len(field) >= 2 and field[0] == field[-1] == '"'
               and '"' not in field[1:-1] for field in fields):
            return [field[1:-1] for field in fields]
        raise ValueError("malformed TSV quoting")

    if not lines or fields_of(lines[0]) != list(columns):
        raise ValueError("unexpected TSV columns")
    for line in lines[1:]:
        fields = fields_of(line)
        if len(fields) != len(columns):
            raise ValueError("malformed TSV record")
        yield fields


def indexed(rows):
    result = {}
    for key, value in rows:
        if not key or key in result:
            raise ValueError("zero or duplicate encounter ID")
        result[key] = value
    return result


def parse_dbc(data):
    if len(data) < 20:
        raise ValueError("truncated DBC header")
    magic, count, fields, width, strings = struct.unpack_from("<4s4I", data)
    if (magic != b"WDBC" or fields != FIELDS or width != FIELDS * 4
            or strings < 1 or 20 + count * width + strings != len(data)):
        raise ValueError("unexpected DungeonEncounter.dbc layout")
    return indexed((eid, (mapid, difficulty, bit))
                   for eid, mapid, difficulty, _, bit in
                   (struct.unpack_from("<5I", data, 20 + i * width)
                    for i in range(count)))


def parse_overlay(data):
    return indexed((number(row[0]), tuple(map(number, row[1:])))
                   for row in tsv(data, ("ID", "MapID", "Difficulty", "Bit")))


def parse_credits(data):
    return indexed((number(row[0]), tuple(map(number, row[1:])))
                   for row in tsv(data, ("entry", "creditType", "creditEntry")))


def parse_candidates(data):
    columns = ("raid_candidate", "script_index_not_dbc_bit", "dbc_id",
               "base_credit_type", "base_credit_entry",
               "base_last_encounter_dungeon", "effective_mapping_status")
    records = {}
    for raid, script, eid, kind, credit, last, status in tsv(data, columns):
        if raid not in MAPS or status != "unverified":
            raise ValueError("unexpected source candidate identity/status")
        key = number(eid)
        if not key or key in records:
            raise ValueError("duplicate candidate ID")
        records[key] = (raid, number(script), number(kind), number(credit), number(last))
    if not records:
        raise ValueError("empty source catalogue")
    return records


# Owner-approved Option A for the pinned source roster only. These are
# script indices, never native mask bits or approved installed identities.
OPTIONAL_SOURCE_INDICES = {"zulgurub": frozenset((6, 7, 8, 9)),
                           "obsidian-sanctum": frozenset((1, 2, 3)),
                           "ulduar": frozenset((13,))}


def source_policy(candidates):
    return [dict(id=eid, raid=raid, script_index=script,
                 proposed_installed_status="unverified",
                 owner_policy="optional" if script in OPTIONAL_SOURCE_INDICES.get(raid, ())
                 else "required-if-reviewed")
            for eid, (raid, script, _, _, _) in sorted(candidates.items())]


# Owner-supplied numeric snapshot, 21 December 2026. NOT a source-script
# order or live approved catalogue. Retain exact map/difficulty/bit and
# credit identity separately from the standard source roster.
RESTORED_SNAPSHOT = {
    "onyxia-vanilla": {895: ((249, 2, 0), (0, 301000))},
    "naxxramas-vanilla": {
        1001 + bit: ((533, 2, bit), (1 if bit == 8 else 0, entry))
        for bit, entry in enumerate((351009, 351007, 351006, 351008, 351005,
            351020, 351036, 351035, 59450, 351028, 351003, 351004, 351000,
            351018, 351019))
    },
}


def inspect_restored_snapshot(effective, credits):
    result = []
    for raid, expected in RESTORED_SNAPSHOT.items():
        scope = (RESTORED[raid][0], RESTORED_DIFFICULTY)
        observed = {eid for eid, mapping in effective.items() if mapping[:2] == scope}
        changed = []
        for eid, (mapping, credit) in sorted(expected.items()):
            if effective.get(eid) != mapping or credits.get(eid) != credit:
                changed.append(dict(id=eid, expected_mapping=mapping,
                                    actual_mapping=effective.get(eid),
                                    expected_credit=credit, actual_credit=credits.get(eid)))
        extra_ids = sorted(observed - set(expected))
        result.append(dict(raid=raid, expected_count=len(expected),
                           matching_count=len(expected)-len(changed),
                           missing_scope_ids=sorted(set(expected)-observed),
                           extra_scope_ids=extra_ids, changed=changed,
                           status="matches supplied numeric snapshot" if not changed and not extra_ids
                           else "review required"))
    return result


def audit(dbc, overlay, credits, candidates):
    # Pinned DBCDatabaseLoader uses SQL row replacement by ID.
    # This models numeric mapping, NOT loader validation, spell/creature
    # existence, LFG checks, or the final in-memory encounter list.
    effective = dict(dbc)
    effective.update(overlay)
    issues, matches, restored, scopes = [], [], [], set()
    # Review all expected later-raid and restored source scopes even if
    # the anchor rows are missing. Never infer the actual loaded roster.
    scopes.update((MAPS[raid], difficulty) for raid in LATER for difficulty in (0, 1)
                  if any(c[0] == raid for c in candidates.values()))
    scopes.update((mapid, RESTORED_DIFFICULTY) for mapid, _ in RESTORED.values())
    # Inspect every observed TBC difficulty scope, even if every expected
    # source ID is absent. Do not assume a difficulty from raid size.
    tbc_maps = {MAPS[raid] for raid in TBC if any(c[0] == raid for c in candidates.values())}
    scopes.update((mapid, difficulty) for mapid, difficulty, _ in effective.values()
                  if mapid in tbc_maps)
    wotlk_maps = {MAPS[raid] for raid in WOTLK if any(c[0] == raid for c in candidates.values())}
    scopes.update((mapid, difficulty) for mapid, difficulty, _ in effective.values()
                  if mapid in wotlk_maps)
    for eid, (raid, script, kind, credit, _) in sorted(candidates.items()):
        mapping = effective.get(eid)
        actual = credits.get(eid)
        reasons = []
        if mapping is None:
            reasons.append("missing DBC identity")
        else:
            mapid, difficulty, bit = mapping
            scopes.add((mapid, difficulty))
            if (mapid != MAPS[raid] or difficulty > 3 or bit >= 32
                    or (raid in LATER and difficulty not in (0, 1))):
                reasons.append("unexpected DBC scope/index")
        if actual != (kind, credit):
            reasons.append("missing or changed credit")
        row = dict(raid=raid, id=eid, script_index=script,
                   mapping=mapping, credit=actual, source="sql" if eid in overlay else "dbc")
        if reasons:
            issues.append(dict(row, reasons=reasons))
        else:
            matches.append(row)
    # Any additional credit in a candidate's map/difficulty requires review;
    # don't silently ignore it to make the required roster appear complete.
    extra, conflicts, by_bit, by_credit = [], [], {}, {}
    for eid, credit in sorted(credits.items()):
        mapping = effective.get(eid)
        if mapping is None:
            continue
        mapid, difficulty, bit = mapping
        if (mapid, difficulty) in scopes:
            if eid not in candidates:
                extra.append(dict(id=eid, mapping=mapping, credit=credit))
            for key, store, label in [
                ((mapid, difficulty, bit), by_bit, "duplicate bit"),
                ((mapid, difficulty, *credit), by_credit, "duplicate credit")]:
                if key in store:
                    conflicts.append(dict(reason=label, ids=[store[key], eid], key=key))
                else:
                    store[key] = eid
    later_coverage = []
    for raid, expected_count in LATER.items():
        if not any(c[0] == raid for c in candidates.values()):
            continue
        for difficulty in (0, 1):
            indices = [m["script_index"] for m in matches
                       if m["raid"] == raid and m["mapping"][:2] == (MAPS[raid], difficulty)]
            later_coverage.append(dict(raid=raid, difficulty=difficulty,
                                       matched_script_indices=sorted(indices),
                                       missing_script_indices=sorted(set(range(expected_count)) - set(indices)),
                                       duplicate_script_indices=sorted({i for i in indices if indices.count(i) > 1}),
                                       status="source coverage only"))
    tbc_coverage = []
    for raid, expected_count in TBC.items():
        if not any(c[0] == raid for c in candidates.values()):
            continue
        difficulties = sorted({d for m, d in scopes if m == MAPS[raid]})
        for difficulty in difficulties or [None]:
            indices = [m["script_index"] for m in matches
                       if m["raid"] == raid and m["mapping"][:2] == (MAPS[raid], difficulty)]
            tbc_coverage.append(dict(raid=raid, difficulty=difficulty,
                                     matched_script_indices=sorted(indices),
                                     missing_script_indices=sorted(set(range(expected_count)) - set(indices)),
                                     duplicate_script_indices=sorted({i for i in indices if indices.count(i) > 1}),
                                     status="source coverage only"))
    wotlk_coverage = []
    for raid, expected_indices in WOTLK.items():
        if not any(c[0] == raid for c in candidates.values()):
            continue
        difficulties = sorted({d for m, d in scopes if m == MAPS[raid]})
        for difficulty in difficulties or [None]:
            indices = [m["script_index"] for m in matches
                       if m["raid"] == raid and m["mapping"][:2] == (MAPS[raid], difficulty)]
            wotlk_coverage.append(dict(raid=raid, difficulty=difficulty,
                                       matched_script_indices=sorted(indices),
                                       missing_script_indices=sorted(set(expected_indices) - set(indices)),
                                       duplicate_script_indices=sorted({i for i in indices if indices.count(i) > 1}),
                                       status="source coverage only; difficulty fallback not modeled"))
    for raid, (mapid, boss) in RESTORED.items():
        rows = [dict(id=eid, mapping=effective.get(eid), credit=credit)
                for eid, credit in sorted(credits.items()) if credit == (0, boss)]
        scope = (mapid, RESTORED_DIFFICULTY)
        scoped = [dict(id=eid, mapping=effective[eid], credit=credit)
                  for eid, credit in sorted(credits.items())
                  if eid in effective and effective[eid][:2] == scope]
        wrong_scope = [row for row in rows if row["mapping"] is None
                       or row["mapping"][:2] != scope or row["mapping"][2] >= 32]
        restored.append(dict(raid=raid, expected_map=mapid,
                             expected_difficulty=RESTORED_DIFFICULTY,
                             ip_boss_entry=boss, observed_credit_rows=rows,
                             scope_credit_rows=scoped, anchor_scope_issues=wrong_scope,
                             invalid_scope_bits=[row for row in scoped if row["mapping"][2] >= 32],
                             status="unverified restored variant; no complete roster approved"))
    return dict(status="review-only", owner_policy_source_classification=source_policy(candidates),
                matches=matches, issues=issues, extra=extra,
                conflicts=conflicts, restored=restored,
                restored_numeric_snapshot=inspect_restored_snapshot(effective, credits), later_coverage=later_coverage, tbc_coverage=tbc_coverage, wotlk_coverage=wotlk_coverage,
                unresolved_credit_ids=sorted(set(credits) - set(effective)),
                note="No approved catalogue, participation or grant authority. "
                     "Loader and complete roster review required.")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--dbc", required=True, type=Path)
    p.add_argument("--overlay", required=True, type=Path)
    p.add_argument("--credits", required=True, type=Path)
    p.add_argument("--candidates", type=Path,
                   default=ROOT / "raid-catalogue-source-candidates.tsv")
    args = p.parse_args()
    try:
        inputs = {key: read_bounded(getattr(args, key))
                  for key in ("dbc", "overlay", "credits", "candidates")}
        report = audit(parse_dbc(inputs["dbc"]), parse_overlay(inputs["overlay"]),
                       parse_credits(inputs["credits"]), parse_candidates(inputs["candidates"]))
        report["sha256"] = {key: hashlib.sha256(value).hexdigest()
                            for key, value in inputs.items()}
        print(json.dumps(report, indent=2, sort_keys=True))
    except (OSError, ValueError, struct.error) as error:
        p.exit(2, "audit refused: " + str(error) + "\n")


if __name__ == "__main__":
    main()
