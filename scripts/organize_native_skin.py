#!/usr/bin/env python3
"""Compact the SDK-generated control skin, grouping pages under the six MPC keys.
The generated files are still native SDK skin JSON, not a browser mockup.
"""
import json,pathlib,sys
from PIL import Image,ImageDraw,ImageFont
path=pathlib.Path(sys.argv[1]); sdk=pathlib.Path(sys.argv[2])
tui=json.loads((path/'TUI.json').read_text());q=json.loads((path/'Q-Links.json').read_text())
tabs=tui['pageData']['tabs'];qm=q['Screen Mode Q-Links']['map']
# Documented zero-based fnKeyIndex and fnKeySubIndex; Q-Links use 1-based indices.
groups=[['MAIN','PERFORM'],['TAPE','TAPE FX'],['ECHO','MOTOR','MACHINE'],['HEAD 1','HEAD 2','HEAD 3','HEAD 4'],['DOUBLE','FLANGE'],['LO-FI','LOFI FX']]
positions={name:(k,sub) for k,g in enumerate(groups) for sub,name in enumerate(g)}
assert set(positions)=={t['tabName'] for t in tabs}
# Preserve literal control target sizes; resize horizontal filmstrip to the new slot width.
for fn in ['fader_h_uni.png','fader_h_bi.png']:
 p=path/fn
 if p.exists():
  im=Image.open(p).convert('RGBA')
  assert im.size==(248,48*127),im.size
  im.resize((216,48*127),Image.Resampling.LANCZOS).save(p)
def bounds(item,x,y,w,h):item['bounds']['bounds']=f'{x} {y} {w} {h}'
for wrapper in tui['pageData']['componentDefinitions']['localComponentDefinitions']:
 name=wrapper['key']
 if name in ('knob overlay','knob overlay bipolar','menu overlay'):continue
 for e in wrapper['value']['componentsData']:
  nm=e['componentData']['name'];type_=e['componentData']['type']
  if nm=='focus':bounds(e,0,0,238,107)
  elif name.startswith('knob'):
   if nm=='knob':bounds(e,8,15,77,77)
   elif nm=='name':bounds(e,94,8,140,38)
   elif nm=='value':bounds(e,94,49,140,47)
  elif name=='toggle':
   if nm=='name':bounds(e,8,10,138,39)
   elif nm=='value':bounds(e,8,51,138,43)
   elif nm=='toggle':bounds(e,150,20,84,68)
  elif name.startswith('fader'):
   if nm=='name':bounds(e,8,3,140,38)
   elif nm=='value':bounds(e,148,3,85,38)
   elif nm=='fader':bounds(e,10,50,216,48)
  elif name=='radio2':
   if nm=='name':bounds(e,8,3,222,38)
   elif nm=='seg 0':bounds(e,5,44,106,56)
   elif nm=='seg 1':bounds(e,125,44,106,56)
  # menu overlays use SDK's own full-screen layout.
# Radio images are fixed size; resize to fit compact segments.
for fn in ['seg2_on.png','seg2_off.png']:
 p=path/fn
 if p.exists():
  im=Image.open(p);im.resize((106,56),Image.Resampling.LANCZOS).save(p)
# Source artwork is the original custom knob strip; add functional page header,
# dark task panels and empty sidebar reservation, no decorative meter data.
font_candidates=list((sdk/'tools/fonts').glob('**/*Regular*.ttf'))
font_file=next((x for x in font_candidates if 'Titillium' in x.name),None)
if font_file is None:
 font_file=pathlib.Path('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf')
font=ImageFont.truetype(str(font_file),26)
subfont=ImageFont.truetype(str(font_file),21)
titles={'PERFORM':'PERFORMANCE  /  XY MACROS','MACHINE':'ECHO  /  TAPE TRANSPORT','MAIN':'LIVE CONTROL','TAPE':'TAPE  /  MAGNETICS','TAPE FX':'TAPE  /  TRANSPORT & WEAR','ECHO':'ECHO  /  TIME & FEEDBACK','MOTOR':'ECHO  /  MOTOR & TAPE','HEAD 1':'ECHO  /  HEAD 1','HEAD 2':'ECHO  /  HEAD 2','HEAD 3':'ECHO  /  HEAD 3','HEAD 4':'ECHO  /  HEAD 4','DOUBLE':'DOUBLETRACK  /  DECKS','FLANGE':'DOUBLETRACK  /  FLANGE','LO-FI':'LO-FI  /  PLAYBACK DEVICE','LOFI FX':'LO-FI  /  WEAR & FILTERS'}
# Original artwork resized to fit a true MPC skin; frame values follow actual handles.
root=pathlib.Path(__file__).resolve().parents[1]
assets=root/'gui/assets'
indices=json.loads((root/'docs/native_parameter_map.json').read_text())['index']
def make_strip(src,dst,frames,w,h):
 im=Image.open(assets/src).convert('RGBA')
 fh=im.height//frames
 assert fh*frames==im.height
 out=Image.new('RGBA',(w,h*frames))
 for n in range(frames):
  out.paste(im.crop((0,n*fh,im.width,(n+1)*fh)).resize((w,h),Image.Resampling.LANCZOS),(0,n*h))
 out.save(path/dst,optimize=True)
