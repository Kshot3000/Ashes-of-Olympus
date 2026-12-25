#!/usr/bin/env bash
# Run automation tests with no graphics and judge by the JSON report, not the
# process exit code. Fails if any test failed or if no tests ran.
# Set UE to the engine folder, e.g. UE="D:/Epic/UE_5.9".
set -uo pipefail

if [ -z "${UE:-}" ]; then
  echo "test.sh: UE is not set. Example: UE=\"D:/Epic/UE_5.9\" bash scripts/test.sh" >&2
  exit 2
fi

ROOT="$(pwd -W)"
PROJECT="$ROOT/AshesOfOlympus.uproject"
REPORT_DIR="$ROOT/reports/tests"
# Prefix of our own tests only; a bare "Ashes" also matches engine tests.
TEST_FILTER="${TEST_FILTER:-System.Ashes}"

# Build first so a changed test is actually recompiled before it runs.
bash scripts/build.sh || exit 1

rm -rf "$REPORT_DIR"

"$UE/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PROJECT" \
  -ExecCmds="Automation RunTest $TEST_FILTER;Quit" \
  -unattended -nullrhi -nosplash \
  -ReportExportPath="$REPORT_DIR" -log

# The exit code above is deliberately ignored: the JSON report is the truth.
python - "$REPORT_DIR/index.json" <<'PY'
import json, sys
from pathlib import Path

path = Path(sys.argv[1])
if not path.exists():
    print(f"test.sh: no report at {path} (no tests ran)", file=sys.stderr)
    sys.exit(1)

with open(path, encoding="utf-8-sig") as f:
    report = json.load(f)

tests = report.get("tests", [])
failed = report.get("failed", 0)
succeeded = report.get("succeeded", 0)
not_run = report.get("notRun", 0)

for test in tests:
    print(f"{test.get('state', '?')}  {test.get('fullTestPath', test.get('testDisplayName', '?'))}")

if not tests:
    print("test.sh: no tests ran", file=sys.stderr)
    sys.exit(1)
if failed:
    print(f"test.sh: {failed} test(s) failed", file=sys.stderr)
    sys.exit(1)
print(f"test.sh: {succeeded} passed, {not_run} not run, {len(tests)} total")
sys.exit(0)
PY
