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
