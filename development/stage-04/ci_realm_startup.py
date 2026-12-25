"""Hosted GitHub runner only. Fresh loopback databases, no production data."""
import os
import pathlib
import re
import secrets
import shutil
import signal
import socket
import subprocess
import time

if not __debug__:
    raise SystemExit("Refusing to run with Python assertions disabled.")
if os.environ.get("GITHUB_ACTIONS") != "true" or os.environ.get("RUNNER_ENVIRONMENT") != "github-hosted":
    raise SystemExit("Refusing to create a realm outside a GitHub-hosted runner.")
if os.environ.get("NAXX_STAGE4_STARTUP_FIXTURE") != "1":
    raise SystemExit("Stage 4 disposable startup is not enabled for this run.")
export_mode = os.environ.get("NAXX_STAGE6_EXPORT_FIXTURE", "0")
if export_mode not in ("0", "1"):
    raise SystemExit("Invalid Stage 6 export fixture switch.")
stage6_export = export_mode == "1"
from ci_shrine_export_expectation import CONFIG as shrine_config, verify_export_streams
root = pathlib.Path(os.environ["GITHUB_WORKSPACE"]).resolve()
if pathlib.Path.cwd().resolve() != root:
    raise SystemExit("Refusing to run outside the exact runner workspace.")
realm = root / "isolated-realm"
etc = realm / "etc"
core = root / "core"
build = root / "full-build"
data = realm / "data"
# Only the staged client data may exist here before this one-shot fixture.
if realm.is_symlink() or any(p.exists() or p.is_symlink() for p in (etc, realm / "logs")):
    raise SystemExit("Refusing to reuse a realm configuration or log directory.")
schemas = ("acore_auth", "acore_world", "acore_characters", "acore_playerbots")
user = "naxx_stage4_ci"
password = secrets.token_hex(24)
print("::add-mask::" + password, flush=True)
env = {k: v for k, v in os.environ.items() if not k.startswith("AC_")}
env["MYSQL_PWD"] = "root"

def mysql(sql, database=None, admin=False):
    localenv = env.copy()
    if not admin:
        localenv["MYSQL_PWD"] = password
    args = ["mysql", "--no-defaults", "--protocol=tcp", "--host=127.0.0.1", "--port=3306",
            "--user=" + ("root" if admin else user), "--batch", "--skip-column-names"]
    if database:
        assert database in schemas
        args.append(database)
    return subprocess.run(args, input=sql, text=True, capture_output=True,
                          check=True, env=localenv).stdout.strip()

def configure(src, dest, values):
    raw = src.read_text(encoding="utf-8-sig")
    for key, value in values.items():
        pattern = r"(?m)^[ \t]*" + re.escape(key) + r"[ \t]*=.*$"
        replacement = key + " = " + value
        raw, count = re.subn(pattern, lambda _: replacement, raw)
        if count > 1:
            raise RuntimeError("Duplicate config key " + key)
        if not count:
            raw += "\n" + replacement + "\n"
    dest.write_text(raw, encoding="utf-8")

def executable(name):
    candidates = [p for p in build.rglob(name) if p.is_file() and os.access(p, os.X_OK)]
    assert len(candidates) == 1, candidates
    return candidates[0]

for name in ("dbc", "maps", "vmaps", "mmaps"):
    assert (data / name).is_dir() and any((data / name).iterdir()), name
assert (data / "dbc/Map.dbc").is_file()
assert not mysql("SELECT SCHEMA_NAME FROM information_schema.SCHEMATA WHERE SCHEMA_NAME IN (" +
                 ",".join("'" + s + "'" for s in schemas) + ");", admin=True), "Database already exists"
assert not mysql("SELECT User FROM mysql.user WHERE User='naxx_stage4_ci';", admin=True), "Account already exists"
# Fixed standard schema names only on this disposable runner, so SQL that
# references core's default schema names cannot escape to a real realm.
mysql("CREATE USER 'naxx_stage4_ci'@'127.0.0.1' IDENTIFIED BY '" + password + "';\n" +
      "\n".join("CREATE DATABASE " + s + " CHARACTER SET utf8mb4;\nGRANT ALL PRIVILEGES ON " +
                s + ".* TO 'naxx_stage4_ci'@'127.0.0.1';" for s in schemas), admin=True)
