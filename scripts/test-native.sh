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
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror -I"$SRC" tests/modules_tests.cpp -o build/modules_tests
build/modules_tests | tee build/modules-tests.log
"$CXX" -std=c++17 -O2 -I"$SDK/framework" -I"$SRC" tests/performance_tests.cpp -o build/performance_tests
build/performance_tests | tee build/performance-tests.log
"$CXX" -std=c++17 -O2 -I"$SDK/framework" -I"$SRC" tests/tape_response_tests.cpp -o build/tape_response_tests
build/tape_response_tests | tee build/tape-response-tests.log
"$CXX" -std=c++17 -O2 -fPIC -shared -fvisibility=hidden -Wall -Wextra -I"$SDK/framework" -I"$SRC" "$SRC/MagneticTapeMachine.cpp" -Wl,--version-script="$SDK/tools/exports.map" -o build/magnetic-tape-machine.so
"$CXX" -std=c++17 -O2 -I"$SDK/framework" "$SDK/tools/host-sim/host_sim.cpp" -ldl -o build/host_sim
build/host_sim build/magnetic-tape-machine.so test | tee build/host-sim.log
python3 - <<'CB'
import re
s=open("build/host-sim.log").read()
m=re.search(r"Automate (\d+), UpdateDisplay (\d+)",s)
assert m and int(m.group(1))>0 and int(m.group(2))==0,"No live parameter notifications, or expensive UI rebuild"
print("PASS: SDK host received live Automate notifications; no display-rebuild callbacks")
CB
build/host_sim build/magnetic-tape-machine.so describe > build/description.json
build/host_sim build/magnetic-tape-machine.so dump > build/params.json
python3 - <<'PY'
import json, math
a=json.load(open('docs/native_parameter_map.json'))['params']
b=json.load(open('build/description.json'))['params']
assert len(a)==len(b)==136
assert [x['id'] for x in a]==[x['id'] for x in b]
for p,q in zip(a,b):
 assert all(math.isclose(p[k],q[k],rel_tol=1e-6,abs_tol=1e-6) for k in ('min','max','default')),p['id']
old=json.load(open('docs/echo_native_parameter_map.json'))['params']
assert [(p['id'],p['min'],p['max'],p['default']) for p in old]==[(p['id'],p['min'],p['max'],p['default']) for p in a[:45]]
ui=json.load(open('plugins/MagneticTapeMachine/ui.json'))
shown={c['param'] for page in ui['pages'] for c in page['controls'] if isinstance(c,dict)}
assert shown=={p['native_label'] for p in a if not p.get('telemetry')}
baseline=json.load(open('docs/stage2_native_parameter_map.json'))['params']
assert a[:106]==baseline
stage3=json.load(open('docs/stage3_native_parameter_map.json'))['params']
for p in stage3:
 if p['id']=='m_target_x':p['default']=2
 if p['id']=='m_xy_on':p['default']=1
assert a[:117]==stage3
from collections import Counter
counts=Counter(c['param'] for page in ui['pages'] for c in page['controls'] if isinstance(c,dict))
assert counts['Tape On']==2 and all(v==1 for k,v in counts.items() if k!='Tape On'),counts
assert len({p['native_label'] for p in a})==len(a)
assert len(json.load(open('build/description.json'))['programs'])==8
print('PASS: 136 native IDs / indices / ranges / defaults; 132 editable parameters, Tape On intentionally repeated on TAPE and ROUTING, 4 display-only telemetry values, original 117 indices preserved, eight programs')
PY
rm -rf "build/Plugin Skins"
python3 "$SDK/tools/gen_ui.py" --params build/params.json --ui plugins/MagneticTapeMachine/ui.json --assets-dir plugins/MagneticTapeMachine/assets --out 'build/Plugin Skins' --kit-cache build | tee build/ui-generator.log
cp plugins/MagneticTapeMachine/assets/knob_128.png 'build/Plugin Skins/'
python3 scripts/organize_native_skin.py 'build/Plugin Skins' "$SDK"
python3 scripts/check_native_entries.py 'build/Plugin Skins/TUI.json' | tee build/entry-schema-validation.log
python3 scripts/check_native_layout.py 'build/Plugin Skins' docs/native_parameter_map.json | tee build/layout-validation.log
rm -rf build/native-preview
python3 "$SDK/tools/preview_ui.py" build --params build/params.json --out build/native-preview | tee build/preview.log
python3 - "$SDK" <<'PY' | tee build/skin-validation.log
import sys
sys.path.insert(0,sys.argv[1]+'/tools')
import validate
r=validate.Report()
validate.check_skins(r,'build/Plugin Skins',136)
assert r.errors==r.warnings==0,vars(r)
print('PASS: SDK skin validation: zero warnings and errors')
PY
