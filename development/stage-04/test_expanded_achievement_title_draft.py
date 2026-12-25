import copy
import unittest
from expanded_achievement_title_draft import expanded_records, load_expanded_records, load_non_hardcore
from hardcore_achievement_title_draft import load_proposal, draft_records
from stage_achievement_title_dbc import append_review, digest, split, reconstruct_original
from generate_tarnished_loader_fixture import dbc

class ExpandedDraftTests(unittest.TestCase):
    def test_preserve_hardcore_and_append_only_52(self):
        base = draft_records(load_proposal(), 161)
        rows = load_expanded_records(161)
        self.assertEqual(rows["Achievement.dbc"][:28], base["Achievement.dbc"])
        self.assertEqual(rows["CharTitles.dbc"], base["CharTitles.dbc"])
        self.assertEqual(len(rows["Achievement.dbc"]), 52)
        self.assertEqual([w[0] for w, _ in rows["Achievement.dbc"][28:]], list(range(6340, 6364)))
        for i, (words, texts) in enumerate(rows["Achievement.dbc"][28:]):
            self.assertEqual((words[1], words[2], words[3], words[38], words[39], words[41], words[60], words[61]), (0xffffffff, 0xffffffff, 0, 81, 0, 0, 0, 0))
            self.assertEqual(words[40], 189+i)
            self.assertEqual(set(texts), {4, 21})
            self.assertTrue(texts[21].startswith(f"Naturally reach level {60+10*(i%3)} with progression permission while "))
            if 9 <= i < 12: self.assertIn("50% or less", texts[21])
            if 12 <= i < 15: self.assertIn("25% or less", texts[21])
            if 21 <= i < 24:
                for required in ("riding 2.5x", "mounts 2.5x", "class training 3x", "profession training 2x", "vendors 1.5x", "flights 2x", "repairs 2x"):
                    self.assertIn(required, texts[21])
            self.assertTrue(all(not words[k] for k in range(43,59)))
        existing = [0]*62
        existing[0] = 17
        original = dbc([existing], 62, b"\0")
        candidate, manifest = append_review("Achievement.dbc", original, digest(original), rows["Achievement.dbc"], set(), set())
        self.assertEqual(len(split("Achievement.dbc", candidate)[2]), 53)
        self.assertEqual(reconstruct_original("Achievement.dbc", candidate, manifest), original)
        for entry in range(6340,6364):
            with self.assertRaises(ValueError):
                append_review("Achievement.dbc", original, digest(original), rows["Achievement.dbc"], {entry}, set())

    def test_invalid_catalogue_and_order_refused(self):
        for change in (
            lambda p: p.update(status="reserved"),
            lambda p: p["achievements"].pop(),
            lambda p: p["achievements"][0].update(id=6300),
            lambda p: p["achievements"][0].update(level=70),
            lambda p: p["achievements"][0].update(name="Wrong"),
            lambda p: p["achievements"][0].update(mode="hardcore"),
            lambda p: p["achievements"][0].update(icon=0),
            lambda p: p["achievements"][0].update(texture=""),
        ):
            candidate = load_non_hardcore()
            change(candidate)
            with self.assertRaises(ValueError):
                expanded_records(load_proposal(), candidate, 161)
        with self.assertRaises(ValueError):
            load_expanded_records(0xffffffff-28)

if __name__ == "__main__":
    unittest.main()
