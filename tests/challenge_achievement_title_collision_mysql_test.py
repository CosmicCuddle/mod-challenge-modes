"""Exact read-only candidate collision SQL on disposable GitHub-hosted MySQL."""
import os
import subprocess
from pathlib import Path
if os.environ.get("GITHUB_ACTIONS") != "true" or os.environ.get("RUNNER_ENVIRONMENT") != "github-hosted":
    raise SystemExit("Refuse non-hosted fixture execution")
ROOT = Path(__file__).resolve().parents[1]
DB = "naxx_challenge_title_collision_ci"
def execute(sql, database=None):
    args = ["mysql", "--user=root", "--host=localhost", "--batch", "--skip-column-names"]
    if database is not None:
        args.append(database)
    return subprocess.run(args,input=sql,text=True,capture_output=True,check=True).stdout.strip()

execute("CREATE DATABASE " + DB + ";")
execute("""
CREATE TABLE characters(guid INT UNSIGNED PRIMARY KEY, chosenTitle INT UNSIGNED NOT NULL, knownTitles LONGTEXT);
CREATE TABLE character_achievement(guid INT UNSIGNED,achievement SMALLINT UNSIGNED,PRIMARY KEY(guid,achievement));
CREATE TABLE character_achievement_offline_updates(guid INT UNSIGNED,update_type TINYINT UNSIGNED,arg1 INT UNSIGNED,arg2 INT UNSIGNED,arg3 INT UNSIGNED);
CREATE TABLE character_achievement_progress(guid INT UNSIGNED,criteria SMALLINT UNSIGNED,PRIMARY KEY(guid,criteria));
INSERT INTO characters VALUES
 (1,0,'0 0 0 0 0 0 '),
 (2,143,'0 0 0 0 32768 0 '),
 (3,144,'0 0 0 0 65536 0'),
 (4,0,'0 0 0 0 131072 0 '),
 (5,0,'0 0 0 0 229376 0 '),
 (6,145,'0 0 0 0 0 0 '),
 (7,178,'0 0 0 0 0 32768 '),
 (8,0,'0 0 0 32768 0 0 '),
 (9,0,NULL),(10,0,''),(11,0,'0 0 0 0 4294967296 0'),
 (12,0,'0 0 0 0 -1 0'),(13,0,'0 0 0 0 0'),(14,0,'0 0 0 0 0 0 0'),
 (15,0,'0 0 0 0  0 0'),(16,0,'4294967296 0 0 0 0 0'),
 (17,0,'4294967295 0 0 0 4294967295 4294967295');
INSERT INTO character_achievement VALUES (1,6300),(2,6302),(3,11);
INSERT INTO character_achievement_offline_updates VALUES
 (1,1,6301,NULL,NULL),(2,1,11,6300,NULL),(3,2,8,6302,NULL);
INSERT INTO character_achievement_progress VALUES (1,6302);
""", DB)
tables=("characters","character_achievement","character_achievement_offline_updates","character_achievement_progress")
before={t:execute(f"SELECT * FROM {t} ORDER BY 1;", DB) for t in tables}
sql=(ROOT/"development/stage-04/hardcore-achievement-title-character-readonly-export.sql").read_text()
output=execute("START TRANSACTION READ ONLY;\n"+sql+"\nCOMMIT;", DB)
counts={name:int(count) for name,count in (line.split("\t") for line in output.splitlines())}
assert counts=={
 "characters_total":17,"title_mask_unclassified":8,
 "known_title_bit_143":3,"known_title_bit_144":3,"known_title_bit_145":3,
 "chosen_title_bit_143_145":3,"completed_achievement_candidates":2,
 "queued_direct_achievement_candidates":1,"other_offline_numeric_candidates":1,
},counts
assert all(execute(f"SELECT * FROM {t} ORDER BY 1;", DB)==v for t,v in before.items())
print("PASS: aggregate title-bit/achievement collisions, malformed masks, distinct criterion namespace and read-only row parity")


# Expanded catalogue: every proposed ID, not an inclusive range. Retain the
# original level-only test above as an independent regression.
import json
proposal=json.loads((ROOT/"development/stage-04/hardcore-achievement-catalogue-proposal.json").read_text())
ids=[e["id"] for e in proposal["levels"]+proposal["raids"]]
assert len(ids)==len(set(ids))==28
outside=[6303,6309,6335]
execute("INSERT INTO character_achievement VALUES "+",".join(f"({100+i},{v})" for i,v in enumerate(ids+outside))+";",DB)
execute("INSERT INTO character_achievement_offline_updates VALUES "+",".join(
    f"({100+i},1,{v},NULL,NULL),({200+i},2,8,{v},NULL),({300+i},2,8,NULL,{v})"
    for i,v in enumerate(ids+outside))+";",DB)
