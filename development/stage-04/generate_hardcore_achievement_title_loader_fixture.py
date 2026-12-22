"""Synthetic draft achievement/title DBC fixtures only.

No owner file access, allocation, installation or database writes.
"""
import struct
import sys
from pathlib import Path
from hardcore_achievement_title_draft import draft_records, load_proposal
from generate_tarnished_loader_fixture import dbc

def encode(rows, fields):
    strings=bytearray(b"\0")
    raw=[]
    for words, texts in rows:
        row=list(words)
        for field,text in texts.items():
            assert row[field]==0 and "\0" not in text
            row[field]=len(strings)
            strings.extend(text.encode("utf-8")+b"\0")
        raw.append(row)
    return dbc(raw,fields,bytes(strings))

def generate(folder):
    folder.mkdir(exist_ok=False)
    rows=draft_records(load_proposal(),161)
    for name,fields in (("Achievement.dbc",62),("CharTitles.dbc",37)):
        existing=[0]*fields
        existing[0]=17
        if fields==37: existing[36]=42
        data=encode([(existing,{})]+rows[name],fields)
        (folder/name).write_bytes(data)
        cases=(
            (("missing",0,19),("duplicate",0,6301),("points",39,10),
             ("parent",3,11),("shared",61,11),("flags",41,1),
             ("category",38,1),("name",4,0),("reward",43,1),
             ("map",2,409),("count",60,1))
            if fields==62 else
            (("missing",0,19),("duplicate",0,179),("bit",36,144),
             ("existing-bit",36,42),("condition",1,1),("male",2,0),
             ("female",19,0))
        )
        for label,field,value in cases:
            altered=bytearray(data)
            struct.pack_into("<I",altered,20+fields*4+field*4,value)
            (folder/f"bad-{label}.{name}").write_bytes(altered)

if __name__=="__main__":
    if len(sys.argv)!=2: raise SystemExit("expected new synthetic fixture directory")
    generate(Path(sys.argv[1]))
