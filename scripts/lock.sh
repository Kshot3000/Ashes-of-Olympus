#!/usr/bin/env bash
# One agent at a time. Usage: bash scripts/lock.sh take|release
# A lock older than 3 hours is ignored (stale) and may be taken over.
set -uo pipefail

LOCK_DIR=".ashes.lock"
STALE_SECONDS=$((3 * 60 * 60))

lock_age() {
  local stamp="$LOCK_DIR/stamp"
  [ -f "$stamp" ] || return 1
  local then
  then="$(cat "$stamp" 2>/dev/null)" || return 1
  case "$then" in ''|*[!0-9]*) return 1;; esac
  echo $(( $(date +%s) - then ))
}

case "${1:-}" in
  take)
    if [ -e "$LOCK_DIR" ]; then
      if age="$(lock_age)" && [ "$age" -le "$STALE_SECONDS" ]; then
        echo "lock.sh: already held (age ${age}s). Another session is working." >&2
        exit 1
      fi
      echo "lock.sh: ignoring stale lock (age ${age:-unknown}s)."
      rm -rf "$LOCK_DIR"
    fi
    if mkdir "$LOCK_DIR" 2>/dev/null; then
      date +%s > "$LOCK_DIR/stamp"
      echo "$$" > "$LOCK_DIR/pid"
      echo "lock.sh: taken."
    else
      echo "lock.sh: already held. Another session is working." >&2
      exit 1
    fi
    ;;
  release)
    if [ -e "$LOCK_DIR" ]; then
      rm -rf "$LOCK_DIR"
      echo "lock.sh: released."
    else
      echo "lock.sh: no lock held."
    fi
    ;;
  *)
    echo "Usage: bash scripts/lock.sh take|release" >&2
    exit 2
    ;;
esac
