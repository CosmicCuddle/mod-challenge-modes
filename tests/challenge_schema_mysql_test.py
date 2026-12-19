"""Disposable MySQL schema test. Never use against an existing realm database."""
import pathlib
import subprocess

ROOT = pathlib.Path(__file__).resolve().parents[1]
DB = "naxx_challenge_stage2_ci"

def execute(sql, expected_error=None, database=DB):
    command = ["mysql", "--protocol=tcp", "--host=127.0.0.1",
               "--user=root", "--batch", "--skip-column-names"]
    if database:
        command.append(database)
    result = subprocess.run(command, input=sql, text=True, capture_output=True)
    if expected_error is not None:
        assert result.returncode != 0 and f"ERROR {expected_error}" in result.stderr, result.stderr
    else:
        assert result.returncode == 0, result.stderr
    return result.stdout.strip()

# No IF NOT EXISTS: refuse to run if a previous schema is present.
execute(f"CREATE DATABASE {DB};", database=None)
execute("""
CREATE TABLE character_settings (
  guid INT UNSIGNED NOT NULL,
  source VARCHAR(40) NOT NULL,
  data TEXT,
  PRIMARY KEY (guid, source)
) ENGINE=InnoDB;
INSERT INTO character_settings VALUES (7,'mod-challenge-modes','0 0 0 0 0 0 0 0'),(8,'unrelated','42');
""")
schema = (ROOT / "development/stage-02/character_schema.sql").read_text()
execute(schema)
execute(schema)

# Use the same sentinel LEFT JOIN shape as the native storage reader.
def read_run(guid):
    assert isinstance(guid, int) and guid > 0
    return execute(f"""
SELECT h.schema_version,h.activated_at,r.rule_id,r.handler_version,
r.xp_multiplier_bits,r.disable_level,r.item_reward_amount,r.status,r.ended_at,
m.level,m.reward_kind,m.reward_value
FROM (SELECT {guid} AS guid) requested
LEFT JOIN naxx_challenge_run h ON h.guid=requested.guid
LEFT JOIN naxx_challenge_rule r ON r.guid=h.guid
LEFT JOIN naxx_challenge_milestone m ON m.guid=r.guid AND m.rule_id=r.rule_id
ORDER BY r.rule_id,m.level,m.reward_kind;
""")

assert read_run(7) == "\t".join(["NULL"] * 12)
assert execute("SELECT COUNT(*) FROM naxx_challenge_run;") == "0"
assert execute("SELECT COUNT(*) FROM character_settings;") == "2"