etc.mkdir(parents=True, exist_ok=True)
(etc / "modules").mkdir(exist_ok=True)
logs = realm / "logs"
logs.mkdir(exist_ok=True)
connections = {key + "DatabaseInfo": '"127.0.0.1;3306;' + user + ";" + password + ";" + schema + '"'
               for key, schema in zip(("Login", "World", "Character", "Playerbots"), schemas)}
common = {k: v for k, v in connections.items() if k != "PlayerbotsDatabaseInfo"}
common.update({"SourceDirectory": '"' + str(core) + '"', "LogsDir": '"' + str(logs) + '"',
               "Updates.AutoSetup": "1", "Updates.EnableDatabases": "7"})
dbconf = etc / "dbimport.conf"
configure(core / "src/tools/dbimport/dbimport.conf.dist", dbconf,
          dict(common, **{"Updates.AllowedModules": '"all"'}))
with (logs / "dbimport.stdout").open("w") as output:
    subprocess.run([str(executable("dbimport")), "-c", str(dbconf)], cwd=realm,
                   stdout=output, stderr=subprocess.STDOUT, env=env, check=True, timeout=1800)
# Verify the compatibility import retained every message and both Spanish locales.
assert mysql("SELECT COUNT(*) FROM acore_string WHERE entry BETWEEN 100000 AND 100009;", schemas[1]) == "10"
assert mysql("SELECT COUNT(*) FROM acore_string_locale WHERE entry BETWEEN 100000 AND 100009 AND locale='esES';", schemas[1]) == "10"
assert mysql("SELECT COUNT(*) FROM acore_string_locale WHERE entry BETWEEN 100000 AND 100009 AND locale='esMX';", schemas[1]) == "10"
print("PASS: Individual XP normalized locale import (10 messages, 20 translations)", flush=True)
assert mysql("SELECT COUNT(*) FROM characters;", schemas[2]) == "0"
# All additive schemas are applied only to this fresh disposable database.
development = core / "modules/mod-challenge-modes/development"
for relative in ("stage-02/character_schema.sql", "stage-03/character_pricing_schema.sql",
                 "stage-04/character_recovery_schema.sql", "stage-04/character_milestone_schema.sql"):
    mysql((development / relative).read_text(), schemas[2])
challenge_tables = (
    "naxx_challenge_run", "naxx_challenge_rule", "naxx_challenge_milestone",
    "naxx_challenge_reward_claim", "naxx_challenge_hardcore_death",
    "naxx_challenge_semi_pending", "naxx_challenge_semi_pending_item",
    "naxx_challenge_cost_profile", "naxx_challenge_cost_override", "naxx_challenge_payment_attempt",
    "naxx_challenge_hardcore_recovery", "naxx_challenge_level_evidence", "naxx_challenge_raid_evidence",
)
assert mysql("SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() "
             "AND engine='InnoDB' AND table_name IN (" +
             ",".join("'" + t + "'" for t in challenge_tables) + ");", schemas[2]) == "13"
def assert_empty_challenge_tables():
    for table in challenge_tables:
        assert mysql("SELECT COUNT(*) FROM " + table + ";", schemas[2]) == "0", table
assert_empty_challenge_tables()
print("PASS: thirteen disposable Stage 2–4 challenge tables present and empty", flush=True)
# Explicit, local-only test realm, no manual account creation or random-bot autologin.
# Playerbots may initialize its own synthetic AddClass account pool.
mysql("UPDATE realmlist SET name='Naxx Stage 4 CI',address='127.0.0.1',localAddress='127.0.0.1',port=18085 WHERE id=1;", schemas[0])
assert mysql("SELECT COUNT(*) FROM realmlist WHERE id=1 AND port=18085;", schemas[0]) == "1"
module_files = {}
for src in (core / "modules").glob("*/conf/*.conf.dist"):
    if src.name in module_files:
        raise RuntimeError("Duplicate module config basename " + src.name)
    module_files[src.name] = src
for name, src in module_files.items():
    shutil.copyfile(src, etc / "modules" / name)
    shutil.copyfile(src, etc / "modules" / name.removesuffix(".dist"))
world = etc / "worldserver.conf"
values = dict(common, **{"Updates.EnableDatabases": "0", "DataDir": '"' + str(data) + '"',
    "BindIP": '"127.0.0.1"', "WorldServerPort": "18085", "SOAP.Enabled": "0",
    "Ra.Enable": "0", "Console.Enable": "0", "EnablePlayerSettings": "1", "MaxPlayerLevel": "60",
    "ChallengeModes.Enable": "1", "ChallengeModes.DevelopmentSnapshotRead": "1" if stage6_export else "0"})
