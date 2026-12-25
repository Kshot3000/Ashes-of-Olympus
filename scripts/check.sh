#!/usr/bin/env bash
# One check to rule them all, in order, stopping at the first failure:
# build, tests, balance, data, forbidden files. No commit without it passing.
set -euo pipefail

if [ -z "${UE:-}" ]; then
  echo "check.sh: UE is not set. Example: UE=\"D:/Epic/UE_5.9\" bash scripts/check.sh" >&2
  exit 2
fi

echo "== build =="
bash scripts/build.sh

echo "== tests =="
bash scripts/test.sh

echo "== balance =="
python scripts/balance_check.py

echo "== data =="
python scripts/data_check.py

echo "== forbidden files (staged) =="
python scripts/forbidden_files.py

echo "check.sh: all ok"