enroll = """
INSERT INTO naxx_challenge_run VALUES (7,1,1000);
INSERT INTO naxx_challenge_rule
(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount)
VALUES (7,'hardcore',1,1065353216,0,1),(7,'slow-xp',1,1056964608,60,2);
INSERT INTO naxx_challenge_milestone VALUES (7,'slow-xp',60,'item',1234);
UPDATE character_settings SET data='1 0 0 0 1 0 0 0' WHERE guid=7 AND source='mod-challenge-modes';
"""
execute("START TRANSACTION;" + enroll + "ROLLBACK;")
assert execute("SELECT COUNT(*) FROM naxx_challenge_run;") == "0"
assert execute("SELECT COUNT(*) FROM naxx_challenge_rule;") == "0"
assert execute("SELECT COUNT(*) FROM naxx_challenge_milestone;") == "0"
assert execute("SELECT data FROM character_settings WHERE guid=7;") == "0 0 0 0 0 0 0 0"
execute("START TRANSACTION;" + enroll + "COMMIT;")
assert execute("SELECT COUNT(*) FROM naxx_challenge_rule;") == "2"
assert read_run(7).splitlines() == [
    "1\t1000\thardcore\t1\t1065353216\t0\t1\tactive\tNULL\tNULL\tNULL\tNULL",
    "1\t1000\tslow-xp\t1\t1056964608\t60\t2\tactive\tNULL\t60\titem\t1234",
]
assert read_run(8) == "\t".join(["NULL"] * 12)
assert execute("SELECT data FROM character_settings WHERE guid=7;") == "1 0 0 0 1 0 0 0"
assert execute("SELECT data FROM character_settings WHERE guid=8;") == "42"
execute("INSERT INTO naxx_challenge_run VALUES (7,1,1001);", 1062)
execute("""INSERT INTO naxx_challenge_rule
(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount)
VALUES (99,'hardcore',1,1065353216,0,1);""", 1452)
execute("UPDATE naxx_challenge_rule SET status='failed' WHERE guid=7 AND rule_id='hardcore';", 3819)
execute("UPDATE naxx_challenge_rule SET status='failed',ended_at=1100 WHERE guid=7 AND rule_id='hardcore';")
assert execute("SELECT status FROM naxx_challenge_rule WHERE guid=7 AND rule_id='slow-xp';") == "active"
claim = "INSERT INTO naxx_challenge_reward_claim VALUES (7,'slow-xp',60,'item',1200);"
execute("START TRANSACTION;" + claim + "ROLLBACK;")
assert execute("SELECT COUNT(*) FROM naxx_challenge_reward_claim;") == "0"
execute(claim)
execute(claim, 1062)
execute("INSERT INTO naxx_challenge_reward_claim VALUES (7,'slow-xp',59,'item',1200);", 1452)
assert execute("SELECT COUNT(*) FROM naxx_challenge_reward_claim;") == "1"
# Completion guard matches the native join on the persisted character level.
execute("""
CREATE TABLE characters (guid INT UNSIGNED PRIMARY KEY, level TINYINT UNSIGNED NOT NULL) ENGINE=InnoDB;
INSERT INTO characters VALUES (10,59);
INSERT INTO naxx_challenge_run VALUES (10,1,1000);
INSERT INTO naxx_challenge_rule
(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount)
VALUES (10,'slow-xp',1,1056964608,60,1),(10,'self-crafted',1,1065353216,0,1);
""")
completion = """
UPDATE naxx_challenge_rule r JOIN characters c ON c.guid=r.guid
SET r.status='completed',r.ended_at=1300
WHERE r.guid=10 AND r.rule_id='slow-xp' AND r.status='active'
AND r.disable_level=60 AND c.level>=r.disable_level;
"""
execute(completion)
assert execute("SELECT status FROM naxx_challenge_rule WHERE guid=10 AND rule_id='slow-xp';") == "active"
execute("UPDATE characters SET level=60 WHERE guid=10;")
execute("START TRANSACTION;" + completion + "ROLLBACK;")
assert execute("SELECT status FROM naxx_challenge_rule WHERE guid=10 AND rule_id='slow-xp';") == "active"
execute(completion)
execute(completion.replace("1300", "1400"))
assert execute("SELECT status,ended_at FROM naxx_challenge_rule WHERE guid=10 AND rule_id='slow-xp';") == "completed\t1300"
assert execute("SELECT status FROM naxx_challenge_rule WHERE guid=10 AND rule_id='self-crafted';") == "active"
print("PASS: schema, legacy preservation, rollback/commit, lifecycle, duplicate claims, durable level completion")


