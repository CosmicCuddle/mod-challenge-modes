import struct
import unittest
from audit_raid_catalogue import (audit, parse_dbc, parse_overlay, parse_credits,
                                  parse_candidates, source_policy, ROOT,
                                  inspect_restored_snapshot, RESTORED_SNAPSHOT)


def dbc(rows):
    records = b"".join(struct.pack("<23I", eid, mapid, difficulty, 0, bit, *([0] * 18))
                       for eid, mapid, difficulty, bit in rows)
    return struct.pack("<4s4I", b"WDBC", len(rows), 23, 92, 1) + records + b"\0"


class AuditTests(unittest.TestCase):
    def setUp(self):
        self.candidates = {663: ("molten-core", 0, 0, 12118, 0),
                           664: ("molten-core", 1, 0, 11982, 0)}
        self.binary = parse_dbc(dbc([(663, 409, 0, 9), (664, 409, 0, 2)]))
        self.credits = {663: (0, 12118), 664: (0, 11982)}

    def test_binary_bit_not_script_index(self):
        r = audit(self.binary, {}, self.credits, self.candidates)
        self.assertEqual(r["status"], "review-only")
        self.assertEqual(len(r["matches"]), 2)
        self.assertEqual(r["matches"][0]["mapping"], (409, 0, 9))
        self.assertEqual(r["matches"][0]["script_index"], 0)
        self.assertFalse(r["issues"])

    def test_overlay_replaces_by_id(self):
        overlay = parse_overlay(b"ID\tMapID\tDifficulty\tBit\n663\t409\t0\t2\n")
        r = audit(self.binary, overlay, self.credits, self.candidates)
        self.assertEqual(r["matches"][0]["source"], "sql")
        self.assertEqual(r["conflicts"][0]["reason"], "duplicate bit")

    def test_missing_changed_and_extra(self):
        r = audit(self.binary, {665: (409, 0, 4)},
                  {663: (0, 42), 665: (0, 123), 999: (0, 1)}, self.candidates)
        self.assertEqual(len(r["issues"]), 2)
        self.assertEqual(r["extra"][0]["id"], 665)
        self.assertEqual(r["unresolved_credit_ids"], [999])
        self.assertFalse(r["matches"])

    def test_mixed_map_and_invalid_bit(self):
        r = audit(self.binary, {663: (249, 0, 9), 664: (409, 0, 32)},
                  self.credits, self.candidates)
        self.assertEqual(len(r["issues"]), 2)

    def test_duplicate_credit_and_restored_separation(self):
        credits = {**self.credits, 665: (0, 12118), 700: (0, 301000), 701: (0, 10184)}
        r = audit(self.binary, {665: (409, 0, 4), 700: (249, 2, 0), 701: (249, 0, 0)},
                  credits, self.candidates)
        self.assertEqual(r["conflicts"][0]["reason"], "duplicate credit")
        self.assertEqual([x["id"] for x in r["restored"][0]["observed_credit_rows"]], [700])
        self.assertFalse(r["restored"][1]["observed_credit_rows"])
        self.assertIn("unverified", r["restored"][0]["status"])

    def test_quoted_database_exports(self):
        self.assertEqual(parse_overlay(b'"ID"\t"MapID"\t"Difficulty"\t"Bit"\r\n"895"\t"249"\t"2"\t"0"\r\n'), {895: (249, 2, 0)})
        self.assertEqual(parse_credits(b'"entry"\t"creditType"\t"creditEntry"\r\n"1009"\t"1"\t"59450"\r\n'), {1009: (1, 59450)})
        for line in [b'"1"\t0\t"1"', b'"1\t"0"\t"1"', b'"1"""\t"0"\t"1"', b'"1"\t"0"\t"-1"', b'"1"\t"0"\t"4294967296"']:
            with self.subTest(line=line), self.assertRaises(ValueError):
                parse_credits(b'"entry"\t"creditType"\t"creditEntry"\n'+line+b'\n')

    def test_bad_inputs_refused(self):
        for data in [b"", dbc([(663, 409, 0, 9)])[:-1],
                     dbc([(663, 409, 0, 9), (663, 409, 0, 2)]),
                     dbc([(0, 409, 0, 9)])]:
            with self.subTest(data=data[:20]), self.assertRaises(ValueError):
                parse_dbc(data)
        for data in [b"entry\tcreditType\tcreditEntry\n1\t0\t1\n1\t0\t2\n",
                     b"entry\tcreditType\tcreditEntry\n1\t-1\t2\n",
                     b"entry\tcreditType\tcreditEntry\n1\t0\t4294967296\n",
                     b"entry\tcreditType\tcreditEntry\n1\t0\n"]:
            with self.subTest(data=data), self.assertRaises(ValueError):
                parse_credits(data)

    def test_later_and_restored_scopes_never_interchange(self):
        candidates = {707: ("onyxia-wotlk", 0, 0, 10184, 46),
                      708: ("onyxia-wotlk", 0, 0, 10184, 257),
                      692: ("naxxramas-wotlk", 12, 1, 59450, 0)}
        # Synthetic mappings only, not installed DBC evidence.
        mapping = {707: (249, 2, 0), 708: (249, 1, 0),
                   692: (533, 0, 12), 900: (249, 2, 0), 901: (533, 2, 33)}
        credits = {707: (0, 10184), 708: (0, 10184), 692: (1, 59450),
                   900: (0, 301000), 901: (0, 123)}
        r = audit(mapping, {}, credits, candidates)
        self.assertEqual([m["id"] for m in r["matches"]], [692, 708])
        self.assertEqual(r["issues"][0]["id"], 707)
        self.assertEqual(r["later_coverage"][0]["missing_script_indices"], [0])
        self.assertEqual(r["later_coverage"][1]["matched_script_indices"], [0])
        self.assertEqual([row["id"] for row in r["restored"][0]["scope_credit_rows"]], [707, 900])
        self.assertEqual([row["id"] for row in r["restored"][1]["invalid_scope_bits"]], [901])
        self.assertEqual(r["conflicts"][0]["reason"], "duplicate bit")
        self.assertFalse(r["restored"][1]["observed_credit_rows"])
        self.assertEqual(r["status"], "review-only")

    def test_wrong_scope_restored_anchor_and_duplicate_later_index(self):
        candidates = {707: ("onyxia-wotlk", 0, 0, 10184, 46),
                      708: ("onyxia-wotlk", 0, 0, 10184, 257)}
        r = audit({707: (249, 0, 0), 708: (249, 0, 1), 900: (249, 1, 2)},
                  {}, {707: (0, 10184), 708: (0, 10184), 900: (0, 301000),
                       901: (0, 351019)}, candidates)
        self.assertEqual(r["later_coverage"][0]["duplicate_script_indices"], [0])
        self.assertEqual(r["later_coverage"][1]["missing_script_indices"], [0])
        self.assertEqual(r["restored"][0]["anchor_scope_issues"][0]["id"], 900)
        self.assertEqual(r["restored"][1]["anchor_scope_issues"][0]["id"], 901)
        self.assertEqual(r["unresolved_credit_ids"], [901])

    def test_tbc_missing_roster_does_not_hide_extra_credit(self):
        candidates = {652: ("karazhan", 0, 0, 16152, 0),
                      655: ("karazhan", 3, 0, 16812, 0),
                      651: ("magtheridons-lair", 0, 0, 17257, 176)}
        r = audit({990: (532, 0, 4), 991: (532, 0, 4)}, {},
                  {990: (0, 500), 991: (0, 501)}, candidates)
        self.assertEqual(len(r["issues"]), 3)
        self.assertEqual([x["id"] for x in r["extra"]], [990, 991])
        self.assertEqual(r["conflicts"][0]["reason"], "duplicate bit")
        coverage = {row["raid"]: row for row in r["tbc_coverage"]}
        self.assertEqual(coverage["karazhan"]["missing_script_indices"], list(range(11)))
        self.assertEqual(coverage["magtheridons-lair"]["difficulty"], None)
        self.assertEqual(coverage["magtheridons-lair"]["missing_script_indices"], [0])

    def test_tbc_coverage_distinguishes_observed_difficulties(self):
        candidates = {652: ("karazhan", 0, 0, 16152, 0),
                      655: ("karazhan", 3, 0, 16812, 0)}
        r = audit({652: (532, 0, 10), 655: (532, 1, 7)}, {},
                  {652: (0, 16152), 655: (0, 16812)}, candidates)
        self.assertEqual([x["matched_script_indices"] for x in r["tbc_coverage"]], [[0], [3]])
        self.assertEqual([x["difficulty"] for x in r["tbc_coverage"]], [0, 1])
        self.assertEqual(r["status"], "review-only")

    def test_wotlk_sparse_indices_and_no_difficulty_fallback_inference(self):
        candidates = {847: ("icecrown-citadel", 2, 1, 72959, 0),
                      854: ("icecrown-citadel", 10, 1, 72706, 0),
                      887: ("ruby-sanctum", 6, 0, 39863, 293)}
        r = audit({847: (631, 0, 2), 854: (631, 0, 9),
                   990: (631, 2, 0), 887: (724, 1, 3)}, {},
                  {847: (1, 72959), 854: (1, 72706),
                   990: (0, 36612), 887: (0, 39863)}, candidates)
        coverage = {(x["raid"], x["difficulty"]): x for x in r["wotlk_coverage"]}
        icc = coverage[("icecrown-citadel", 0)]
        self.assertEqual(icc["matched_script_indices"], [2, 10])
        self.assertNotIn(9, icc["missing_script_indices"])
        self.assertNotIn(13, icc["missing_script_indices"])
        self.assertEqual(coverage[("icecrown-citadel", 2)]["matched_script_indices"], [])
        self.assertEqual(coverage[("ruby-sanctum", 1)]["missing_script_indices"], [0, 1, 2])
        self.assertEqual([x["id"] for x in r["extra"]], [990])
        self.assertEqual(r["status"], "review-only")

    def test_wotlk_scripted_credit_type_and_missing_scope(self):
        candidates = {637: ("trial-of-the-crusader", 2, 1, 68184, 0),
                      748: ("ulduar", 4, 1, 65195, 0)}
        r = audit({637: (649, 3, 2)}, {}, {637: (0, 68184)}, candidates)
        self.assertFalse(r["matches"])
        self.assertEqual(len(r["issues"]), 2)
        coverage = {x["raid"]: x for x in r["wotlk_coverage"]}
        self.assertEqual(coverage["ulduar"]["difficulty"], None)
        self.assertEqual(coverage["ulduar"]["missing_script_indices"], list(range(14)))

    def test_owner_approved_source_classification(self):
        rows = parse_candidates((ROOT / "raid-catalogue-source-candidates.tsv").read_bytes())
        policy = source_policy(rows)
        optional = {x["id"] for x in policy if x["owner_policy"] == "optional"}
        self.assertEqual(optional, {787, 788, 790, 792, 736, 737, 738, 739, 740, 741, 757, 771})
        self.assertEqual(sum(x["owner_policy"] == "required-if-reviewed" for x in policy), 211)
        self.assertTrue(all(x["proposed_installed_status"] == "unverified" for x in policy))
        self.assertTrue(all(x["owner_policy"] == "required-if-reviewed" for x in policy if x["raid"] == "karazhan"))

    def test_restored_owner_snapshot(self):
        rows = {eid: pair for roster in RESTORED_SNAPSHOT.values()
                for eid, pair in roster.items()}
        mapping = {eid: pair[0] for eid, pair in rows.items()}
        credits = {eid: pair[1] for eid, pair in rows.items()}
        self.assertEqual(len(rows), 16)
        self.assertEqual(rows[1009], ((533, 2, 8), (1, 59450)))
        self.assertEqual(rows[895], ((249, 2, 0), (0, 301000)))
        self.assertEqual(rows[1015], ((533, 2, 14), (0, 351019)))
        report = inspect_restored_snapshot(mapping, credits)
        self.assertEqual([x["matching_count"] for x in report], [1, 15])
        self.assertTrue(all(x["status"] == "matches supplied numeric snapshot" for x in report))
        del credits[1001]
        mapping[1009] = (533, 0, 8)
        mapping[1016] = (533, 2, 15)  # detect extra even without credit
        report = inspect_restored_snapshot(mapping, credits)[1]
        self.assertEqual(report["matching_count"], 13)
        self.assertEqual(report["missing_scope_ids"], [1009])
        self.assertEqual(report["extra_scope_ids"], [1016])
        self.assertEqual([x["id"] for x in report["changed"]], [1001, 1009])
        self.assertEqual(report["status"], "review required")

    def test_pinned_source_candidates(self):
        records = parse_candidates((ROOT / "raid-catalogue-source-candidates.tsv").read_bytes())
        self.assertEqual(len(records), 223)
        self.assertEqual(records[671], ("molten-core", 8, 0, 12018, 0))
        self.assertEqual(records[788], ("zulgurub", 9, 0, 15083, 0))
        self.assertEqual(records[710], ("temple-of-ahnqiraj", 1, 0, 15544, 0))
        self.assertEqual(records[692], ("naxxramas-wotlk", 12, 1, 59450, 0))
        self.assertEqual(records[706], ("naxxramas-wotlk", 14, 0, 15990, 227))
        self.assertEqual(records[708], ("onyxia-wotlk", 0, 0, 10184, 257))
        self.assertEqual(records[655], ("karazhan", 3, 0, 16812, 0))
        self.assertEqual(records[660], ("karazhan", 8, 0, 22520, 0))
        self.assertEqual(records[608], ("black-temple", 7, 0, 23426, 0))
        self.assertEqual(records[728], ("sunwell-plateau", 4, 0, 25840, 0))
        self.assertEqual(records[637], ("trial-of-the-crusader", 2, 1, 68184, 0))
        self.assertEqual(records[738], ("obsidian-sanctum", 3, 0, 30451, 0))
        self.assertEqual(records[751], ("ulduar", 7, 1, 64899, 0))
        self.assertEqual(records[854], ("icecrown-citadel", 10, 1, 72706, 0))
        self.assertEqual(records[887], ("ruby-sanctum", 6, 0, 39863, 293))


if __name__ == "__main__":
    unittest.main()
