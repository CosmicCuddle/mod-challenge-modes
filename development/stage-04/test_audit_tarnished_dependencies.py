import struct
import tempfile
import unittest
from pathlib import Path
from audit_tarnished_dependencies import inspect


def dbc(rows, fields):
    return struct.pack("<4s4I", b"WDBC", len(rows), fields, fields*4, 1) + b"".join(rows) + b"\0"


class TarnishedDependenciesTests(unittest.TestCase):
    def test_exact_dependencies_and_drift(self):
        with tempfile.TemporaryDirectory() as root:
            cast, ranges = Path(root)/"SpellCastTimes.dbc", Path(root)/"SpellRange.dbc"
            cast.write_bytes(dbc([struct.pack("<4I",1,0,0,0)],4))
            row = struct.pack("<I4fI",1,0,0,0,0,0)+bytes(34*4)
            ranges.write_bytes(dbc([row],40))
            self.assertEqual(inspect(cast,ranges)["status"],"candidate static dependencies match")
            cast.write_bytes(dbc([struct.pack("<4I",1,1500,0,0)],4))
            self.assertEqual(inspect(cast,ranges)["status"],"review required")
            cast.write_bytes(dbc([struct.pack("<4I",1,0,0,0)],4))
            ranges.write_bytes(dbc([struct.pack("<I4fI",1,0,0,5,5,0)+bytes(34*4)],40))
            self.assertEqual(inspect(cast,ranges)["status"],"review required")

    def test_missing_duplicate_and_truncated_refused(self):
        with tempfile.TemporaryDirectory() as root:
            cast, ranges = Path(root)/"SpellCastTimes.dbc", Path(root)/"SpellRange.dbc"
            row = struct.pack("<I4fI",1,0,0,0,0,0)+bytes(34*4)
            ranges.write_bytes(dbc([row],40))
            good=struct.pack("<4I",1,0,0,0)
            for bad in (dbc([struct.pack("<4I",2,0,0,0)],4), dbc([good,good],4), dbc([good],4)[:-1]):
                cast.write_bytes(bad)
                with self.assertRaises(ValueError):
                    inspect(cast,ranges)
            cast.write_bytes(dbc([good],4))
            ranges.write_bytes(dbc([struct.pack("<I4fI",1,float("nan"),0,0,0,0)+bytes(34*4)],40))
            with self.assertRaises(ValueError):
                inspect(cast,ranges)


if __name__ == "__main__":
    unittest.main()