# Title entitlement: committed claim is replayable, never granted from an
# unsaved level, and a completion must wait for all due milestones.
execute("""
INSERT INTO characters VALUES (11,19);
INSERT INTO naxx_challenge_run VALUES (11,1,1000);
INSERT INTO naxx_challenge_rule
(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount)
VALUES (11,'slow-xp',1,1056964608,20,1);
INSERT INTO naxx_challenge_milestone VALUES (11,'slow-xp',20,'title',42);
""")
title_claim = """
INSERT INTO naxx_challenge_reward_claim (guid,rule_id,level,reward_kind,claimed_at)
SELECT m.guid,m.rule_id,m.level,m.reward_kind,1500
FROM naxx_challenge_milestone m JOIN naxx_challenge_rule r
ON r.guid=m.guid AND r.rule_id=m.rule_id JOIN characters c ON c.guid=m.guid
WHERE m.guid=11 AND m.rule_id='slow-xp' AND m.level=20 AND m.reward_kind='title'
AND m.reward_value=42 AND r.status='active' AND c.level>=m.level
ON DUPLICATE KEY UPDATE claimed_at=naxx_challenge_reward_claim.claimed_at;
"""
title_completion = """
UPDATE naxx_challenge_rule r JOIN characters c ON c.guid=r.guid
SET r.status='completed',r.ended_at=1600 WHERE r.guid=11 AND r.rule_id='slow-xp'
AND r.status='active' AND r.disable_level=20 AND c.level>=r.disable_level
AND NOT EXISTS (SELECT 1 FROM naxx_challenge_milestone m
LEFT JOIN naxx_challenge_reward_claim q ON q.guid=m.guid AND q.rule_id=m.rule_id
AND q.level=m.level AND q.reward_kind=m.reward_kind WHERE m.guid=r.guid
AND m.rule_id=r.rule_id AND m.level<=r.disable_level AND q.guid IS NULL);
"""
execute(title_claim)
assert execute("SELECT COUNT(*) FROM naxx_challenge_reward_claim WHERE guid=11;") == "0"
execute("UPDATE characters SET level=20 WHERE guid=11;")
execute(title_completion)
assert execute("SELECT status FROM naxx_challenge_rule WHERE guid=11;") == "active"
execute("START TRANSACTION;" + title_claim + "ROLLBACK;")
assert execute("SELECT COUNT(*) FROM naxx_challenge_reward_claim WHERE guid=11;") == "0"
execute(title_claim)
execute(title_claim.replace("1500", "1550"))
assert execute("SELECT claimed_at FROM naxx_challenge_reward_claim WHERE guid=11;") == "1500"
execute(title_completion)
assert execute("SELECT status FROM naxx_challenge_rule WHERE guid=11;") == "completed"
assert execute("""
SELECT m.reward_value FROM naxx_challenge_reward_claim q
JOIN naxx_challenge_milestone m ON q.guid=m.guid AND q.rule_id=m.rule_id
AND q.level=m.level AND q.reward_kind=m.reward_kind WHERE q.guid=11;
""") == "42"
print("PASS: durable title entitlement, duplicate protection, completion ordering")

# Talent entitlement totals are derived from unique claim keys, not increments
# to the character's existing extraBonusTalentCount.
execute("""
INSERT INTO naxx_challenge_run VALUES (12,1,1000);
INSERT INTO characters VALUES (12,20);
INSERT INTO naxx_challenge_rule
(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount)
VALUES (12,'slow-xp',1,1056964608,0,1),(12,'self-crafted',1,1065353216,0,1);
INSERT INTO naxx_challenge_milestone VALUES
(12,'slow-xp',20,'talent',2),(12,'self-crafted',20,'talent',3);
ALTER TABLE characters ADD COLUMN extraBonusTalentCount INT UNSIGNED NOT NULL DEFAULT 0;
UPDATE characters SET extraBonusTalentCount=4 WHERE guid=12;
""")
talent_claim = title_claim.replace("m.guid=11", "m.guid=12").replace("m.reward_kind='title'", "m.reward_kind='talent'").replace("m.reward_value=42", "m.reward_value=2")
second_talent_claim = talent_claim.replace("m.rule_id='slow-xp'", "m.rule_id='self-crafted'").replace("m.reward_value=2", "m.reward_value=3")
execute(talent_claim)
execute(second_talent_claim)
execute(talent_claim)
execute(second_talent_claim)
assert execute("""
SELECT SUM(m.reward_value) FROM naxx_challenge_reward_claim q
JOIN naxx_challenge_milestone m ON q.guid=m.guid AND q.rule_id=m.rule_id
AND q.level=m.level AND q.reward_kind=m.reward_kind
WHERE q.guid=12 AND q.reward_kind='talent';
""") == "5"
assert execute("SELECT extraBonusTalentCount FROM characters WHERE guid=12;") == "4"
print("PASS: talent claims remain unique and preserve unrelated bonus points")

