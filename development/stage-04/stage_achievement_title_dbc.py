"""Offline review-only append primitives for Achievement.dbc and CharTitles.dbc.

Never installs files, allocates IDs, queries SQL or authorizes rewards.
All occupancy sets are externally reviewed evidence, not proof of approval.
"""
import hashlib
import json
import struct

LIMIT=128*1024*1024
LAYOUTS={
    "Achievement.dbc":(62,frozenset(i for start in (4,21,43) for i in range(start,start+16))),
    "CharTitles.dbc":(37,frozenset(i for start in (2,19) for i in range(start,start+16))),
}

def digest(data):
    return hashlib.sha256(data).hexdigest()

def split(name,data):
    fields,localized=LAYOUTS[name]
    if not isinstance(data,bytes) or not 20<=len(data)<=LIMIT:
        raise ValueError("size or type")
    magic,n,f,w,s=struct.unpack_from("<4s4I",data)
    if magic!=b"WDBC" or f!=fields or w!=4*fields or not n or not s or 20+n*w+s!=len(data):
        raise ValueError("layout")
    records=data[20:20+n*w]
    strings=data[20+n*w:]
    if strings[0]!=0 or strings[-1]!=0:
        raise ValueError("string block")
    rows=list(struct.iter_unpack("<"+"I"*fields,records))
    ids=set()
    bits=set()
    for row in rows:
        if not row[0] or row[0] in ids:
            raise ValueError("duplicate or zero ID")
        ids.add(row[0])
        if name=="CharTitles.dbc":
            if row[36]>=192 or row[36] in bits:
                raise ValueError("invalid or duplicate original title bit")
            bits.add(row[36])
        for field in localized:
            offset=row[field]
            # Existing suffix offsets are allowed; do not rewrite strings.
            if offset>=s or strings.find(b"\0",offset)<0:
                raise ValueError("invalid original string offset")
    return records,strings,rows,ids,bits

def validate_set(values):
    if not isinstance(values,(set,frozenset)) or any(type(v)!=int or not 0<=v<=0xffffffff for v in values):
        raise ValueError("invalid occupancy evidence")
    return set(values)

def append_review(name,original,expected_hash,additions,occupied_ids,occupied_bits):
    if digest(original)!=expected_hash:
        raise ValueError("source hash changed")
    fields,localized=LAYOUTS[name]
    records,strings,rows,ids,bits=split(name,original)
    external_ids=validate_set(occupied_ids)
    external_bits=validate_set(occupied_bits)
    if name=="Achievement.dbc" and external_bits:
        raise ValueError("wrong occupancy namespace")
    if any(v>=192 for v in external_bits):
        raise ValueError("invalid occupied title bit")
    # Include local achievement references even when no row owns that ID.
    references={row[k] for row in rows for k in (3,61)} if name=="Achievement.dbc" else set()
    used=ids|external_ids|references
    used_bits=bits|external_bits
    if not additions:
        raise ValueError("empty additions")
    appended=bytearray()
    newstrings=bytearray(strings)
    changes=[]
    for words,texts in additions:
        if len(words)!=fields or any(type(v)!=int or not 0<=v<=0xffffffff for v in words):
            raise ValueError("record words")
        eid=words[0]
        if not eid or eid in used:
            raise ValueError("occupied ID or reference")
        used.add(eid)
        if any(words[k] for k in localized):
            raise ValueError("raw offsets forbidden")
        required={4,21} if name=="Achievement.dbc" else {2,19}
        if not isinstance(texts,dict) or not required.issubset(texts):
            raise ValueError("missing text")
        if name=="Achievement.dbc":
            if eid>65535 or words[1]!=0xffffffff or words[38]!=81 or any(words[k] for k in (3,39,41,60,61)) or any(k in texts for k in range(43,59)):
                raise ValueError("non-draft achievement shape")
        else:
            bit=words[36]
            if not 0<bit<192 or bit in used_bits or words[1]:
                raise ValueError("occupied or invalid title bit")
            used_bits.add(bit)
            for field,value in texts.items():
                if not isinstance(value,str) or value.count("%s")!=1 or "%" in value.replace("%s",""):
                    raise ValueError("invalid title format")
        row=list(words)
        for field,value in sorted(texts.items()):
            if type(field)!=int or field not in localized or not isinstance(value,str) or not value or "\0" in value:
                raise ValueError("invalid text")
            encoded=value.encode("utf-8")
            if len(encoded)>4096:
                raise ValueError("text too long")
            row[field]=len(newstrings)
            newstrings.extend(encoded+b"\0")
        raw=struct.pack("<"+"I"*fields,*row)
        appended.extend(raw)
        changes.append({"id":eid,"status":"ADDED","before":"ABSENT","words":row,
                        "text":{str(k):v for k,v in sorted(texts.items())},"raw_hex":raw.hex()})
    result=struct.pack("<4s4I",b"WDBC",len(rows)+len(changes),fields,fields*4,len(newstrings))+records+appended+newstrings
    nr,ns,nrows,nids,nbits=split(name,result)
    if nr!=records+appended or not ns.startswith(strings) or nids!=ids|{e["id"] for e in changes}:
        raise ValueError("unrelated mutation")
    manifest={"file":name,"status":"REVIEW ONLY - NOT INSTALLABLE",
              "source_sha256":expected_hash,"candidate_sha256":digest(result),
              "original_rows":len(rows),"candidate_rows":len(nrows),
              "original_string_bytes":len(strings),"changes":changes,
              "occupancy_sha256":digest(json.dumps({"ids":sorted(external_ids),"bits":sorted(external_bits)},separators=(",",":")).encode())}
    if reconstruct_original(name,result,manifest)!=original:
        raise ValueError("rollback reconstruction mismatch")
    return result,manifest

def reconstruct_original(name,candidate,manifest):
    if manifest["file"]!=name or digest(candidate)!=manifest["candidate_sha256"]:
        raise ValueError("changed candidate")
    fields,_=LAYOUTS[name]
    records,strings,rows,_,_=split(name,candidate)
    n,s=manifest["original_rows"],manifest["original_string_bytes"]
    if not 0<n<=len(rows) or not 0<s<=len(strings):
        raise ValueError("invalid rollback metadata")
    original=struct.pack("<4s4I",b"WDBC",n,fields,fields*4,s)+records[:n*fields*4]+strings[:s]
    if digest(original)!=manifest["source_sha256"]:
        raise ValueError("rollback hash mismatch")
    split(name,original)
    return original

def text_register(manifests):
    lines=["DBC RECORD CHANGES — REVIEW ONLY, NOT INSTALLABLE",
           "All fields use zero-based raw uint32 indices. Added rows have no original record.",
           "Restore the exact original file; never remove a row from a changed candidate blindly."]
    for m in manifests:
        lines.extend(["",m["file"],"Original SHA256: "+m["source_sha256"],
                      "Candidate SHA256: "+m["candidate_sha256"],
                      f"Rows: {m['original_rows']} -> {m['candidate_rows']}"])
        for row in m["changes"]:
            lines.extend(["",f"ID {row['id']} — ADDED","Before: ABSENT","After:"])
            for i,value in enumerate(row["words"]):
                text=row["text"].get(str(i))
                lines.append(f"  Field {i}: {value}"+(" | "+json.dumps(text,ensure_ascii=False) if text is not None else ""))
            lines.append("Raw row hex: "+row["raw_hex"])
    return "\n".join(lines)+"\n"