configure(core / "src/server/apps/worldserver/worldserver.conf.dist", world, values)
# Modify loaded module configs, rather than relying on precedence of duplicate
# settings in the world config.
for name, src in module_files.items():
    dest = etc / "modules" / name.removesuffix(".dist")
    raw = src.read_text(encoding="utf-8-sig")
    options = {"ChallengeModes.Enable": "1", "ChallengeModes.DevelopmentSnapshotRead": "0",
               "PlayerbotsDatabaseInfo": connections["PlayerbotsDatabaseInfo"],
               "Playerbots.Enabled": "1", "Playerbots.RandomBotAutologin": "0",
               "Playerbots.MinRandomBots": "0", "Playerbots.MaxRandomBots": "0",
               "Playerbots.RandomBotAccountCount": "0"}
    selected = {k: v for k, v in options.items() if re.search(r"(?m)^[ \t]*" + re.escape(k) + r"[ \t]*=", raw)}
    if "challenge" in name.lower():
        selected.update({
            "ChallengeModes.DevelopmentSnapshotRead": "0",
            "ChallengeModes.DevelopmentLevelLedgerDiagnostic": "0",
            "ChallengeModes.DevelopmentBoonRepairDiagnostic": "0",
            "ChallengeModes.DevelopmentBoonDurabilityDiagnostic": "0",
            "ChallengeModes.DevelopmentBoonReputationDiagnostic": "0",
            "ChallengeModes.DevelopmentShrinePreview": "0",
            "ChallengeModes.DevelopmentShrineExport": "0",
        })
        if stage6_export:
            # Only this fresh, loopback fixture. No approved checkpoint,
            # client account or activated challenge.
            selected.update(shrine_config)
    configure(src, dest, selected)
assert any("playerbots" in k.lower() for k in module_files)
assert any("challenge" in k.lower() for k in module_files)
out = logs / "worldserver.stdout"
with out.open("w") as stream:
    # The core console appender uses stdio without fflush; redirected stdout
    # may retain the readiness lines until shutdown. Line-buffer it and also
    # inspect the core file appender, which flushes every message.
    proc = subprocess.Popen(["stdbuf", "-oL", "-eL", str(executable("worldserver")), "-c", str(world)], cwd=realm,
                            stdout=stream, stderr=subprocess.STDOUT, env=env)
    try:
        end = time.monotonic() + 1800
        while time.monotonic() < end:
            if proc.poll() is not None:
                raise RuntimeError("Worldserver exited before startup: " + str(proc.returncode))
            log = out.read_text(errors="replace")
            server_log = logs / "Server.log"
            if server_log.is_file():
                log += "\n" + server_log.read_text(errors="replace")
            if "(worldserver-daemon) ready..." in log and "Naxxramas Challenge Modes persistent schema ready" in log:
                time.sleep(10)
                if proc.poll() is not None:
                    raise RuntimeError("Worldserver exited after startup")
                # A live local listener confirms the process is accepting TCP.
                # This does not establish login or gameplay success.
                with socket.create_connection(("127.0.0.1", 18085), timeout=5):
                    pass
                assert_empty_challenge_tables()
                print("PASS: disposable worldserver startup, challenge schema readiness and loopback listener", flush=True)
                break
            time.sleep(5)
        else:
            raise RuntimeError("Timed out waiting for world and challenge startup")
    finally:
        if proc.poll() is None:
            proc.send_signal(signal.SIGINT)
            try:
                proc.wait(timeout=90)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
                raise RuntimeError("Disposable worldserver failed graceful shutdown")
assert proc.returncode == 0, proc.returncode
assert_empty_challenge_tables()
if stage6_export:
    # Read after graceful shutdown, so console buffering is not mistaken
    # for a missing record. Do not combine mirrored streams into one.
    streams = [out.read_text(errors="replace")]
    server_log = logs / "Server.log"
    if server_log.is_file():
        streams.append(server_log.read_text(errors="replace"))
    verified = verify_export_streams(streams)
    assert mysql("SELECT COUNT(*) FROM characters;", schemas[2]) == "0"
    print(f"PASS: actual native catalogue export matches independent fixture in {verified} log stream(s); no character or challenge rows", flush=True)
print("PASS: disposable worldserver stopped cleanly; no client gameplay tested", flush=True)