# Achievement claims remain durable even when normal gameplay permission
# checks postpone actual delivery; repeated submissions do not duplicate them.
execute("""
INSERT INTO naxx_challenge_run VALUES (13,1,1000);
INSERT INTO characters (guid,level) VALUES (13,20);
INSERT INTO naxx_challenge_rule
(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount)
VALUES (13,'slow-xp',1,1056964608,0,1);
INSERT INTO naxx_challenge_milestone VALUES (13,'slow-xp',20,'achievement',1234);
""")
achievement_claim = title_claim.replace("m.guid=11", "m.guid=13").replace("m.reward_kind='title'", "m.reward_kind='achievement'").replace("m.reward_value=42", "m.reward_value=1234")
execute("START TRANSACTION;" + achievement_claim + "ROLLBACK;")
assert execute("SELECT COUNT(*) FROM naxx_challenge_reward_claim WHERE guid=13;") == "0"
execute(achievement_claim)
execute(achievement_claim.replace("1500", "1550"))
assert execute("""
SELECT q.claimed_at,m.reward_value FROM naxx_challenge_reward_claim q
JOIN naxx_challenge_milestone m ON q.guid=m.guid AND q.rule_id=m.rule_id
AND q.level=m.level AND q.reward_kind=m.reward_kind
WHERE q.guid=13 AND q.reward_kind='achievement';
""") == "1500\t1234"
print("PASS: achievement entitlement rollback, persistence and duplicate protection")

# Synthetic transaction proves a unique item claim and its delivery rows
# cannot be committed independently. It is not a native mail test.
execute("""
INSERT INTO naxx_challenge_run VALUES (14,1,1000);
INSERT INTO characters (guid,level) VALUES (14,19);
INSERT INTO naxx_challenge_rule
(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount)
VALUES (14,'slow-xp',1,1056964608,20,2);
INSERT INTO naxx_challenge_milestone VALUES (14,'slow-xp',20,'item',1234);
CREATE TABLE fixture_reward_mail (id INT PRIMARY KEY, guid INT UNSIGNED NOT NULL) ENGINE=InnoDB;
CREATE TABLE fixture_reward_item (id INT PRIMARY KEY, mail_id INT NOT NULL,
  FOREIGN KEY (mail_id) REFERENCES fixture_reward_mail(id)) ENGINE=InnoDB;
""")
item_claim = """
INSERT INTO naxx_challenge_reward_claim
(guid,rule_id,level,reward_kind,claimed_at) VALUES (14,
(SELECT m.rule_id FROM naxx_challenge_milestone m
JOIN naxx_challenge_rule r ON r.guid=m.guid AND r.rule_id=m.rule_id
JOIN characters c ON c.guid=m.guid WHERE m.guid=14 AND m.rule_id='slow-xp'
AND m.level=20 AND m.reward_kind='item' AND m.reward_value=1234
AND r.status='active' AND c.level>=m.level),20,'item',1700);
"""
delivery = "INSERT INTO fixture_reward_mail VALUES (1,14); INSERT INTO fixture_reward_item VALUES (1,1);"
execute(item_claim, 1048)
execute("UPDATE characters SET level=20 WHERE guid=14;")
execute("START TRANSACTION;" + item_claim + delivery + "ROLLBACK;")
assert execute("SELECT COUNT(*) FROM naxx_challenge_reward_claim WHERE guid=14;") == "0"
assert execute("SELECT COUNT(*) FROM fixture_reward_mail;") == "0"
assert execute("SELECT COUNT(*) FROM fixture_reward_item;") == "0"
execute("START TRANSACTION;" + item_claim + delivery + "COMMIT;")
execute("START TRANSACTION;" + item_claim + delivery.replace("1,14","2,14").replace("1,1","2,2") + "COMMIT;", 1062)
assert execute("SELECT COUNT(*) FROM naxx_challenge_reward_claim WHERE guid=14;") == "1"
assert execute("SELECT COUNT(*) FROM fixture_reward_mail;") == "1"
assert execute("SELECT COUNT(*) FROM fixture_reward_item;") == "1"
print("PASS: item claim eligibility, atomic synthetic delivery and duplicate protection")