execute("INSERT INTO character_achievement_progress VALUES "+",".join(f"({100+i},{v})" for i,v in enumerate(ids))+";",DB)
before={t:execute(f"SELECT * FROM {t} ORDER BY 1;",DB) for t in tables}
sql=(ROOT/"development/stage-04/hardcore-full-catalogue-character-readonly-export.sql").read_text()
out=execute("START TRANSACTION READ ONLY;\n"+sql+"\nCOMMIT;",DB)
counts={name:int(count) for name,count in (line.split("\t") for line in out.splitlines())}
assert counts=={
 "characters_total":17,"title_mask_unclassified":8,
 "known_title_bit_143":3,"known_title_bit_144":3,"known_title_bit_145":3,
 "chosen_title_bit_143_145":3,"completed_achievement_candidates":30,
 "queued_direct_achievement_candidates":29,"other_offline_numeric_candidates":57,
},counts
assert all(execute(f"SELECT * FROM {t} ORDER BY 1;",DB)==v for t,v in before.items())
print("PASS: all 28 candidate achievement IDs, reserved gaps excluded, character collision checks read-only")

# Independent synthetic world schema with only the pinned columns used by
# the query. This is not evidence of the owner's installed schema.
WORLD="naxx_challenge_world_collision_ci"
execute("CREATE DATABASE "+WORLD+";")
schemas={
 "achievement_dbc":["ID","Supercedes","Shares_Criteria"],
 "achievement_criteria_dbc":["ID","Achievement_Id","Type","Asset_Id"],
 "achievement_reward":["ID","TitleA","TitleH"],
 "achievement_reward_locale":["ID"],
 "chartitles_dbc":["ID","Mask_ID"],
 "quest_template":["ID","RewardTitle"],
 "conditions":["SourceEntry","ConditionValue1","ConditionValue2","ConditionValue3"],
 "smart_scripts":[f"{prefix}_param{i}" for prefix in ("event","action") for i in range(1,7)]
}
for table,columns in schemas.items():
    execute(f"CREATE TABLE {table} ("+",".join(f"`{c}` INT NOT NULL DEFAULT 0" for c in columns)+");",WORLD)

def add(table,column,values):
    execute(f"INSERT INTO {table} (`{column}`) VALUES "+",".join(f"({v})" for v in values)+";",WORLD)

for col in schemas["achievement_dbc"]:
    add("achievement_dbc",col,ids+outside)
add("achievement_criteria_dbc","Achievement_Id",ids+outside)
add("achievement_criteria_dbc","ID",ids) # separate namespace
execute("INSERT INTO achievement_criteria_dbc (Type,Asset_Id) VALUES "+",".join(f"(8,{v}),(0,{v})" for v in ids+outside)+";",WORLD)
for table in ("achievement_reward","achievement_reward_locale"):
    add(table,"ID",ids+outside)
for col in ("TitleA","TitleH"):
    add("achievement_reward",col,[178,179,180,181])
add("chartitles_dbc","ID",[178,179,180,181])
add("chartitles_dbc","Mask_ID",[143,144,145,146])
add("quest_template","RewardTitle",[178,179,180,181])
for table in ("conditions","smart_scripts"):
    for col in schemas[table]:
        add(table,col,ids+outside)
def snapshot():
    return {t:execute(f"SELECT * FROM {t} ORDER BY "+",".join(str(i+1) for i in range(len(cols)))+";",WORLD) for t,cols in schemas.items()}
before=snapshot()
sql=(ROOT/"development/stage-04/hardcore-full-catalogue-reference-readonly-export.sql").read_text()
out=execute("START TRANSACTION READ ONLY;\n"+sql+"\nCOMMIT;",WORLD)
counts={name:int(count) for name,count in (line.split("\t") for line in out.splitlines())}
assert counts=={
 "achievement_dbc":84,"achievement_criteria_dbc":56,"achievement_reward":34,
 "achievement_reward_locale":28,"chartitles_dbc":6,"quest_template":3,
 "conditions_numeric_candidates":112,"smart_scripts_numeric_candidates":336,
},counts
assert snapshot()==before
print("PASS: all 28 candidate IDs across eight world collision screens, unrelated criteria/gaps excluded, no rows changed")
