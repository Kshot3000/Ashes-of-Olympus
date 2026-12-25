#!/usr/bin/env bash
# Build AshesOfOlympus. Set UE to the engine folder, e.g. UE="D:/Epic/UE_5.9".
# Usage: UE="D:/Epic/UE_5.9" bash scripts/build.sh [Target]
set -euo pipefail

if [ -z "${UE:-}" ]; then
  echo "build.sh: UE is not set. Example: UE=\"D:/Epic/UE_5.9\" bash scripts/build.sh" >&2
  exit 2
fi

TARGET="${1:-AshesOfOlympusEditor}"
ROOT="$(pwd -W)"
PROJECT="$ROOT/AshesOfOlympus.uproject"
BUILD_BAT="$UE/Engine/Build/BatchFiles/Build.bat"

if [ ! -x "$BUILD_BAT" ] && [ ! -f "$BUILD_BAT" ]; then
  echo "build.sh: Build.bat not found at $BUILD_BAT" >&2
  exit 2
fi

"$BUILD_BAT" "$TARGET" Win64 Development -Project="$PROJECT" -WaitMutex -NoLiveCoding