# Hardcore's first death records the observed level, not a later character
# level. Its failure is independent of other active challenges.
execute("""
INSERT INTO naxx_challenge_run VALUES (15,1,1000);
INSERT INTO characters (guid,level) VALUES (15,11);
INSERT INTO naxx_challenge_rule
(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount)
VALUES (15,'hardcore',1,1065353216,0,1),(15,'slow-xp',1,1056964608,0,1);
""")
death = """
INSERT INTO naxx_challenge_hardcore_death (guid,rule_id,death_level,died_at)
VALUES (15,(SELECT rule_id FROM naxx_challenge_rule WHERE guid=15
AND rule_id='hardcore' AND status='active'),11,1800);
UPDATE naxx_challenge_rule SET status='failed',ended_at=1800
WHERE guid=15 AND rule_id='hardcore' AND status='active';
"""
execute("START TRANSACTION;" + death + "ROLLBACK;")
assert execute("SELECT COUNT(*) FROM naxx_challenge_hardcore_death WHERE guid=15;") == "0"
assert execute("SELECT status FROM naxx_challenge_rule WHERE guid=15 AND rule_id='hardcore';") == "active"
execute("START TRANSACTION;" + death + "COMMIT;")
execute("START TRANSACTION;" + death.replace(",11,1800", ",12,1900") + "COMMIT;", 1048)
execute("UPDATE characters SET level=12 WHERE guid=15;")
assert execute("""
SELECT r.status,r.ended_at,d.death_level,d.died_at FROM naxx_challenge_rule r
JOIN naxx_challenge_hardcore_death d ON d.guid=r.guid AND d.rule_id=r.rule_id
WHERE r.guid=15 AND r.rule_id='hardcore';
""") == "failed\t1800\t11\t1800"
assert execute("SELECT status FROM naxx_challenge_rule WHERE guid=15 AND rule_id='slow-xp';") == "active"
print("PASS: first Hardcore death integrity, rollback, repeat rejection, independent lifecycle")

# Semi-Hardcore: only captured item GUIDs are removed. A rollback must retain
# the pending penalty, and retry cannot remove a replacement in the same slot.
execute("""
INSERT INTO naxx_challenge_run VALUES (16,1,1000);
INSERT INTO characters (guid,level) VALUES (16,20);
ALTER TABLE characters ADD COLUMN money INT UNSIGNED NOT NULL DEFAULT 0;
UPDATE characters SET money=5000 WHERE guid=16;
INSERT INTO naxx_challenge_rule
(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount)
VALUES (16,'semi-hardcore',1,1065353216,0,1);
CREATE TABLE fixture_semi_inventory (item_guid INT UNSIGNED PRIMARY KEY,
  guid INT UNSIGNED NOT NULL, slot INT UNSIGNED NOT NULL) ENGINE=InnoDB;
INSERT INTO fixture_semi_inventory VALUES (101,16,0),(102,16,1),(103,16,23),(104,17,0);
INSERT INTO naxx_challenge_semi_pending VALUES (16,'semi-hardcore',1800);
INSERT INTO naxx_challenge_semi_pending_item VALUES (16,101),(16,102);
""")
# Simulate prior removal and a replacement: the SQL fixture targets identity,
# while the runtime conservatively refuses a captured item moved out of worn gear.
execute("DELETE FROM fixture_semi_inventory WHERE item_guid=101; INSERT INTO fixture_semi_inventory VALUES (105,16,0);")
penalty = """
DELETE i FROM fixture_semi_inventory i JOIN naxx_challenge_semi_pending_item p
ON p.guid=i.guid AND p.item_guid=i.item_guid WHERE p.guid=16;
UPDATE characters c JOIN naxx_challenge_semi_pending p ON p.guid=c.guid
SET c.money=0 WHERE c.guid=16;
DELETE FROM naxx_challenge_semi_pending WHERE guid=16 AND died_at=1800;
"""
execute("START TRANSACTION;" + penalty + "ROLLBACK;")
assert execute("SELECT money FROM characters WHERE guid=16;") == "5000"
assert execute("SELECT COUNT(*) FROM naxx_challenge_semi_pending_item WHERE guid=16;") == "2"
assert execute("SELECT COUNT(*) FROM fixture_semi_inventory WHERE item_guid=102;") == "1"
execute("START TRANSACTION;" + penalty + "COMMIT;")
assert execute("SELECT money FROM characters WHERE guid=16;") == "0"
assert execute("SELECT COUNT(*) FROM naxx_challenge_semi_pending_item WHERE guid=16;") == "0"
assert execute("SELECT item_guid FROM fixture_semi_inventory ORDER BY item_guid;") == "103\n104\n105"
execute("UPDATE characters SET money=200 WHERE guid=16;")
execute("START TRANSACTION;" + penalty + "COMMIT;")
assert execute("SELECT money FROM characters WHERE guid=16;") == "200"
print("PASS: pending Semi-Hardcore penalty rollback, exact item identity, independent inventory and replay protection")

