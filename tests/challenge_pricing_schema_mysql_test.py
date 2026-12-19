"""Run after Stage 2 schema tests on the same disposable CI database only."""
from challenge_schema_mysql_test import execute, ROOT

# The imported Stage 2 fixture creates a fresh database, runs its regression
# suite and refuses to operate if that database already exists.
legacy_before = execute("SELECT guid,schema_version,activated_at FROM naxx_challenge_run ORDER BY guid;")
settings_before = execute("SELECT guid,source,data FROM character_settings ORDER BY guid,source;")
rules_before = execute("SELECT guid,rule_id,status FROM naxx_challenge_rule ORDER BY guid,rule_id;")
schema = (ROOT / "development/stage-03/character_pricing_schema.sql").read_text()
execute(schema)
execute(schema)
assert execute("SELECT guid,schema_version,activated_at FROM naxx_challenge_run ORDER BY guid;") == legacy_before
assert execute("SELECT guid,source,data FROM character_settings ORDER BY guid,source;") == settings_before
assert execute("SELECT guid,rule_id,status FROM naxx_challenge_rule ORDER BY guid,rule_id;") == rules_before
assert execute("SELECT COUNT(*) FROM naxx_challenge_cost_profile;") == "0"

enroll = """
INSERT INTO naxx_challenge_run VALUES (101,2,3000);
INSERT INTO naxx_challenge_rule
(guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount)
VALUES (101,'cost-of-living',1,1065353216,0,1),(101,'slow-xp',1,1056964608,0,1);
INSERT INTO naxx_challenge_cost_profile VALUES (101,'cost-of-living',10,10,12,8,6,8,8);
INSERT INTO character_settings VALUES (101,'naxx-challenge-enrolled','1');
"""
execute("START TRANSACTION;" + enroll + "ROLLBACK;")
assert execute("SELECT COUNT(*) FROM naxx_challenge_run WHERE guid=101;") == "0"
assert execute("SELECT COUNT(*) FROM naxx_challenge_cost_profile WHERE guid=101;") == "0"
assert execute("SELECT COUNT(*) FROM character_settings WHERE guid=101;") == "0"
execute("START TRANSACTION;" + enroll + "COMMIT;")
assert execute("SELECT riding_quarters,mount_quarters,class_quarters,profession_quarters,vendor_quarters,flight_quarters,repair_quarters FROM naxx_challenge_cost_profile WHERE guid=101;") == "10\t10\t12\t8\t6\t8\t8"
execute("INSERT INTO naxx_challenge_cost_profile VALUES (101,'cost-of-living',4,4,4,4,4,4,4);", 1062)
execute("INSERT INTO naxx_challenge_cost_profile VALUES (102,'cost-of-living',4,4,4,4,4,4,4);", 1452)
execute("UPDATE naxx_challenge_cost_profile SET mount_quarters=3 WHERE guid=101;", 3819)
execute("UPDATE naxx_challenge_cost_profile SET repair_quarters=21 WHERE guid=101;", 3819)
execute("UPDATE naxx_challenge_cost_profile SET rule_id='slow-xp' WHERE guid=101;", 3819)
# Other rules' lifecycle changes must not rewrite the captured profile.
execute("UPDATE naxx_challenge_rule SET status='completed',ended_at=3100 WHERE guid=101 AND rule_id='slow-xp';")
assert execute("SELECT riding_quarters,mount_quarters,class_quarters,profession_quarters,vendor_quarters,flight_quarters,repair_quarters FROM naxx_challenge_cost_profile WHERE guid=101;") == "10\t10\t12\t8\t6\t8\t8"
# Missing-profile input is observable and must not be read as a neutral rate.
execute("INSERT INTO naxx_challenge_run VALUES (103,2,3000); INSERT INTO naxx_challenge_rule (guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount) VALUES (103,'cost-of-living',1,1065353216,0,1);")
assert execute("SELECT h.schema_version,p.guid FROM naxx_challenge_run h LEFT JOIN naxx_challenge_cost_profile p ON p.guid=h.guid WHERE h.guid=103;") == "2\tNULL"
assert execute("SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='naxx_challenge_cost_profile';") == "9"
print("PASS: additive pricing schema, v1 preservation, atomic profile creation, constraints and independent lifecycle")

