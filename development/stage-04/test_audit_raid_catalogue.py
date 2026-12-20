import struct
import unittest
from audit_raid_catalogue import (audit, parse_dbc, parse_overlay, parse_credits,
                                  parse_candidates, ROOT)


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

    def test_pinned_source_candidates(self):
        records = parse_candidates((ROOT / "raid-catalogue-source-candidates.tsv").read_bytes())
        self.assertEqual(len(records), 43)
        self.assertEqual(records[671], ("molten-core", 8, 0, 12018, 0))
        self.assertEqual(records[788], ("zulgurub", 9, 0, 15083, 0))
        self.assertEqual(records[710], ("temple-of-ahnqiraj", 1, 0, 15544, 0))


if __name__ == "__main__":
    unittest.main()
