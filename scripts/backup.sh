#!/usr/bin/env bash
# Backup AshesOfOlympus: Content/, reports/ and a full Git bundle.
# Usage:
#   BACKUP_DIR="D:/Backups/Ashes" bash scripts/backup.sh
#   bash scripts/backup.sh restore <backup-dir> <dest-dir>
# Backups are kept for 14 days, then pruned.
set -euo pipefail

KEEP_DAYS=14

restore() {
  local src="$1" dest="$2"
  [ -d "$src" ] || { echo "backup.sh: backup dir not found: $src" >&2; exit 2; }
  [ -d "$dest" ] || mkdir -p "$dest"
  if [ -f "$src/repo.bundle" ]; then
    git clone "$src/repo.bundle" "$dest/repo"
    echo "backup.sh: cloned $src/repo.bundle into $dest/repo"
  else
    echo "backup.sh: no repo.bundle in $src" >&2
    exit 1
  fi
  if [ -d "$src/Content" ]; then
    cp -r "$src/Content" "$dest/repo/Content"
    echo "backup.sh: restored Content/"
  fi
  if [ -d "$src/reports" ]; then
    cp -r "$src/reports" "$dest/repo/reports"
    echo "backup.sh: restored reports/"
  fi
}

if [ "${1:-}" = "restore" ]; then
  [ $# -eq 3 ] || { echo "Usage: bash scripts/backup.sh restore <backup-dir> <dest-dir>" >&2; exit 2; }
  restore "$2" "$3"
  exit 0
fi

if [ -z "${BACKUP_DIR:-}" ]; then
  echo "backup.sh: BACKUP_DIR is not set. Example: BACKUP_DIR=\"D:/Backups/Ashes\" bash scripts/backup.sh" >&2
  exit 2
fi

STAMP="$(date +%Y-%m-%d_%H%M%S)"
DEST="$BACKUP_DIR/$STAMP"
mkdir -p "$DEST"

echo "backup.sh: backing up to $DEST"
[ -d Content ] && cp -r Content "$DEST/Content"
[ -d reports ] && cp -r reports "$DEST/reports"
git bundle create "$DEST/repo.bundle" --all
git -C . log -1 --format='commit %H %ci' > "$DEST/COMMIT.txt"

# Prune backups older than KEEP_DAYS days.
find "$BACKUP_DIR" -maxdepth 1 -mindepth 1 -type d -mtime +"$KEEP_DAYS" -exec rm -rf {} + 2>/dev/null || true

echo "backup.sh: done."
