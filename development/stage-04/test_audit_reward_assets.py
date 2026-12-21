import struct
import tempfile
import unittest
from pathlib import Path
from audit_reward_assets import inspect, inventory, LAYOUTS


def dbc(name, rows):
    fields=LAYOUTS[name]
    data=b"".join(struct.pack("<"+"I"*fields,*row) for row in rows)
    return struct.pack("<4s4I",b"WDBC",len(rows),fields,fields*4,1)+data+b"\0"


def row(name, eid, bit=0):
    values=[eid]+[0]*(LAYOUTS[name]-1)
    if name=="CharTitles.dbc":
        values[36]=bit
    return values


class AssetTests(unittest.TestCase):
    def test_all_layouts(self):
        for name in LAYOUTS:
            data=dbc(name,[row(name,10),row(name,20)])
            result=inspect(data,name)
            self.assertEqual(result["occupied_ids"],[10,20])
            self.assertEqual(result["records"],2)
            self.assertEqual(len(result["sha256"]),64)

    def test_id_and_title_bit_collisions(self):
        name="CharTitles.dbc"
        result=inspect(dbc(name,[row(name,1,5),row(name,2,5),row(name,1,8),row(name,0,0)]),name)
        self.assertEqual(result["duplicate_ids"],[1])
        self.assertEqual(result["duplicate_title_bits"],[5])
        self.assertEqual(result["zero_id_records"],1)

    def test_invalid_layout_and_truncation(self):
        name="Spell.dbc"
        data=dbc(name,[row(name,1)])
        for bad in [b"",data[:-1],data+b"x",b"WDB2"+data[4:],dbc("SpellDuration.dbc",[row("SpellDuration.dbc",1)])]:
            with self.assertRaises(ValueError):
                inspect(bad,name)

    def test_complete_copy_required(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            with self.assertRaises(ValueError):
                inventory(root)
            for name in LAYOUTS:
                (root/name).write_bytes(dbc(name,[row(name,1)]))
            self.assertEqual(set(inventory(root)),set(LAYOUTS))
            (root/"Spell.dbc").unlink()
            (root/"Spell.dbc").symlink_to(root/"SpellDuration.dbc")
            with self.assertRaises(ValueError):
                inventory(root)


if __name__=="__main__":
    unittest.main()
