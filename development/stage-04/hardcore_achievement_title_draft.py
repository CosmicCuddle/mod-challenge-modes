"""Draft-only Hardcore achievement/title row recipes; never write a DBC.

No allocation, installation, SQL import, criteria or reward authority.
The supplied proposal remains unreserved pending owner approval.
"""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent

def load_proposal():
    return json.loads((ROOT / "hardcore-achievement-catalogue-proposal.json").read_text())

def achievement_row(entry, order, *, raid, category, points):
    # Exact pinned 3.3.5a AchievementEntry raw field positions. No automatic
    # reach-level/raid criteria, parent, shared criteria or native title reward.
    if type(order) is not int or not 0 <= order <= 0xffffffff:
        raise ValueError("invalid order")
    if category != 81 or points != 0:
        raise ValueError("unreviewed draft category or points")
    words = [0] * 62
    for i, v in {0:entry["id"], 1:0xffffffff, 2:entry["map"] if raid else 0xffffffff,
                 20:16712190, 37:16712190, 38:category, 39:points, 40:order,
                 41:0, 42:entry["icon"], 59:16712190}.items():
        if type(v) is not int or not 0 <= v <= 0xffffffff:
            raise ValueError("invalid raw word")
        words[i] = v
    if raid:
        desc = ("Personally complete all required encounters in " + entry["name"].removeprefix("Hardcore: ") +
                " within one raid lockout while eligible for Hardcore.")
    else:
        desc = f"Reach level {entry['level']} while eligible for Hardcore."
    # Only English locale index 0; no invented locale translations.
    return words, {4:entry["name"], 21:desc}

def title_row(entry):
    words = [0] * 37
    eid, bit, name = entry["titleId"], entry["titleBit"], entry["title"]
    if type(eid) is not int or not 0 < eid <= 0xffffffff or type(bit) is not int or not 0 < bit < 192:
        raise ValueError("invalid title identity")
    if not isinstance(name,str) or name.count("%s") != 1 or name.replace("%s","").find("%") != -1:
        raise ValueError("invalid title format")
    words[0],words[18],words[35],words[36] = eid,16712190,16712190,bit
    return words,{2:name,19:name}

def validate_proposal(proposal):
    if proposal["status"] != "proposed-not-reserved":
        raise ValueError("not a draft")
    levels, raids = proposal["levels"],proposal["raids"]
    if [e["level"] for e in levels] != [60,70,80] or len(raids) != 25:
        raise ValueError("draft roster")
    ids = [e["id"] for e in levels+raids]
    if len(set(ids)) != len(ids) or any(type(i) is not int or not 0<i<=65535 for i in ids):
        raise ValueError("achievement identity")
    if len({e["key"] for e in raids})!=25 or [sum(e["expansion"]==i for e in raids) for i in range(3)] != [7,9,9]:
        raise ValueError("raid identity")
    for name in ("onyxia","naxxramas"):
        variants = {e["key"]:e for e in raids if e["key"] in (name+"-vanilla",name+"-wotlk")}
        if len(variants)!=2 or variants[name+"-vanilla"]["map"]!=variants[name+"-wotlk"]["map"] or variants[name+"-vanilla"]["expansion"]!=0 or variants[name+"-wotlk"]["expansion"]!=2:
            raise ValueError("restored variant identity")
    if len({e["titleId"] for e in levels})!=3 or len({e["titleBit"] for e in levels})!=3:
        raise ValueError("title collision")
    if proposal["category"]!=81 or proposal["points"]!=0:
        raise ValueError("unreviewed category or points")

def draft_records(proposal, first_order):
    validate_proposal(proposal)
    levels,raids=proposal["levels"],proposal["raids"]
    if type(first_order) is not int or not 0 <= first_order <= 0xffffffff-(len(levels)+len(raids)-1):
        raise ValueError("invalid first order")
    return {
        "Achievement.dbc":[achievement_row(e,first_order+i,raid=i>=len(levels),category=proposal["category"],points=proposal["points"])
                           for i,e in enumerate(levels+raids)],
        "CharTitles.dbc":[title_row(e) for e in levels],
    }
