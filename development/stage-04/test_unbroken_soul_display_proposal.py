import unittest
from unbroken_soul_display_proposal import proposed_record, PROPOSALS
from tarnished_soul_draft import DRAFT_WORDS
from stage_spell_dbc import FIELDS


class UnbrokenDisplayProposalTests(unittest.TestCase):
    def test_three_distinct_inert_rows(self):
        for level, (eid, icon, d, repair, rep) in PROPOSALS.items():
            row, strings = proposed_record(level)
            self.assertEqual(len(row), FIELDS)
            self.assertEqual((row[0], row[133]), (eid, icon))
            expected = dict(DRAFT_WORDS)
            expected.update({0: eid, 4: 0x80000000, 133: icon})
            self.assertEqual({i: v for i, v in enumerate(row) if v}, expected)
            self.assertEqual(strings[136], "Unbroken Soul")
            self.assertEqual(strings[153], f"Level {level}")
            self.assertIn(f"reduced by {d}%", strings[187])
            self.assertIn(f"reduced by {repair}%", strings[187])
            self.assertIn(f"increased by {rep}%", strings[187])
            self.assertIn("highest earned tier", strings[187])
            self.assertIn("remain after Hardcore failure", strings[187])
            for field in (170, 171, 187, 188):
                self.assertEqual(strings[field], strings[187])
                self.assertIn("distinct qualifying Hardcore raid full clear", strings[field])
                self.assertIn("0.2 percentage points", strings[field])
                self.assertIn("up to 5 additional percentage points", strings[field])
                self.assertIn("Repeated clears do not add more", strings[field])
                self.assertIn("no further Hardcore benefits accrue", strings[field])
        self.assertEqual(len({p[0] for p in PROPOSALS.values()}), 3)

    def test_unreviewed_tier_refused(self):
        for level in (0, 59, 61, 69, 79, 81, "60", 60.0, True, None):
            with self.assertRaises(ValueError):
                proposed_record(level)