# A separate durable enrollment fence survives changes to the legacy mirror.
# A missing snapshot for a marked GUID must never become an ordinary login.
marker = "INSERT INTO character_settings VALUES (17,'naxx-challenge-enrolled','1');"
run17 = "INSERT INTO naxx_challenge_run VALUES (17,1,2000);"
execute("START TRANSACTION;" + marker + run17 + "ROLLBACK;")
assert execute("SELECT COUNT(*) FROM character_settings WHERE guid=17;") == "0"
assert execute("SELECT COUNT(*) FROM naxx_challenge_run WHERE guid=17;") == "0"
execute("START TRANSACTION;" + marker + run17 + """
INSERT INTO naxx_challenge_rule
(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount)
VALUES (17,'slow-xp',1,1056964608,0,1);
INSERT INTO character_settings VALUES (17,'mod-challenge-modes','0 0 0 0 1 0 0 0');
COMMIT;""")
execute("UPDATE character_settings SET data='0' WHERE guid=17 AND source='mod-challenge-modes';")
assert execute("SELECT COUNT(*) FROM character_settings WHERE guid=17 AND source='naxx-challenge-enrolled';") == "1"
assert execute("SELECT COUNT(*) FROM naxx_challenge_rule WHERE guid=17 AND status='active';") == "1"
execute(marker, 1062)
assert execute("SELECT COUNT(*) FROM character_settings WHERE guid=8 AND source='naxx-challenge-enrolled';") == "0"
assert execute("SELECT data FROM character_settings WHERE guid=8 AND source='unrelated';") == "42"
# Reproduce the missing-run case on a separate marker-only fixture.
execute("INSERT INTO character_settings VALUES (18,'naxx-challenge-enrolled','1');")
assert execute("SELECT COUNT(*) FROM naxx_challenge_run WHERE guid=18;") == "0"
assert execute("SELECT COUNT(*) FROM character_settings WHERE guid=18 AND source='naxx-challenge-enrolled';") == "1"
assert execute("""
SELECT COUNT(*),SUM(engine='InnoDB') FROM information_schema.tables
WHERE table_schema=DATABASE() AND table_name IN
('naxx_challenge_run','naxx_challenge_rule','naxx_challenge_milestone',
'naxx_challenge_reward_claim','naxx_challenge_hardcore_death',
'naxx_challenge_semi_pending','naxx_challenge_semi_pending_item');
""") == "7\t7"
assert execute("""
SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND
(table_name='naxx_challenge_run' AND column_name IN ('guid','schema_version','activated_at')
OR table_name='naxx_challenge_rule' AND column_name IN ('guid','rule_id','handler_version','xp_multiplier_bits','disable_level','item_reward_amount','status','ended_at')
OR table_name='naxx_challenge_milestone' AND column_name IN ('guid','rule_id','level','reward_kind','reward_value')
OR table_name='naxx_challenge_reward_claim' AND column_name IN ('guid','rule_id','level','reward_kind','claimed_at')
OR table_name='naxx_challenge_hardcore_death' AND column_name IN ('guid','rule_id','death_level','died_at')
OR table_name='naxx_challenge_semi_pending' AND column_name IN ('guid','rule_id','died_at')
OR table_name='naxx_challenge_semi_pending_item' AND column_name IN ('guid','item_guid'));
""") == "30"
print("PASS: enrollment marker atomicity, mirror independence, missing-run detection inputs and schema presence")