make_strip('reel_48.png','live-reel.png',48,156,156)
make_strip('roller_32.png','live-roller.png',32,50,50)
make_strip('head_state.png','live-head.png',2,48,48)
# Real peak indicators scaled -60..0 dBFS, no pretend VU calibration.
meter=Image.new('RGB',(310,18*61),'#151b1b')
md=ImageDraw.Draw(meter)
for n in range(61):
 for j in range(30):
  c=('#a0bb79' if j<24 else '#e9b65a' if j<29 else '#ef7663') if j*2+2<=n else '#374640'
  md.rounded_rectangle((j*10+2,n*18+2,j*10+9,n*18+15),radius=2,fill=c)
meter.save(path/'live-peak.png')
Image.open(assets/'xy_puck.png').resize((42,42),Image.Resampling.LANCZOS).save(path/'xy-puck.png')
# Match device selection ordering exactly: index 0..8.
devs=['patefon','radio40','vinyl','radio60','boombox','guitar','hifi','studio','neutral']
devices=Image.new('RGBA',(220,104*9))
for i,dev in enumerate(devs):
 im=Image.open(assets/f'device_{dev}.png').convert('RGBA').resize((220,104),Image.Resampling.LANCZOS)
 devices.paste(im,(0,i*104))
devices.save(path/'live-device.png')
def comp(children,name,kind,data,rect,focus='No'):
 children.append({'version':2,'componentData':{'version':1,'name':name,'type':kind,'data':data},'handle remapping':{'version':1,'map':[]},'bounds':{'version':1,'acceptsHWFocus':focus,'showWhenDataModelInvalid':'Hide','whenVisible':'Always','boundsType':'Absolute','bounds':' '.join(map(str,rect))}})
def strip(children,name,param,fn,n,rect):
 comp(children,name,'Image',{'version':2,'imageType':'FilmStrip','colour':'0','image':fn,'numFrames':n,'handleName':f'Parameter {indices[param]}'},rect)
def label(draw,xy,string,font_=subfont,fill='#d4c9ad'):
 draw.text(xy,string,font=font_,fill=fill)
def levels(draw,children,x,y):
 for i,(p,title) in enumerate([('v_in','INPUT PEAK'),('v_out','OUTPUT PEAK')]):
  yy=y+62*i
  label(draw,(x,yy),title)
  strip(children,title,p,'live-peak.png',61,(x,yy+28,310,18))
 for value in (-60,-30,-12,0):
  xx=x+int((value+60)*300/60)
  draw.text((xx,y+116),str(value),font=subfont,fill='#acb8ae',anchor='la' if value==-60 else 'ra' if value==0 else 'ma')
