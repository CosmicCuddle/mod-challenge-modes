"""Test the startup fixture's refusal gates, without touching MySQL."""
import os
import pathlib
import subprocess
import sys
import tempfile

SCRIPT = pathlib.Path(__file__).resolve().parents[1] / "development/stage-04/ci_realm_startup.py"
# Syntax check actual source without executing or writing bytecode.
compile(SCRIPT.read_text(encoding="utf-8"), str(SCRIPT), "exec")

with tempfile.TemporaryDirectory(prefix="naxx-startup-guards-") as work:
    root = pathlib.Path(work)
    tools = root / "fake-bin"
    tools.mkdir()
    # If a guard regresses, fail without ever invoking a real DB client.
    marker = root / "mysql-called"
    fake = tools / "mysql"
    fake.write_text("#!/bin/sh\nprintf called > \"$NAXX_TEST_MYSQL_MARKER\"\nexit 99\n")
    fake.chmod(0o700)
    workspace = root / "workspace"
    workspace.mkdir()
    clean_env = {k: v for k, v in os.environ.items()
                 if k not in {"GITHUB_ACTIONS", "RUNNER_ENVIRONMENT",
                              "NAXX_STAGE4_STARTUP_FIXTURE", "NAXX_STAGE6_EXPORT_FIXTURE",
                              "GITHUB_WORKSPACE", "PYTHONOPTIMIZE"}}
    clean_env.update(PATH=str(tools)+os.pathsep+os.defpath, NAXX_TEST_MYSQL_MARKER=str(marker))
    hosted = dict(clean_env, GITHUB_ACTIONS="true", RUNNER_ENVIRONMENT="github-hosted",
                  GITHUB_WORKSPACE=str(workspace))
    enabled = dict(hosted, NAXX_STAGE4_STARTUP_FIXTURE="1")

    def refuse(env, message, *, cwd=workspace, optimized=False):
        command = [sys.executable] + (["-O"] if optimized else []) + [str(SCRIPT)]
        proc = subprocess.run(command, cwd=cwd, env=env, capture_output=True, text=True, timeout=10)
        assert proc.returncode != 0 and message in proc.stderr, (proc.returncode, proc.stderr)
        assert not marker.exists(), "DB client was invoked before a guard refused"

    refuse(clean_env, "outside a GitHub-hosted runner")
    refuse(dict(hosted, RUNNER_ENVIRONMENT="self-hosted"), "outside a GitHub-hosted runner")
    refuse(hosted, "not enabled for this run")
    refuse(enabled, "outside the exact runner workspace", cwd=root)
    refuse(enabled, "Python assertions disabled", optimized=True)
    refuse(dict(enabled, NAXX_STAGE6_EXPORT_FIXTURE="invalid"), "Invalid Stage 6 export fixture switch")
    refuse(dict(clean_env, NAXX_STAGE6_EXPORT_FIXTURE="1"), "outside a GitHub-hosted runner")
    realm = workspace / "isolated-realm"
    realm.mkdir()
    (realm / "etc").mkdir()
    refuse(enabled, "reuse a realm configuration or log directory")
    (realm / "etc").rmdir()
    (realm / "logs").mkdir()
    refuse(enabled, "reuse a realm configuration or log directory")
    (realm / "logs").rmdir()
    refuse(enabled, "AssertionError: dbc")
    assert not marker.exists()
print("PASS: startup syntax and ten refusal gates; no database client executed")

# Independent expected image and mirrored-log verification, no realm process.
sys.path.insert(0, str(SCRIPT.parent))
from ci_shrine_export_expectation import expected_bytes, expected_records, verify_export_streams
records = expected_records()
assert expected_bytes().startswith(b"NXC-PRIVATE-IMAGE-1")
assert len(records) > 3
log = "\n".join("private logger: " + line for line in records)
assert verify_export_streams([log]) == 1
assert verify_export_streams(["unrelated", log]) == 1
assert verify_export_streams([log, log]) == 2
for bad in (
    ["unrelated"],
    ["\n".join(records[:-1])],
    [log + "\n" + log],
    ["\n".join([records[0], records[2], records[1], *records[3:]])],
    ["\n".join([records[0], records[1][:-1] + ("1" if records[1].endswith("0") else "0"), *records[2:]])],
    [log, "\n".join(records[:-1])],
):
    try:
        verify_export_streams(bad)
    except ValueError:
        pass
    else:
        raise AssertionError("Invalid startup export stream accepted")
print("PASS: independent Stage 6 startup export expectation and malformed log refusal")
