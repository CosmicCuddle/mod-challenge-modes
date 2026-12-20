"""Dormant evidence ledger tests on fresh disposable CI database only.
Simulated verified event inputs are not actual level or raid completion proof.
"""
from challenge_recovery_schema_mysql_test import execute, ROOT

# Exercise the exact native SELECT, not a second hand-maintained query.
# The SQL fixture is not a native database adapter or an entitlement proof.
import ast
import re

storage = (ROOT / "src/ChallengeRunStorage.h").read_text(encoding="utf-8-sig")
reader = storage.split("inline UnbrokenSoul::LedgerRead ReadLevelEvidenceDiagnostic(", 1)[1]
reader = reader.split("inline LoadResult LoadRun(", 1)[0]
match = re.search(r'CharacterDatabase\.Query\(\s*((?:"[^"\n]*"\s*)+),guid\);', reader)
assert match, "Native level ledger query changed; review fixture extraction"
query = "".join(ast.literal_eval(s) for s in re.findall(r'"[^"\n]*"', match.group(1)))
assert query.startswith("SELECT ") and query.count("{}") == 1

def read_level_ledger(guid, expected_error=None):
    assert isinstance(guid, int) and 0 < guid <= 4294967295
    output = execute(query.replace("{}", str(guid)) + ";", expected_error)
    if expected_error is not None:
        return
    result = [tuple(row.split("\t")) for row in output.splitlines()]
    assert result and all(len(row) == 13 for row in result), result
    return result

# Execute the actual metadata preflight as well. Do not invoke the native
# reader with an incomplete schema: its pinned MySQL adapter aborts on
# missing table/column, rather than simply returning an empty result.
preflight = storage.split("inline bool LevelEvidenceDiagnosticSchemaPresent()", 1)[1]
preflight = preflight.split("inline UnbrokenSoul::LedgerRead ReadLevelEvidenceDiagnostic(", 1)[0]
preflight_queries = [
    "".join(ast.literal_eval(s) for s in re.findall(r'"[^"\n]*"', m))
    for m in re.findall(r'CharacterDatabase\.Query\(\s*((?:"[^"\n]*"\s*)+)\);', preflight)
]
assert len(preflight_queries) == 2
def metadata_counts():
    return tuple(execute(q+";") for q in preflight_queries)

assert metadata_counts() == ("3", "10")
# A missing evidence table is a failed query, never a confirmed empty ledger.
read_level_ledger(402, 1146)

tables = ("naxx_challenge_run", "naxx_challenge_rule", "naxx_challenge_hardcore_death",
          "naxx_challenge_hardcore_recovery", "naxx_challenge_reward_claim",
          "naxx_challenge_milestone", "character_settings", "naxx_challenge_cost_profile",
          "naxx_challenge_cost_override", "naxx_challenge_payment_attempt")
# Sort entire output to handle ties without relying on database row ordering.
def rows(table):
    # Binary evidence digests must be compared losslessly, not decoded as UTF-8.
    columns = ("guid,rule_id,raid_key,expansion,catalogue_revision,"
               "run_activated_at,completed_at,HEX(evidence_digest)"
               if table == "naxx_challenge_raid_evidence" else "*")
    return sorted(execute(f"SELECT {columns} FROM {table};").splitlines())

before = {t: rows(t) for t in tables}
schema = (ROOT / "development/stage-04/character_milestone_schema.sql").read_text()
execute(schema)
execute(schema)
assert metadata_counts() == ("4", "16")
for table in tables:
    assert rows(table) == before[table], table
assert execute("SELECT COUNT(*) FROM naxx_challenge_level_evidence;") == "0"
assert execute("SELECT COUNT(*) FROM naxx_challenge_raid_evidence;") == "0"

execute("""
INSERT INTO characters (guid,level) VALUES (501,60),(502,80),(503,60);
INSERT INTO naxx_challenge_run VALUES (501,1,2000),(502,1,2000),(503,1,2000);
INSERT INTO naxx_challenge_rule
(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount,status,ended_at)
VALUES (501,'hardcore',1,1065353216,0,1,'active',NULL),
       (501,'slow-xp',1,1056964608,0,1,'active',NULL),
       (502,'hardcore',1,1065353216,0,1,'failed',2200),
       (503,'hardcore',1,1065353216,0,1,'completed',2200);
INSERT INTO naxx_challenge_hardcore_death VALUES (502,'hardcore',80,2200);
""")

# Exact guarded insert for simulated events only. Native evidence, IP,
# continuous participation, catalogue and write ownership remain required.
def level(guid=501, rule="hardcore", cap=60, revision=1, activated=2000, reached=2100):
    return f"""
INSERT INTO naxx_challenge_level_evidence
(guid,rule_id,level,catalogue_revision,run_activated_at,reached_at)
SELECT r.guid,r.rule_id,{cap},{revision},h.activated_at,{reached}
FROM naxx_challenge_rule r JOIN naxx_challenge_run h ON h.guid=r.guid
JOIN characters c ON c.guid=r.guid
WHERE r.guid={guid} AND r.rule_id='{rule}' AND r.status='active'
AND h.activated_at={activated} AND c.level={cap}
AND {cap} IN (60,70,80) AND {revision}>0 AND {reached}>=h.activated_at;
"""

