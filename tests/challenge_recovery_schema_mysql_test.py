"""Stage 4 isolated SQL fixture; no live writer or native resurrection."""
from challenge_pricing_schema_mysql_test import execute, ROOT

# Preserve all existing Stage 2 and 3 records across additive migration.
tables = ("naxx_challenge_run", "naxx_challenge_rule", "naxx_challenge_hardcore_death",
          "naxx_challenge_reward_claim", "character_settings",
          "naxx_challenge_cost_profile", "naxx_challenge_cost_override",
          "naxx_challenge_payment_attempt")
before = {t: execute(f"SELECT * FROM {t} ORDER BY 1,2;") for t in tables}
schema = (ROOT / "development/stage-04/character_recovery_schema.sql").read_text()
execute(schema)
execute(schema)
for t in tables:
    assert execute(f"SELECT * FROM {t} ORDER BY 1,2;") == before[t], t
assert execute("SELECT COUNT(*) FROM naxx_challenge_hardcore_recovery;") == "0"

# IDs outside the existing Stage 2/3 fixtures. Current character level is
# deliberately different from recorded death level; never use it as evidence.
execute("""
INSERT INTO characters (guid,level) VALUES (401,60),(402,1),(403,60),(404,60),(405,60);
INSERT INTO naxx_challenge_run VALUES (401,1,1000),(402,1,1000),(403,1,1000),(404,1,1000),(405,1,1000);
INSERT INTO naxx_challenge_rule
(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount,status,ended_at)
VALUES (401,'hardcore',1,1065353216,0,1,'failed',1100),
       (401,'slow-xp',1,1056964608,0,1,'active',NULL),
       (402,'hardcore',1,1065353216,0,1,'failed',1100),
       (403,'hardcore',1,1065353216,0,1,'failed',1100),
       (404,'hardcore',1,1065353216,0,1,'completed',1100),
       (405,'hardcore',1,1065353216,0,1,'failed',1100);
INSERT INTO naxx_challenge_hardcore_death VALUES
(401,'hardcore',10,1100),(402,'hardcore',11,1100),(405,'hardcore',60,1100);
""")
# Fixture-only conditional writes. A successful SQL execution with zero
# affected rows does not authorize any resurrection. Live caller must
# establish exact ownership, ghost/NPC confirmation and durable receipt.
def accept(guid, level, died, accepted=1200):
    return f"""
INSERT INTO naxx_challenge_hardcore_recovery
(guid,death_level,died_at,accepted_at,phase,delivered_at)
SELECT d.guid,d.death_level,d.died_at,{accepted},1,NULL
FROM naxx_challenge_hardcore_death d
JOIN naxx_challenge_rule r ON r.guid=d.guid AND r.rule_id=d.rule_id
WHERE d.guid={guid} AND d.rule_id='hardcore' AND r.status='failed'
AND r.ended_at=d.died_at AND d.death_level>=11
AND d.death_level={level} AND d.died_at={died}
AND {accepted}>=d.died_at;
"""
for guid, level, died in [(401,10,1100),(403,60,1100),(404,60,1100),(402,12,1100),(402,11,1101)]:
    execute(accept(guid,level,died))
execute(accept(402,11,1100,1099))
assert execute("SELECT COUNT(*) FROM naxx_challenge_hardcore_recovery;") == "0"
execute("START TRANSACTION;" + accept(402,11,1100) + "ROLLBACK;")
assert execute("SELECT COUNT(*) FROM naxx_challenge_hardcore_recovery;") == "0"
execute(accept(402,11,1100))
assert execute("SELECT death_level,died_at,accepted_at,phase,delivered_at FROM naxx_challenge_hardcore_recovery WHERE guid=402;") == "11\t1100\t1200\t1\tNULL"
execute(accept(402,11,1100,1250),1062)
execute("INSERT INTO naxx_challenge_hardcore_recovery VALUES (403,60,1100,1200,1,NULL);",1452)
execute("INSERT INTO naxx_challenge_hardcore_recovery VALUES (401,10,1100,1200,1,NULL);",3819)
execute("UPDATE naxx_challenge_hardcore_recovery SET phase=2 WHERE guid=402;",3819)
execute("UPDATE naxx_challenge_hardcore_recovery SET delivered_at=1300 WHERE guid=402;",3819)
execute("UPDATE naxx_challenge_hardcore_recovery SET phase=2,delivered_at=1199 WHERE guid=402;",3819)
# Simulated delivery receipt only; the fixture cannot prove native resurrection.
delivery = """
UPDATE naxx_challenge_hardcore_recovery h
JOIN naxx_challenge_hardcore_death d ON d.guid=h.guid
JOIN naxx_challenge_rule r ON r.guid=d.guid AND r.rule_id=d.rule_id
SET h.phase=2,h.delivered_at=1300
WHERE h.guid=402 AND h.phase=1 AND h.delivered_at IS NULL
AND h.accepted_at=1200 AND h.death_level=d.death_level AND h.died_at=d.died_at
AND r.status='failed' AND r.ended_at=d.died_at;
"""
execute("START TRANSACTION;" + delivery + "ROLLBACK;")
assert execute("SELECT phase,delivered_at FROM naxx_challenge_hardcore_recovery WHERE guid=402;") == "1\tNULL"
execute(delivery.replace("h.accepted_at=1200","h.accepted_at=1201"))
assert execute("SELECT phase FROM naxx_challenge_hardcore_recovery WHERE guid=402;") == "1"
execute(delivery)
execute(delivery.replace("1300","1400"))
assert execute("SELECT phase,delivered_at FROM naxx_challenge_hardcore_recovery WHERE guid=402;") == "2\t1300"
assert execute("SELECT status,ended_at FROM naxx_challenge_rule WHERE guid=402;") == "failed\t1100"
assert execute("SELECT status FROM naxx_challenge_rule WHERE guid=401 AND rule_id='slow-xp';") == "active"
assert execute("SELECT death_level,died_at FROM naxx_challenge_hardcore_death WHERE guid=402;") == "11\t1100"
# FK does not prove the repeated identity. Demonstrate detectable corruption,
# not permission to reconcile or grant a recovery from it.
execute("INSERT INTO naxx_challenge_hardcore_recovery VALUES (405,59,1100,1200,1,NULL);")
assert execute("""
SELECT COUNT(*) FROM naxx_challenge_hardcore_recovery h
JOIN naxx_challenge_hardcore_death d ON d.guid=h.guid
WHERE h.death_level<>d.death_level OR h.died_at<>d.died_at;
""") == "1"
print("PASS: additive Hardcore recovery receipt, recorded threshold, guarded transitions, rollback, replay and identity mismatch detection")
