"""Independent expectation for one explicitly configured, private CI catalogue.
No server calls, file writes, or trust/approval generation. This intentionally
does not use the production serializer to establish the expected bytes.
"""
import hashlib
import struct

PREFIX = "NXC-PRIVATE-EXPORT-1 "
VERSION = 42
# Stable slots, known exact fixture settings; no reward assets required.
CONFIG = {
    "Hardcore.Enable": "1",
    "SemiHardcore.Enable": "0",
    "SelfCrafted.Enable": "0",
    "ItemQualityLevel.Enable": "0",
    "SlowXpGain.Enable": "0",
    "VerySlowXpGain.Enable": "0",
    "QuestXpOnly.Enable": "0",
    "IronMan.Enable": "0",
    "Hardcore.XPMultiplier": "1",
    "Hardcore.DisableLevel": "0",
    "Hardcore.ItemRewardAmount": "1",
    "Hardcore.TitleRewards": '""',
    "Hardcore.TalentRewards": '""',
    "Hardcore.ItemRewards": '""',
    "Hardcore.AchievementReward": '""',
    "ChallengeModes.DevelopmentSnapshotRead": "1",
    "ChallengeModes.DevelopmentShrinePreview": "0",
    "ChallengeModes.DevelopmentShrinePresetPreview": "0",
    "ChallengeModes.DevelopmentShrineVersion": str(VERSION),
    "ChallengeModes.DevelopmentShrineMasks": '"1"',
    "ChallengeModes.DevelopmentShrineRateOptions": '""',
    "ChallengeModes.DevelopmentShrineCheckpointVersion": "0",
    "ChallengeModes.DevelopmentShrineCheckpointSHA256": '""',
    "ChallengeModes.DevelopmentShrineExport": "1",
}


def expected_bytes():
    # Header: version, installed, enabled, approved, private publication.
    # Seven zero rate sets, exact mask table, one legacy schema template.
    values = [VERSION, 255, 1, 1, 1] + [0] * 7 + [1024]
    values += [int(i == 1) for i in range(1024)]
    values += [1, 1, 1, 1]  # template count, selected, schema, entry count
    values += [0, 1, 0x3f800000, 0, 1]  # slot, handler, XP bits, cap, item amount
    values += [0, 0, 0, 0, 0]  # empty four milestone maps, no pricing
    return b"NXC-PRIVATE-IMAGE-1" + struct.pack("<" + "I" * len(values), *values)


def expected_records():
    data = expected_bytes()
    digest = hashlib.sha256(data).hexdigest()
    identity = f"{VERSION} {digest}"
    pieces = [data[i:i+256] for i in range(0, len(data), 256)]
    return ([f"{PREFIX}BEGIN {identity} {len(data)} {len(pieces)}"] +
            [f"{PREFIX}DATA {identity} {i} {part.hex()}" for i, part in enumerate(pieces)] +
            [f"{PREFIX}END {identity}"])


def verify_export_streams(streams):
    """Check each stream independently: console and file may mirror output."""
    expected = expected_records()
    complete = 0
    for stream in streams:
        records = [line[line.index(PREFIX):].rstrip()
                   for line in stream.splitlines() if PREFIX in line]
        if not records:
            continue
        if records != expected:
            raise ValueError("Native catalogue export differs from independent fixture expectation")
        complete += 1
    if not complete:
        raise ValueError("No complete native catalogue startup export observed")
    return complete