# Version 3 uses copied override rows, not mutable global configuration.
versioned = """
INSERT INTO naxx_challenge_run VALUES (104,3,3000);
INSERT INTO naxx_challenge_rule (guid,rule_id,handler_version,xp_multiplier_bits,disable_level,item_reward_amount) VALUES (104,'cost-of-living',1,1065353216,0,1);
INSERT INTO naxx_challenge_cost_profile VALUES (104,'cost-of-living',10,10,12,8,6,8,8);
INSERT INTO naxx_challenge_cost_override VALUES (104,7,2,1,101,200,0,'Reviewed riding'),(104,7,2,2,101,200,1,'Reviewed mount');
"""
execute("START TRANSACTION;" + versioned + "ROLLBACK;")
assert execute("SELECT COUNT(*) FROM naxx_challenge_cost_override WHERE guid=104;") == "0"
assert execute("SELECT COUNT(*) FROM naxx_challenge_run WHERE guid=104;") == "0"
execute("START TRANSACTION;" + versioned + "COMMIT;")
assert execute("SELECT revision,entry_count,offer_kind,npc_entry,offer_id,category,reason FROM naxx_challenge_cost_override WHERE guid=104 ORDER BY offer_kind;") == "7\t2\t1\t101\t200\t0\tReviewed riding\n7\t2\t2\t101\t200\t1\tReviewed mount"
assert execute("SELECT COUNT(*) FROM naxx_challenge_cost_override WHERE guid=101;") == "0"
execute("INSERT INTO naxx_challenge_cost_override VALUES (104,7,2,1,101,200,2,'Duplicate');", 1062)
execute("INSERT INTO naxx_challenge_cost_override VALUES (105,7,1,1,101,200,0,'Orphan');", 1452)
execute("INSERT INTO naxx_challenge_cost_override VALUES (104,7,2,1,3690,90068,0,'Fixed rite');", 3819)
execute("INSERT INTO naxx_challenge_cost_override VALUES (104,7,2,2,101,201,2,'Wrong category');", 3819)
execute("INSERT INTO naxx_challenge_cost_override VALUES (104,0,2,2,101,201,4,'No revision');", 3819)
execute("INSERT INTO naxx_challenge_cost_override VALUES (104,7,129,2,101,201,4,'Too many');", 3819)
execute("INSERT INTO naxx_challenge_cost_override VALUES (104,7,2,2,101,201,4,'');", 3819)
print("PASS: versioned override storage, scoped keys, rollback, protected rite and category constraints")

# Recovery foundation: no service code calls this yet. Separate mysql
# connections simulate durable visibility rather than an in-memory fence.
attempt = """INSERT INTO naxx_challenge_payment_attempt
(guid,service_kind,npc_guid,offer_id,quantity,copper,balance_before,prepared_at)
VALUES (101,1,999,123,2,75,100,3200);"""
execute("START TRANSACTION;" + attempt + "ROLLBACK;")
assert execute("SELECT COUNT(*) FROM naxx_challenge_payment_attempt;") == "0"
execute("START TRANSACTION;" + attempt + "COMMIT;")
assert execute("SELECT service_kind,npc_guid,offer_id,quantity,copper,balance_before,resolution,open_guid FROM naxx_challenge_payment_attempt WHERE guid=101;") == "1\t999\t123\t2\t75\t100\t0\t101"
execute(attempt, 1062)
execute(attempt.replace("101,1,999,123,2,75,100,3200", "101,2,999,123,2,75,100,3200"), 1062)
execute(attempt.replace("101,1,999,123,2,75,100,3200", "103,1,999,123,2,75,100,3200"), 1452)
execute(attempt.replace("101,1,999,123,2,75,100,3200", "104,1,999,123,2,101,100,3200"), 3819)
execute("UPDATE naxx_challenge_payment_attempt SET resolution=1 WHERE guid=101;", 3819)
execute("UPDATE naxx_challenge_payment_attempt SET resolution=1,resolved_at=3199,reviewer_guid=7,review_note='Verified' WHERE guid=101;", 3819)
execute("UPDATE naxx_challenge_payment_attempt SET resolution=1,resolved_at=3300,reviewer_guid=7,review_note=' ' WHERE guid=101;", 3819)
# Simulate a reviewed disposition only; this SQL is a disposable fixture,
# not a production recovery command or proof of the underlying purchase.
execute("UPDATE naxx_challenge_payment_attempt SET resolution=2,resolved_at=3300,reviewer_guid=7,review_note='Fixture evidence' WHERE guid=101 AND resolution=0;")
execute(attempt)
assert execute("SELECT resolution,COALESCE(open_guid,0) FROM naxx_challenge_payment_attempt WHERE guid=101 ORDER BY attempt_id;") == "2\t0\n0\t101"
assert execute("SELECT COUNT(*) FROM naxx_challenge_payment_attempt WHERE open_guid=101;") == "1"
print("PASS: durable payment journal foundation, rollback, cross-service fence, reviewed disposition metadata and retained history")
