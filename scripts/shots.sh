#!/usr/bin/env bash
# Save one image from each SHOT_ camera in Content/Ashes/L_Shots to
# reports/shots/, rendered on card B via the GUI editor and Unreal MCP.
# Set UE to the engine folder. The level is rebuilt first, so the shots
# always use the current builder; the builder is idempotent (5 actors).
set -euo pipefail

if [ -z "${UE:-}" ]; then
  echo "shots.sh: UE is not set. Example: UE=\"D:/Epic/UE_5.9\" bash scripts/shots.sh" >&2
  exit 2
fi

ROOT="$(pwd -W)"
EDITOR="$UE/Engine/Binaries/Win64/UnrealEditor.exe"

echo "shots.sh: rebuilding L_Shots..."
"$UE/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$ROOT/AshesOfOlympus.uproject" \
  -run=pythonscript -script="$ROOT/Tools/editor/make_shots_level.py" \
  -unattended -graphicsadapter=1 -nosplash -log

rm -rf "$ROOT/reports/shots"

# Start the GUI editor on card B; the MCP server comes up with it.
"$EDITOR" "$ROOT/AshesOfOlympus.uproject" -graphicsadapter=1 -unattended -nosplash \
  > /tmp/ashes-editor-shots.log 2>&1 &
EDITOR_PID=$!
trap 'kill "$EDITOR_PID" 2>/dev/null || true' EXIT

for _ in $(seq 1 40); do
  code="$(curl -s -m 2 -o /dev/null -w '%{http_code}' http://127.0.0.1:8000/mcp 2>/dev/null || true)"
  [ "$code" = "405" ] && break
  sleep 10
done

python "$ROOT/Tools/editor/capture_shots_mcp.py"

count="$(find "$ROOT/reports/shots" -maxdepth 1 -name '*.png' 2>/dev/null | wc -l)"
if [ "$count" -eq 0 ]; then
  echo "shots.sh: no PNGs produced" >&2
  exit 1
fi
echo "shots.sh: $count shot(s) in reports/shots/"
