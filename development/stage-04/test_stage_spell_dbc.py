import json
import struct
import tempfile
import unittest
from pathlib import Path
from stage_spell_dbc import append_spell, stage_spell, verify_rollback, split_spell, digest, FIELDS, WIDTH


class SpellStagingTests(unittest.TestCase):
    def setUp(self):
        words=[0]*FIELDS
        words[0]=17
        words[136]=1
        strings=b"\0Existing spell\0"
        self.original=struct.pack("<4s4I",b"WDBC",1,FIELDS,WIDTH,len(strings))+struct.pack("<234I",*words)+strings
        self.sha=digest(self.original)
        self.words=[0]*FIELDS
        self.words[0]=999
        self.text={136:"Fixture only",187:"No real spell"}
        self.sql={19,20}

    def test_append_keeps_every_existing_byte(self):
        candidate,m=append_spell(self.original,self.sha,self.words,self.text,self.sql)
        _,records,strings,ids=split_spell(candidate)
        _,old,oldstrings,_=split_spell(self.original)
        self.assertEqual(records[:WIDTH],old)
        self.assertTrue(strings.startswith(oldstrings))
        self.assertEqual(ids,{17,999})
        self.assertEqual(m["preimage"],"absent")
        self.assertEqual(verify_rollback(self.original,candidate,m),self.original)
        for i,text in self.text.items():
            pos=struct.unpack_from("<I",records,WIDTH+i*4)[0]
            self.assertEqual(strings[pos:].split(b"\0",1)[0],text.encode())

    def test_collision_and_changed_source(self):
        for eid in (0,17,19):
            words=self.words.copy()
            words[0]=eid
            with self.assertRaises(ValueError):
                append_spell(self.original,self.sha,words,self.text,self.sql)
        with self.assertRaises(ValueError):
            append_spell(self.original,"0"*64,self.words,self.text,self.sql)

    def test_bad_string_and_record_inputs(self):
        for text in ({136:""},{1:"invalid",136:"good"},{136:"a\0b"}):
            with self.assertRaises(ValueError):
                append_spell(self.original,self.sha,self.words,text,self.sql)
        words=self.words.copy()
        words[136]=1
        with self.assertRaises(ValueError):
            append_spell(self.original,self.sha,words,self.text,self.sql)
        with self.assertRaises(ValueError):
            append_spell(self.original,self.sha,self.words[:-1],self.text,self.sql)

    def test_backup_no_overwrite_and_rollback_drift(self):
        with tempfile.TemporaryDirectory() as root:
            folder=Path(root)/"private"
            manifest=stage_spell(self.original,self.sha,self.words,self.text,self.sql,folder)
            backup=(folder/"original.Spell.dbc").read_bytes()
            candidate=(folder/"candidate.Spell.dbc").read_bytes()
            self.assertEqual(json.loads((folder/"manifest.json").read_text()),manifest)
            self.assertEqual(backup,self.original)
            self.assertEqual(verify_rollback(backup,candidate,manifest),self.original)
            with self.assertRaises(FileExistsError):
                stage_spell(self.original,self.sha,self.words,self.text,self.sql,folder)
            for a,b in ((backup+b"x",candidate),(backup,candidate+b"x")):
                with self.assertRaises(ValueError):
                    verify_rollback(a,b,manifest)


if __name__=="__main__":
    unittest.main()