for statement in (level(cap=59), level(guid=502,cap=80), level(guid=503),
                  level(activated=1999), level(reached=1999),
                  level(cap=70), level(rule="iron-man")):
    execute(statement)
assert execute("SELECT COUNT(*) FROM naxx_challenge_level_evidence;") == "0"
execute("START TRANSACTION;" + level() + "ROLLBACK;")
assert execute("SELECT COUNT(*) FROM naxx_challenge_level_evidence;") == "0"
execute(level())
execute(level(revision=2),1062)
execute(level(rule="slow-xp"))
assert execute("SELECT COUNT(*) FROM naxx_challenge_level_evidence WHERE guid=501;") == "2"
execute("INSERT INTO naxx_challenge_level_evidence VALUES (501,'hardcore',59,1,2000,2100);",3819)
execute("INSERT INTO naxx_challenge_level_evidence VALUES (501,'hardcore',70,0,2000,2100);",3819)
execute("INSERT INTO naxx_challenge_level_evidence VALUES (501,'hardcore',70,1,2000,1999);",3819)
execute("INSERT INTO naxx_challenge_level_evidence VALUES (501,'iron-man',60,1,2000,2100);",1452)
execute("UPDATE characters SET level=70 WHERE guid=501;")
execute(level(cap=70,reached=2150))
assert execute("SELECT MAX(level) FROM naxx_challenge_level_evidence WHERE guid=501 AND rule_id='hardcore';") == "70"
# Exact native SELECT returns only the Hardcore rows, with consistent parent
# fields repeated, never the compatible Slow XP milestone.
assert read_level_ledger(501) == [
    ("501","2000","hardcore","active","NULL","NULL","NULL","501","hardcore","60","1","2000","2100"),
    ("501","2000","hardcore","active","NULL","NULL","NULL","501","hardcore","70","1","2000","2150"),
]
assert read_level_ledger(502) == [
    ("502","2000","hardcore","failed","2200","80","2200") + ("NULL",)*6
]
assert read_level_ledger(403) == [
    ("403","1000","hardcore","failed","1100","NULL","NULL") + ("NULL",)*6
]
assert read_level_ledger(503) == [
    ("503","2000","hardcore","completed","2200","NULL","NULL") + ("NULL",)*6
]
assert read_level_ledger(101) == [("101","3000") + ("NULL",)*11]
assert read_level_ledger(4294967295) == [("NULL",)*13]


def raid(guid=501, key="fixture-raid-a", expansion=0, revision=1,
         activated=2000, completed=2160, digest="ab"):
    return f"""
INSERT INTO naxx_challenge_raid_evidence
(guid,rule_id,raid_key,expansion,catalogue_revision,run_activated_at,completed_at,evidence_digest)
SELECT r.guid,r.rule_id,'{key}',{expansion},{revision},h.activated_at,{completed},UNHEX(REPEAT('{digest}',32))
FROM naxx_challenge_rule r JOIN naxx_challenge_run h ON h.guid=r.guid
WHERE r.guid={guid} AND r.rule_id='hardcore' AND r.status='active'
AND h.activated_at={activated} AND {completed}>=h.activated_at;
"""

execute(raid(guid=502))
execute(raid(guid=503))
execute(raid(activated=1999))
assert execute("SELECT COUNT(*) FROM naxx_challenge_raid_evidence;") == "0"
execute("START TRANSACTION;" + raid() + "ROLLBACK;")
assert execute("SELECT COUNT(*) FROM naxx_challenge_raid_evidence;") == "0"
execute(raid())
execute(raid(revision=2),1062)
execute(raid(expansion=1,digest="cd"),1062)
execute(raid(key="fixture-raid-b",digest="cd"))
execute(raid(key="fixture-invalid",digest="00"),3819)
execute(raid(key="fixture-invalid",expansion=3),3819)
execute(raid(key="",revision=1),3819)
assert execute("SELECT COUNT(*) FROM naxx_challenge_raid_evidence WHERE guid=501;") == "2"

