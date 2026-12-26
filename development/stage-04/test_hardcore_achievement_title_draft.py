import copy
import unittest
from hardcore_achievement_title_draft import load_proposal,draft_records

class DraftTests(unittest.TestCase):
    def test_all_recipes(self):
        p=load_proposal()
        rows=draft_records(p,161)
        self.assertEqual(len(rows["Achievement.dbc"]),28)
        self.assertEqual(len(rows["CharTitles.dbc"]),3)
        for i,(words,strings) in enumerate(rows["Achievement.dbc"]):
            self.assertEqual(len(words),62)
            self.assertEqual((words[3],words[38],words[39],words[41],words[60],words[61]),(0,81,0,0,0,0))
            self.assertEqual(words[40],161+i)
            self.assertEqual(set(strings),{4,21})
            self.assertTrue(all(not words[k] for k in list(range(4,20))+list(range(21,37))+list(range(43,59))))
        for i,(words,strings) in enumerate(rows["CharTitles.dbc"]):
            self.assertEqual(len(words),37)
            self.assertEqual((words[0],words[1],words[36]),(178+i,0,143+i))
            self.assertEqual(strings[2],strings[19])
            self.assertEqual(set(strings),{2,19})
    def test_refuse_collisions_and_unreviewed_changes(self):
        for change in (lambda p:p["raids"][0].update(id=6300),
                       lambda p:p["raids"][0].update(id=65536),
                       lambda p:p["raids"][0].update(key=p["raids"][1]["key"]),
                       lambda p:p["raids"][5].update(expansion=2),
                       lambda p:p["levels"][1].update(titleBit=143),
                       lambda p:p["levels"][1].update(titleBit=192),
                       lambda p:p["levels"][1].update(title="%s %d"),
                       lambda p:p.update(points=10),
                       lambda p:p.update(category=42),
                       lambda p:p.update(status="approved")):
            p=load_proposal()
            change(p)
            with self.assertRaises(ValueError):
                draft_records(p,161)
    def test_bad_order(self):
        for n in [-1,0xffffffff,True]:
            with self.assertRaises(ValueError):
                draft_records(load_proposal(),n)

if __name__=="__main__":
    unittest.main()
