#!/usr/bin/env bash
# Co-run soak (M0-11): keep the GUI editor open on card B while the model
# runs, logging both cards' memory every minute for an hour.
# Set UE to the engine folder. Writes reports/curun.log.
set -euo pipefail

if [ -z "${UE:-}" ]; then
  echo "curun.sh: UE is not set. Example: UE=\"D:/Epic/UE_5.9\" bash scripts/curun.sh" >&2
  exit 2
fi

ROOT="$(pwd -W)"
mkdir -p "$ROOT/reports"
LOG="$ROOT/reports/curun.log"
: > "$LOG"

# Load the shots level so the editor is doing real work, not idling on a stub.
"$UE/Engine/Binaries/Win64/UnrealEditor.exe" "$ROOT/AshesOfOlympus.uproject" \
  -graphicsadapter=1 -unattended -nosplash > /tmp/ashes-editor-curun.log 2>&1 &
EDITOR_PID=$!
trap 'kill "$EDITOR_PID" 2>/dev/null || true' EXIT

echo "curun: editor pid $EDITOR_PID, logging to $LOG"
for minute in $(seq 0 60); do
  sample="$(nvidia-smi --query-gpu=index,memory.used,memory.total,utilization.gpu \
    --format=csv,noheader,nounits | tr '\n' ' ')"
  printf '%s minute=%s %s\n' "$(date -Iseconds)" "$minute" "$sample" | tee -a "$LOG"
  [ "$minute" -eq 60 ] && break
  sleep 60
done
echo "curun: 61 samples written to $LOG"
