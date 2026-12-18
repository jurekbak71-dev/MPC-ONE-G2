from PIL import Image,ImageDraw
from pathlib import Path
import json
R=Path(__file__).resolve().parents[1];A=R/'assets'; L=R/'layers';L.mkdir(exist_ok=True)
data=json.loads((R/'parameter_map.json').read_text()); manifest={}
def layer(asset,xywh,binding=None,pivot=None):return {'asset':asset,'rect':xywh,'binding':binding,'pivot':pivot}
for page in data['banks']:
 im=Image.open(A/'metal_dark.png').convert('RGBA');d=ImageDraw.Draw(im)
 d.rectangle((0,0,1279,59),fill='#b6b9a7');d.rectangle((0,60,1279,107),fill='#202621')
 for x1,y1,x2,y2 in [(12,118,651,467),(662,118,1013,467),(1024,118,1266,467),(12,478,1003,617),(1014,478,1266,617)]:d.rounded_rectangle((x1,y1,x2,y2),radius=6,fill='#232a24',outline='#666f62')
 for x1,x2 in [(13,650),(663,1012)]:d.rounded_rectangle((x1,119,x2,157),radius=4,fill='#3b4339',outline='#666f62')
 if page!='PERFORMANCE':d.rounded_rectangle((22,205,641,424),radius=5,fill='#17221b',outline='#788472')
 d.rounded_rectangle((13,479,1002,510),radius=4,fill='#313930',outline='#666f62')
 im.alpha_composite(Image.open(A/'xy_grid.png').resize((330,192)),(673,195))
 for yy in (146,258):im.alpha_composite(Image.open(A/'vu_face.png').resize((215,82)),(1038,yy))
 for j in range(1,4):d.line((13+247*j,511,13+247*j,615),fill='#666f62')
 bg=f'layers/{page}_base.png';im.save(R/bg)
 layers=[layer('assets/xy_puck.png',[673,195,330,192],data['xy'][page],[24,24]),layer('assets/vu_needle_101.png',[1038,146,215,82],'telemetry.inputVU',[170,139]),layer('assets/vu_needle_101.png',[1038,258,215,82],'telemetry.outputVU',[170,139])]
 for j in range(4):layers.append(layer('assets/knob_128.png',[28+247*j,521,83,83],{'bank': 'active', 'slot':j+1},[52,52]))
 if page in ['TAPE','ECHO','DECO']:
  pos={'TAPE':[(89,216,190),(388,216,190)],'ECHO':[(35,216,157),(468,216,157)],'DECO':[(56,216,180),(425,216,180)]}[page]
  for j,(x,y,z) in enumerate(pos):
   layers += [layer('assets/tape_pack.png',[x,y,z,z],f'mechanics.reel{j}.fill',[108,108]),layer('assets/reel_48.png',[x,y,z,z],f'mechanics.reel{j}.phase',[108,108])]
  layers.append(layer('assets/tape_motion.png',[110,385 if page=='ECHO' else 394,442,12],'mechanics.phase'))
  if page=='TAPE':
   for x in [244,391]:layers.append(layer('assets/roller_32.png',[x,378,35,35],'mechanics.rollerPhase',[30,30]))
   layers.append(layer('assets/head_on.png',[304,365,58,58],'t_enabled'))
  if page=='ECHO':
   for j in range(4):layers.append(layer('assets/head_state.png',[186+j*77,308,50,50],f'e_h{j+1}_on'))
 if page=='LO-FI':
  for n in ['patefon','radio40','vinyl','radio60','boombox','guitar','hifi','studio','neutral']:layers.append(layer('assets/device_'+n+'.png',[102,205,460,220],{'selector':'l_device','variant':n}))
  layers.append(layer('assets/vinyl_48.png',[157,228,170,170],{'selector':'l_device','active_variants':[0,2],'phase':'mechanics.recordPhase'},[85,85]))
  for x in [128,424,277]:layers.append(layer('assets/speaker_excursion_17.png',[x,248,110,110],'telemetry.speakerExcursion',[55,55]))
 if page=='PERFORMANCE':
  for j in range(16):layers.append(layer('assets/pad_states.png',[23+j%4*155,193+j//4*59,149,54],f'performance.pad{j+1}.state'))
 manifest[page]={'background':bg,'design_size':[1280,628],'layers':layers,'note':'Reference layout, not TUI.json. Rest of text, buttons, legends and selectors drawn separately by UI.'}
(R/'layer_layout.json').write_text(json.dumps(manifest,indent=2,ensure_ascii=False))
