import copy
import struct
import unittest
from stage_achievement_title_dbc import append_review, digest, split, reconstruct_original, text_register
from hardcore_achievement_title_draft import draft_records, load_proposal
from generate_tarnished_loader_fixture import dbc

class AppendTests(unittest.TestCase):
    def setUp(self):
        self.rows=draft_records(load_proposal(),161)
        self.original={}
        for name,f,s in (("Achievement.dbc",62,4),("CharTitles.dbc",37,2)):
            row=[0]*f
            row[0]=17
            row[s]=1
            if f==37: row[36]=42
            self.original[name]=dbc([row],f,b"\0Original record\0")

    def append(self,name,base=None,rows=None,ids=None,bits=None,sha=None):
        base=self.original[name] if base is None else base
        return append_review(name,base,digest(base) if sha is None else sha,
             self.rows[name] if rows is None else rows,
             set() if ids is None else ids,set() if bits is None else bits)

    def test_full_append_and_rollback(self):
        manifests=[]
        for name,count in (("Achievement.dbc",28),("CharTitles.dbc",3)):
            original=self.original[name]
            output,m=self.append(name)
            a,s,_,ids,bits=split(name,original)
            aa,ss,rr,ii,bb=split(name,output)
            self.assertTrue(aa.startswith(a))
            self.assertTrue(ss.startswith(s))
            self.assertEqual(len(rr),count+1)
            self.assertEqual(len(ii-ids),count)
            self.assertEqual(reconstruct_original(name,output,m),original)
            for row,change in zip(rr[1:],m["changes"]):
                self.assertEqual(list(row),change["words"])
                self.assertEqual(struct.pack("<"+"I"*len(row),*row).hex(),change["raw_hex"])
                for field,text in change["text"].items():
                    offset=row[int(field)]
                    self.assertEqual(ss[offset:ss.index(b"\0",offset)].decode(),text)
            manifests.append(m)
        report=text_register(manifests)
        self.assertEqual(report.count("Before: ABSENT"),31)
        self.assertEqual(report.count("Raw row hex:"),31)
        self.assertEqual(report.count("  Field "),28*62+3*37)
        self.assertIn("ID 6334 — ADDED",report)
        self.assertIn("ID 180 — ADDED",report)
        self.assertIn("Original SHA256:",report)

    def test_collision_and_stale_hash(self):
        for name,eid in (("Achievement.dbc",6300),("CharTitles.dbc",178)):
            with self.subTest(name=name):
                with self.assertRaises(ValueError): self.append(name,ids={eid})
                with self.assertRaises(ValueError): self.append(name,sha="0"*64)
                with self.assertRaises(ValueError): self.append(name,rows=self.rows[name]+self.rows[name][:1])
                output,_=self.append(name)
                with self.assertRaises(ValueError): self.append(name,base=output)
        with self.assertRaises(ValueError): self.append("CharTitles.dbc",bits={143})
        for k in (3,61):
            raw=bytearray(self.original["Achievement.dbc"])
            struct.pack_into("<I",raw,20+k*4,6310)
            with self.assertRaises(ValueError): self.append("Achievement.dbc",base=bytes(raw))
        raw=bytearray(self.original["CharTitles.dbc"])
        struct.pack_into("<I",raw,20+36*4,143)
        with self.assertRaises(ValueError): self.append("CharTitles.dbc",base=bytes(raw))

    def test_invalid_original(self):
        for name,k in (("Achievement.dbc",4),("CharTitles.dbc",2)):
            base=self.original[name]
            for raw in (base[:-1],b"XXXX"+base[4:]):
                with self.assertRaises(ValueError): self.append(name,base=raw)
            raw=bytearray(base)
            struct.pack_into("<I",raw,20+k*4,0xffffffff)
            with self.assertRaises(ValueError): self.append(name,base=bytes(raw))

    def test_invalid_additions(self):
        name="Achievement.dbc"
        for field,value in ((0,0),(4,1),(39,10),(3,17),(61,17),(41,1),(60,1),(38,2)):
            rows=copy.deepcopy(self.rows[name]); rows[0][0][field]=value
            with self.assertRaises(ValueError): self.append(name,rows=rows)
        for field,value in ((4,""),(4,"bad\0text"),(43,"title reward"),(0,"wrong field")):
            rows=copy.deepcopy(self.rows[name]); rows[0][1][field]=value
            with self.assertRaises(ValueError): self.append(name,rows=rows)
        name="CharTitles.dbc"
        for field,value in ((36,192),(36,42),(1,1)):
            rows=copy.deepcopy(self.rows[name]); rows[0][0][field]=value
            with self.assertRaises(ValueError): self.append(name,rows=rows)
        rows=copy.deepcopy(self.rows[name]); rows[0][1][2]="%s %d"
        with self.assertRaises(ValueError): self.append(name,rows=rows)

    def test_rollback_refuses_changed_images(self):
        for name in self.original:
            output,m=self.append(name)
            with self.assertRaises(ValueError): reconstruct_original(name,output[:-1],m)
            bad=dict(m,original_rows=2)
            with self.assertRaises(ValueError): reconstruct_original(name,output,bad)
            bad=dict(m,source_sha256="0"*64)
            with self.assertRaises(ValueError): reconstruct_original(name,output,bad)

if __name__=="__main__":
    unittest.main()
