#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SDK="$(cd "${1:?Usage: build-mpc.sh SDK_PATH [all|arm64|arm32] [gcc|zig|docker]}" && pwd)"
cd "$ROOT"
# Generate, test and validate the parameter-bound native skins before packaging.
./scripts/test-native.sh "$SDK"
P=plugins/MagneticTapeMachine
# SDK prefers the complete hand-written skin directory to ui.json.
# Generated skin is disposable and ignored by git.
rm -rf "$P/skins"
mkdir -p "$P/skins"
cp -a 'build/Plugin Skins/.' "$P/skins/"
python3 "$SDK/tools/build.py" "$P" --target "${2:-all}" --toolchain "${3:-gcc}" | tee build/mpc-build.log
