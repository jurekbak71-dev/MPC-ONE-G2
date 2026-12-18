import json,base64
from pathlib import Path
R=Path(__file__).resolve().parents[1]
assets={p.stem:"data:image/png;base64,"+base64.b64encode(p.read_bytes()).decode() for p in (R/'assets').glob('*.png') if p.stem not in ['knob_128','reel_48','roller_32','tape_motion','speaker_excursion_17']}
s=(R/'source/template.html').read_text().replace('__DATA__',(R/'parameter_map.json').read_text()).replace('__ASSETS__',json.dumps(assets))
(R/'Magnetic_GUI.html').write_text(s)