# Authoritative death preserves earned evidence but changes the independent
# title eligibility projection. No deletion, resurrection or award delivery.
execute("""
START TRANSACTION;
UPDATE naxx_challenge_rule SET status='failed',ended_at=2200 WHERE guid=501 AND rule_id='hardcore';
INSERT INTO naxx_challenge_hardcore_death VALUES (501,'hardcore',70,2200);
COMMIT;
UPDATE characters SET level=80 WHERE guid=501;
""")
execute(level(cap=80,reached=2300))
execute(raid(key="fixture-raid-c",completed=2300))
assert execute("SELECT COUNT(*) FROM naxx_challenge_level_evidence WHERE guid=501 AND rule_id='hardcore';") == "2"
assert execute("SELECT COUNT(*) FROM naxx_challenge_raid_evidence WHERE guid=501;") == "2"
assert execute("SELECT status FROM naxx_challenge_rule WHERE guid=501 AND rule_id='slow-xp';") == "active"
assert execute("""
SELECT COUNT(*) FROM naxx_challenge_level_evidence e JOIN naxx_challenge_rule r
ON r.guid=e.guid AND r.rule_id=e.rule_id
WHERE e.guid=501 AND e.rule_id='hardcore' AND r.status='active';
""") == "0"
assert execute("""
SELECT COUNT(*) FROM naxx_challenge_level_evidence e JOIN naxx_challenge_rule r
ON r.guid=e.guid AND r.rule_id=e.rule_id
WHERE e.guid=501 AND e.rule_id='hardcore' AND r.status='failed' AND e.reached_at<r.ended_at;
""") == "2"

# Privileged writes can bypass lifecycle guards. Detect mismatch/tie, never
# silently infer event order. Same-second death/award requires review.
execute("INSERT INTO naxx_challenge_level_evidence VALUES (502,'hardcore',80,1,2000,2200);")
execute("INSERT INTO naxx_challenge_raid_evidence VALUES (502,'hardcore','fixture-corrupt',0,1,1999,2300,UNHEX(REPEAT('ab',32)));")
assert execute("""
SELECT COUNT(*) FROM naxx_challenge_level_evidence e JOIN naxx_challenge_rule r
ON r.guid=e.guid AND r.rule_id=e.rule_id
WHERE r.status='failed' AND e.reached_at>=r.ended_at;
""") == "1"
assert execute("""
SELECT COUNT(*) FROM naxx_challenge_raid_evidence e JOIN naxx_challenge_run h ON h.guid=e.guid
WHERE e.run_activated_at<>h.activated_at;
""") == "1"
print("PASS: additive expansion/raid evidence, one-time logical keys, failed-state refusal, preserved history and mismatch detection")


# Re-read after the authoritative failure and after the deliberately
# inconsistent privileged writes. Retention of rows is not a reward grant.
before_read = {t: rows(t) for t in tables + ("naxx_challenge_level_evidence","naxx_challenge_raid_evidence")}
assert read_level_ledger(501) == [
    ("501","2000","hardcore","failed","2200","70","2200","501","hardcore","60","1","2000","2100"),
    ("501","2000","hardcore","failed","2200","70","2200","501","hardcore","70","1","2000","2150"),
]
assert read_level_ledger(502) == [
    ("502","2000","hardcore","failed","2200","80","2200","502","hardcore","80","1","2000","2200")
]
# Deliberately corrupt fixture only: the native query must expose, not
# suppress, stale activation and post-death rows to the diagnostic decoder.
execute("INSERT INTO naxx_challenge_level_evidence VALUES (501,'hardcore',80,1,1999,2300);")
corrupt_before = {t: rows(t) for t in before_read}
assert read_level_ledger(501)[-1] == (
    "501","2000","hardcore","failed","2200","70","2200","501","hardcore","80","1","1999","2300"
)
assert all(rows(t) == v for t,v in corrupt_before.items())
execute("DELETE FROM naxx_challenge_level_evidence WHERE guid=501 AND rule_id='hardcore' AND level=80;")
assert all(rows(t) == v for t,v in before_read.items())
print("PASS: exact native level ledger SELECT, null sentinel, missing table, lifecycle, cross-rule isolation and read-only parity")

# Independent intentionally incomplete schema, without altering the
# existing fixture's constraints or records. Fail if it already exists.
partial_db = "naxx_challenge_level_metadata_ci"
execute(f"CREATE DATABASE {partial_db};", database=None)
execute("""
CREATE TABLE naxx_challenge_run (guid INT,activated_at BIGINT) ENGINE=InnoDB;
CREATE TABLE naxx_challenge_rule (guid INT,rule_id VARCHAR(64),status VARCHAR(16),ended_at BIGINT) ENGINE=InnoDB;
CREATE TABLE naxx_challenge_hardcore_death (guid INT,rule_id VARCHAR(64),death_level INT,died_at BIGINT) ENGINE=InnoDB;
CREATE TABLE naxx_challenge_level_evidence (guid INT,rule_id VARCHAR(64),level INT,run_activated_at BIGINT,reached_at BIGINT) ENGINE=InnoDB;
""", database=partial_db)
assert tuple(execute(q+";", database=partial_db) for q in preflight_queries) == ("4","15")
execute("ALTER TABLE naxx_challenge_level_evidence ADD COLUMN catalogue_revision INT;", database=partial_db)
assert tuple(execute(q+";", database=partial_db) for q in preflight_queries) == ("4","16")
assert all(rows(t) == v for t,v in before_read.items())
print("PASS: exact optional milestone metadata preflight, absent table and missing column refusal")
