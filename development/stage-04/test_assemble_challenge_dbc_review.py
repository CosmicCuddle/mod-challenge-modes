import struct
import unittest
from assemble_challenge_dbc_review import compose_review, REQUIRED
from stage_spell_dbc import digest, split_spell
from stage_achievement_title_dbc import split
from generate_tarnished_loader_fixture import dbc
from hardcore_achievement_title_draft import load_proposal
from expanded_achievement_title_draft import load_non_hardcore

def fixture():
    p = load_proposal()
    ach = {}
    for e in p["raids"]:
        row = [0]*62
        row[0], row[42] = e["iconSourceAchievement"], e["icon"]
        ach[row[0]] = row
    paths = {e["icon"]: r"Interface\Icons\Synthetic" for e in p["levels"]+p["raids"]}
    paths[3139] = r"Interface\Icons\SyntheticSoul"
    for e in load_non_hardcore()["achievements"]:
        paths[e["icon"]] = e["texture"]
    strings = bytearray(b"\0")
    icon_rows = []
    for i,path in sorted(paths.items()):
        icon_rows.append([i,len(strings)])
        strings.extend(path.encode()+b"\0")
    title = [0]*37
    title[0],title[36] = 17,42
    spell = [0]*234
    spell[0] = 17
    criterion = [0]*31
    criterion[0],criterion[1] = 6300,next(iter(ach))
    return {
        "Spell.dbc":dbc([spell],234),
        "Achievement.dbc":dbc(list(ach.values()),62),
        "CharTitles.dbc":dbc([title],37),
        "Achievement_Criteria.dbc":dbc([criterion],31),
        "SpellIcon.dbc":dbc(icon_rows,2,bytes(strings)),
    }

def compose(originals, **overrides):
    args = dict(occupied_spell_ids=set(), occupied_achievement_ids=set(),
                occupied_title_ids=set(), occupied_title_bits=set())
    args.update(overrides)
    return compose_review(originals,{k:digest(v) for k,v in originals.items()},**args)

class ConsolidationTests(unittest.TestCase):
    def test_all_three_files(self):
        originals = fixture()
        candidates, manifest, text = compose(originals)
        self.assertEqual(set(candidates), {"Spell.dbc","Achievement.dbc","CharTitles.dbc"})
        self.assertEqual(set(manifest["original_sha256"]),set(REQUIRED))
        self.assertEqual(sum(manifest["added_records"].values()),59)
        self.assertEqual(split_spell(candidates["Spell.dbc"])[0],5)
        self.assertEqual(len(split("Achievement.dbc",candidates["Achievement.dbc"])[2]),
                         len(split("Achievement.dbc",originals["Achievement.dbc"])[2])+52)
        self.assertEqual(len(split("CharTitles.dbc",candidates["CharTitles.dbc"])[2]),4)
        self.assertEqual(text.count("Before: ABSENT"),59)
        self.assertEqual(text.count("  Field "),4*234+52*62+3*37)
        self.assertEqual(text.count("Raw row hex:"),59)
        for name in candidates:
            self.assertEqual(manifest["candidate_sha256"][name],digest(candidates[name]))

    def test_missing_or_stale_baseline_refused(self):
        originals = fixture()
        hashes = {k:digest(v) for k,v in originals.items()}
        hashes["Spell.dbc"]="0"*64
        with self.assertRaises(ValueError):
            compose_review(originals,hashes,occupied_spell_ids=set(),occupied_achievement_ids=set(),
                           occupied_title_ids=set(),occupied_title_bits=set())
        del originals["Spell.dbc"]
        with self.assertRaises(ValueError):
            compose(originals)

    def test_collision_refused_in_each_namespace(self):
        for args in (dict(occupied_spell_ids={90073}),dict(occupied_achievement_ids={6340}),
                     dict(occupied_title_ids={180}),dict(occupied_title_bits={145})):
            with self.assertRaises(ValueError):
                compose(fixture(),**args)
        originals = fixture()
        raw = bytearray(originals["Achievement_Criteria.dbc"])
        struct.pack_into("<I",raw,20+4,6340)
        originals["Achievement_Criteria.dbc"]=bytes(raw)
        with self.assertRaises(ValueError):
            compose(originals)
