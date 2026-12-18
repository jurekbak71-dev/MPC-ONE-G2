#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SDK="$(cd "${1:?Usage: test-native.sh PATH_TO_MPC_PLUGIN_SDK}" && pwd)"
cd "$ROOT"
mkdir -p build
CXX="${CXX:-g++}"
SRC=plugins/MagneticTapeMachine/src
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror -I"$SRC" tests/echo_tests.cpp -o build/echo_tests
build/echo_tests | tee build/echo-tests.log
"$CXX" -std=c++17 -O2 -fPIC -shared -fvisibility=hidden -Wall -Wextra -I"$SDK/framework" -I"$SRC" "$SRC/MagneticTapeMachine.cpp" -Wl,--version-script="$SDK/tools/exports.map" -o build/magnetic-tape-machine.so
"$CXX" -std=c++17 -O2 -I"$SDK/framework" "$SDK/tools/host-sim/host_sim.cpp" -ldl -o build/host_sim
build/host_sim build/magnetic-tape-machine.so test | tee build/host-sim.log
build/host_sim build/magnetic-tape-machine.so describe > build/description.json
build/host_sim build/magnetic-tape-machine.so dump > build/params.json
python3 - <<'PY'
import json
a=json.load(open('docs/echo_native_parameter_map.json'))['params']
b=json.load(open('build/description.json'))['params']
assert len(a)==len(b)==45
assert [x['id'] for x in a]==[x['id'] for x in b]
for p,q in zip(a,b):
 assert (p['min'],p['max'],p['default'])==(q['min'],q['max'],q['default']),p['id']
print('PASS: 45 native IDs / indices / ranges / defaults match generated API map')
PY
python3 "$SDK/tools/gen_ui.py" --params build/params.json --ui plugins/MagneticTapeMachine/ui.json --assets-dir plugins/MagneticTapeMachine/assets --out 'build/Plugin Skins' --kit-cache build | tee build/ui-generator.log
cp plugins/MagneticTapeMachine/assets/knob_128.png 'build/Plugin Skins/'
python3 "$SDK/tools/preview_ui.py" build --params build/params.json --out build/native-preview | tee build/preview.log