for t,entry in zip(tabs,qm):
 name=t['tabName'];key,sub=positions[name]
 t['fnKeyIndex']=key;t['fnKeySubIndex']=sub
 entry['Tab']=key+1;entry['SubTab']=sub+1
 children=t['componentDefinition']['componentsData']
 active={}
 for e in children:
  x,y,w,h=map(int,e['bounds']['bounds'].split())
  # generated top-level control slot geometry
  assert (w,h)==(278,107),(name,e['componentData']['name'],(x,y,w,h))
  col=[23,343,663,983].index(x);row=[45,196,346,497].index(y)
  bounds(e,12+246*col,49+143*row,238,107)
  active.setdefault(row,[]).append(col)
 rects=[]
 for row in range(4):
  cols=active.get(row,[])
  if cols:
   x1=12+246*min(cols)-4;x2=12+246*max(cols)+238+4
   rects.append(f'{x1} {49+143*row-4} {x2-x1} 115')
  else:rects.append('0 0 0 0')
 t['qlinkBoundsData']=rects
 im=Image.open(assets/'metal_dark.png').convert('RGB');draw=ImageDraw.Draw(im)
 # safe working area <= 1000 px; remaining strip is nonessential.
 draw.rounded_rectangle((4,4,999,624),radius=10,fill='#232b25',outline='#49554a',width=2)
 draw.rectangle((12,8,988,38),fill='#303a30')
 draw.text((20,5),titles[name],font=font,fill='#f0e9d7')
 text=f'{sub+1}/{len(groups[key])}  ·  F{key+1}'
 draw.text((980,9),text,font=subfont,fill='#e8a94b',anchor='ra')
 for row,cols in active.items():
  y=49+143*row
  for col in cols:
   x=12+246*col;draw.rounded_rectangle((x,y,x+237,y+106),radius=8,fill='#28342b',outline='#445447',width=1)
 draw.text((1138,54),'MAGNETIC',font=font,fill='#d4c9ad',anchor='ma')
 draw.text((1138,89),'TAPE MACHINE',font=subfont,fill='#d4c9ad',anchor='ma')
 draw.text((1138,580),'Q-LINK AREA',font=subfont,fill='#8f998b',anchor='ma')
 # The original 13 pages retain their hardware control geometry. Dedicated
 # performance and machine pages use their lower half for interactive visuals.
 if name=='PERFORM':
  draw.rounded_rectangle((12,333,610,610),radius=12,fill='#121b19',outline='#809581',width=2)
  for n in range(1,8):
   xx=20+n*72;draw.line((xx,348,xx,596),fill='#34433b',width=1)
  for n in range(1,5):
   yy=348+n*50;draw.line((22,yy,600,yy),fill='#34433b',width=1)
  draw.line((311,348,311,596),fill='#95a48d',width=2)
  draw.line((22,472,600,472),fill='#95a48d',width=2)
  comp(children,'XY pad','XYPad',{'version':1,'xPositionHandle':f"Parameter {indices['m_x']}",'yPositionHandle':f"Parameter {indices['m_y']}",'image':'xy-puck.png'},(22,348,578,248),'Yes')
  levels(draw,children,655,359)
  label(draw,(655,530),'Center = original sound')
  label(draw,(655,560),'XY On enables modulation')
 elif name=='MACHINE':
  draw.rounded_rectangle((12,335,620,611),radius=10,fill='#141e1b',outline='#536b5d',width=2)
  draw.line((115,487,515,487),fill='#86614a',width=8)
  for x in (45,425):strip(children,f'Reel {x}','v_phase','live-reel.png',48,(x,352,156,156))
  strip(children,'Capstan','v_roller','live-roller.png',32,(290,420,50,50))
  for i in range(4):
   x=210+55*i;strip(children,f'Head {i+1} state',f'e_h{i+1}_on','live-head.png',2,(x,517,48,48))
   label(draw,(x+7,570),f'H{i+1}')
  levels(draw,children,655,359)
  label(draw,(655,530),'Tape phase follows echo motor')
 elif name=='LO-FI':
  strip(children,'Playback device','l_device','live-device.png',9,(16,481,220,104))
  levels(draw,children,655,472)
 elif name=='TAPE':
  levels(draw,children,655,472)
 elif name=='MAIN':
  # Last unused cell is deliberately left free of extra controls.
  label(draw,(760,489),'PERFORM: F1 again')
 elif name.startswith('HEAD'):
  n=int(name[-1])
  strip(children,'Selected head',f'e_h{n}_on','live-head.png',2,(22,350,48,48))
  label(draw,(85,364),f'Head {n} enabled indicator')
  levels(draw,children,655,359)
 fn=f'panel-{key+1}-{sub+1}.png';im.save(path/fn)
 bg=t['componentDefinition']['backgroundData']
 for key_ in ['focussed','unfocussed']:bg[key_]['image']=fn
# Q-Link program mode = quick performance screen instead of the original echo-only bank.
q['Program Mode Q-Links']=dict(qm[0]['Q-Links'])
assert all(v<indices['v_in'] for row in qm for v in row['Q-Links'].values())
assert max(t['fnKeyIndex'] for t in tabs)==5
for t,e in zip(tabs,qm):
 assert (t['fnKeyIndex']+1,t['fnKeySubIndex']+1)==(e['Tab'],e['SubTab'])
 for c in t['componentDefinition']['componentsData']:
  x,y,w,h=map(int,c['bounds']['bounds'].split());assert x+w<=1000 and y+h<=628
(path/'TUI.json').write_text(json.dumps(tui,indent=2,ensure_ascii=False)+'\n')
(path/'Q-Links.json').write_text(json.dumps(q,indent=2,ensure_ascii=False)+'\n')
print(f'PASS {len(tabs)} pages, six hardware keys, all interactive controls left of x=1000; Q-Link map matched.')
