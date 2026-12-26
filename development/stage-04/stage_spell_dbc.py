"""Isolated, append-only Spell.dbc staging primitives; no install or ID allocator.

Caller supplies a separately reviewed record, expected source SHA256 and
complete occupied SQL IDs. These are data checks, not authorization.
"""
import hashlib
import struct
from pathlib import Path
import json

FIELDS = 234
WIDTH = FIELDS * 4
LIMIT = 128 * 1024 * 1024
STRING_FIELDS = frozenset(i for start in (136,153,170,187)
                          for i in range(start,start+16))


def digest(data):
    return hashlib.sha256(data).hexdigest()


def split_spell(data):
    if not 20 <= len(data) <= LIMIT:
        raise ValueError("size")
    magic,n,f,w,s = struct.unpack_from("<4s4I",data)
    if magic != b"WDBC" or f != FIELDS or w != WIDTH or not n or not s or 20+n*w+s != len(data):
        raise ValueError("layout")
    records=data[20:20+n*w]
    strings=data[20+n*w:]
    if strings[0]!=0 or strings[-1]!=0:
        raise ValueError("string block")
    ids=set()
    for pos in range(0,len(records),WIDTH):
        eid=struct.unpack_from("<I",records,pos)[0]
        if not eid or eid in ids:
            raise ValueError("duplicate or zero id")
        ids.add(eid)
    return n,records,strings,ids


def append_spell(original, source_sha, words, localized_text, sql_ids):
    if digest(original)!=source_sha:
        raise ValueError("source hash changed")
    n,records,strings,ids=split_spell(original)
    if len(words)!=FIELDS or any(type(v)!=int or not 0<=v<=0xffffffff for v in words):
        raise ValueError("record words")
    if not isinstance(sql_ids,(set,frozenset)) or any(type(v)!=int or not 0<v<=0xffffffff for v in sql_ids):
        raise ValueError("SQL occupancy set")
    eid=words[0]
    if not eid or eid in ids or eid in sql_ids:
        raise ValueError("occupied ID")
    if any(words[i] for i in STRING_FIELDS):
        raise ValueError("raw string offsets prohibited for new row")
    if not localized_text.get(136):
        raise ValueError("enUS name required")
    row=list(words)
    newstrings=bytearray(strings)
    for index,value in sorted(localized_text.items()):
        if type(index)!=int or index not in STRING_FIELDS or not isinstance(value,str) or not value or "\0" in value:
            raise ValueError("string field")
        encoded=value.encode("utf-8")
        if len(encoded)>4096:
            raise ValueError("string too long")
        row[index]=len(newstrings)
        newstrings.extend(encoded+b"\0")
    added=struct.pack("<234I",*row)
    result=struct.pack("<4s4I",b"WDBC",n+1,FIELDS,WIDTH,len(newstrings))+records+added+newstrings
    n2,records2,strings2,ids2=split_spell(result)
    if n2!=n+1 or records2!=records+added or not strings2.startswith(strings) or ids2!=ids|{eid}:
        raise ValueError("unrelated record mutation")
    return result,{"status":"isolated-review-only","source_sha256":source_sha,
        "output_sha256":digest(result),"added_id":eid,"preimage":"absent",
        "original_records":n,"new_records":n2,"new_row_hex":added.hex(),
        "new_strings":{str(i):v for i,v in localized_text.items()},
        "sql_occupied_count":len(sql_ids),
        "sql_occupancy_sha256":digest(json.dumps(sorted(sql_ids),separators=(",",":")).encode())}


def stage_spell(original, source_sha, words, localized_text, sql_ids, output_dir):
    """New private output folder only, backup before derived file. No overwrite."""
    result,manifest=append_spell(original,source_sha,words,localized_text,sql_ids)
    folder=Path(output_dir)
    folder.mkdir(mode=0o700,exist_ok=False)
    for name,data in [("original.Spell.dbc",original),("candidate.Spell.dbc",result),
                      ("manifest.json",(json.dumps(manifest,indent=2,sort_keys=True)+"\n").encode())]:
        with (folder/name).open("xb") as stream:
            stream.write(data)
    if (folder/"original.Spell.dbc").read_bytes()!=original or (folder/"candidate.Spell.dbc").read_bytes()!=result:
        raise ValueError("staged verification")
    return manifest


def verify_rollback(original_backup, candidate, manifest):
    """Return exact original bytes only if both expected images still match."""
    if digest(original_backup)!=manifest["source_sha256"] or digest(candidate)!=manifest["output_sha256"]:
        raise ValueError("rollback refused: changed image")
    split_spell(original_backup)
    split_spell(candidate)
    return original_backup
