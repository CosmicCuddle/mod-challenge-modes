"""Proposed Unbroken Soul display rows only; not approved allocations.

No game file mutation, grants, or mechanic implementation.
"""
from tarnished_soul_draft import DRAFT_WORDS
from stage_spell_dbc import FIELDS

PROPOSALS = {
    60: (90071, 3273, 5, 2, 1),
    70: (90072, 3274, 10, 4, 2),
    80: (90073, 3275, 15, 6, 3),
}


def proposed_record(level):
    if type(level) is not int or level not in PROPOSALS:
        raise ValueError("unreviewed tier")
    eid, icon, durability, repair, reputation = PROPOSALS[level]
    # Same explicit inert self aura field conventions as the reviewed draft,
    # except no forced-negative attribute. Native positivity and no-proc
    # behavior still need verification. No spell cloned from game data.
    fields = dict(DRAFT_WORDS)
    fields.update({0: eid, 4: 0x80000000, 133: icon})
    words = [0] * FIELDS
    for index, value in fields.items():
        words[index] = value
    rank = f"Level {level}"
    tip = (f"Permanent Hardcore milestone earned at level {level}. "
           f"Eligible ordinary percentage durability loss reduced by {durability}%. "
           f"Eligible personal repair costs reduced by {repair}%. "
           f"Eligible positive primary reputation gains increased by {reputation}%. "
           "Only your highest earned tier applies. Benefits remain after Hardcore failure.")
    return words, {136: "Unbroken Soul", 137: "Unbroken Soul",
                   153: rank, 154: rank, 170: tip, 171: tip, 187: tip, 188: tip}
