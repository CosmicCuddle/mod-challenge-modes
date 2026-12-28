"""Owner-approved isolated Tarnished Soul draft, not an installation script."""
from stage_spell_dbc import FIELDS

CANDIDATE_ID = 90070
ICON_ID = 3139
DURATION_ID = 21
NAME = "Tarnished Soul"
TOOLTIP = ("Your Hardcore journey ended. You returned to life and permanently "
           "left Hardcore. This mark has no effect on your abilities or attributes.")

# Explicit new row, no clone or inherited spell behavior.
# Pinned Core bffb3f51adbaf73db2546c6d432cbcd8651998e4 DBCStructure.h.
# Cast/range indices 1, unrestricted equipment class -1, school mask 1,
# and float32 multiplier 1 are existing ordinary record conventions.
# Locale masks copied as field conventions only, not offsets or effects.
# Native loaded references, actual aura behavior and client render unverified.
DRAFT_WORDS = {
    0: CANDIDATE_ID, 4: 0x84000000, 7: 0x00100000,
    28: 1, 40: DURATION_ID, 46: 1, 49: 1, 68: 0xffffffff,
    71: 6, 86: 1, 95: 4, 133: ICON_ID,
    152: 16712190, 169: 16712188, 186: 16712190, 203: 16712190,
    216: 0x3f800000, 217: 0x3f800000, 218: 0x3f800000, 225: 1,
}


def draft_record():
    words = [0] * FIELDS
    for index, value in DRAFT_WORDS.items():
        words[index] = value
    # enUS and enGB text; no translated locales invented.
    return words, {136: NAME, 137: NAME, 170: TOOLTIP, 171: TOOLTIP,
                   187: TOOLTIP, 188: TOOLTIP}
