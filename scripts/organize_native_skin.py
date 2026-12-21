#!/usr/bin/env python3
"""Build a native, large-control skin from the SDK-generated slot definitions.
Every editable parameter has one explicit slot; Tape power is intentionally shared with Routing.
"""
import json,pathlib,sys,copy,itertools,math
from PIL import Image,ImageDraw,ImageFont
path=pathlib.Path(sys.argv[1]);sdk=pathlib.Path(sys.argv[2])
root=pathlib.Path(__file__).resolve().parents[1]
assets=root/'gui/assets'
indices=json.loads((root/'docs/native_parameter_map.json').read_text())['index']
tui=json.loads((path/'TUI.json').read_text())
q=json.loads((path/'Q-Links.json').read_text())
tabs=tui['pageData']['tabs'];qm=q['Screen Mode Q-Links']['map']
groups=[['MAIN','ROUTING','PERFORM','XY X MAP','XY Y MAP','XY MAN'],['TAPE','T LEVEL','TAPE FX'],['ECHO','MOTOR','MACHINE'],['HEAD 1','HEAD 2','HEAD 3','HEAD 4'],['DOUBLE','DECK MIX','FLANGE'],['LO-FI','CABINET','LOFI FX']]
positions={name:(k,sub) for k,g in enumerate(groups) for sub,name in enumerate(g)}
assert set(positions)=={t['tabName'] for t in tabs}
FONT=next((str(x) for x in (sdk/'tools/fonts').glob('**/*Regular*.ttf') if 'Titillium' in x.name),'/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf')
def font(size):return ImageFont.truetype(FONT,size)
def txt(d,xy,s,size=24,color='#dfe6dc',anchor='la'):
 d.text(xy,s,font=font(size),fill=color,anchor=anchor)
def bounds(item,x,y,w,h):item['bounds']['bounds']=f'{x} {y} {w} {h}'
def make_strip(src,dst,frames,w,h):
 im=Image.open(src).convert('RGBA')
 fh=im.height//frames;assert fh*frames==im.height
 out=Image.new('RGBA',(w,h*frames))
 for n in range(frames):
  out.paste(im.crop((0,n*fh,im.width,(n+1)*fh)).resize((w,h),Image.Resampling.LANCZOS),(0,n*h))
 out.save(path/dst,optimize=True)
# Deterministic new instrument-panel knob: machined cap, knurled surround,
# printed scale and high-contrast live index. Native-size frames, 96 steps.
# Render a supersampled base and only rotate the real index; no simulation data.
def make_knob(dst,sz,frames=96):
 S=3;d=sz*S;c=(d-1)/2;r=d*.39
 base=Image.new('RGBA',(d,d));px=base.load()
 for y in range(d):
  for x in range(d):
   dx=(x-c);dy=(y-c);rr=math.hypot(dx,dy);theta=math.atan2(dy,dx)
   if rr>r:continue
   k=rr/r
   light=(-dy-dx*.35)/r
   # Matte metal knurled shoulder and concentric brushed cap.
   if k>.86:
    rib=.5+.5*math.cos(58*theta)
    v=31+26*rib+20*light
    col=(v,v+4,v+5)
   elif k>.79:
    v=48+28*light;col=(v,v+5,v+6)
   else:
    brush=2.2*math.sin(rr*1.6)+1.4*math.cos(rr*3.1)
    v=71+31*light+brush+9*(1-k)
    col=(v+7,v+8,v+5)
   px[x,y]=tuple(int(max(0,min(255,q))) for q in col)+(255,)
 dr=ImageDraw.Draw(base)
 dr.ellipse((c-r*.79,c-r*.79,c+r*.79,c+r*.79),outline='#a0a9a0',width=S)
 dr.ellipse((c-r*.86,c-r*.86,c+r*.86,c+r*.86),outline='#1a2021',width=S*2)
 # Scale outside knob: only sweep endpoints and eleven tactile ticks.
 for n in range(11):
  t=math.radians(135+n*27);inner=d*(.425 if n%5==0 else .44);outer=d*.474
  dr.line((c+math.cos(t)*inner,c+math.sin(t)*inner,c+math.cos(t)*outer,c+math.sin(t)*outer),fill='#c0cbc0' if n%5==0 else '#657874',width=S*(2 if n%5==0 else 1))
 out=Image.new('RGBA',(sz,sz*frames))
 for n in range(frames):
  t=math.radians(135+270*n/(frames-1))
  frame=base.copy();fd=ImageDraw.Draw(frame)
  fd.line((c+math.cos(t)*r*.48,c+math.sin(t)*r*.48,c+math.cos(t)*r*.94,c+math.sin(t)*r*.94),fill='#121b1b',width=S*7)
  fd.line((c+math.cos(t)*r*.48,c+math.sin(t)*r*.48,c+math.cos(t)*r*.94,c+math.sin(t)*r*.94),fill='#f0ce84',width=S*4)
  out.paste(frame.resize((sz,sz),Image.Resampling.LANCZOS),(0,n*sz))
 out.save(path/dst,optimize=True)
make_knob('knob-large.png',160)
make_knob('knob-compact.png',92)
make_strip(assets/'reel_48.png','live-reel.png',48,176,176)
make_strip(assets/'roller_32.png','live-roller.png',32,56,56)
make_strip(assets/'head_state.png','live-head.png',2,62,62)
Image.open(assets/'xy_puck.png').convert('RGBA').resize((58,58),Image.Resampling.LANCZOS).save(path/'xy-puck.png')
# Large high-contrast detented power switch. Exact dimensions and visible state.
for size,name in [((144,68),'large'),((76,48),'compact')]:
 for on in (False,True):
  w,h=size;im=Image.new('RGBA',(w,h));d=ImageDraw.Draw(im)
  d.rounded_rectangle((1,1,w-2,h-2),radius=h//2,fill='#30493d' if on else '#252e30',outline='#93b8a0' if on else '#5d6e71',width=2)
  r=h//2-6;cx=w-h//2 if on else h//2
  d.ellipse((cx-r,h//2-r,cx+r,h//2+r),fill='#b9db9c' if on else '#8a9698')
  im.save(path/f'switch-{name}-{"on" if on else "off"}.png')
# Non-interactive real state badge, not a fictional LED.
status=Image.new('RGB',(153,78),'#263536')
for i,(label,bg,fg) in enumerate([('TAPE OFF','#442e2a','#ffb8a2'),('TAPE ON','#314b38','#d4f5b5')]):
 d=ImageDraw.Draw(status);d.rounded_rectangle((1,i*39+1,151,i*39+37),radius=6,fill=bg)
 txt(d,(76,i*39+19),label,23,fg,'mm')
status.save(path/'tape-status.png')
def labelfont(e,height):
 data=e['componentData']['data']
 data['textStyle']['font']['height']=float(height)
 data['textStyle']['justification']='horizontallyCentred verticallyCentred'
defs=tui['pageData']['componentDefinitions']['localComponentDefinitions']
large_types={'knobUni','knobBi','knobUniMenu','toggle'}
for wrapper in list(defs):
 name=wrapper['key']
 if name not in large_types:continue
 compact=copy.deepcopy(wrapper);compact['key']=name+'Compact';defs.append(compact)
 for w,small in [(wrapper,False),(compact,True)]:
  for e in w['value']['componentsData']:
   nm=e['componentData']['name'];data=e['componentData']['data']
   if nm=='focus':bounds(e,0,0,232,122 if small else 256)
   elif nm=='knob':
    size=92 if small else 160
    bounds(e,6 if small else 36,13 if small else 40,size,size)
    data['filmStrip']='knob-compact.png' if small else 'knob-large.png';data['numFrames']=96
   elif nm=='toggle':
    bounds(e,10 if small else 44,38 if small else 83,76 if small else 144,48 if small else 68)
    name_='compact' if small else 'large';data['onImage']=f'switch-{name_}-on.png';data['offImage']=f'switch-{name_}-off.png'
   elif nm=='name':
    bounds(e,96 if small else 3,12 if small else 3,132 if small else 226,44 if small else 36)
    labelfont(e,23 if small else 24)
   elif nm=='value':
    bounds(e,96 if small else 3,57 if small else 202,132 if small else 226,49 if small else 47)
    labelfont(e,26 if small else 33)
# The default generated fader components remain unused; remove them so they do
# not bring along their smaller filmstrips or validation footprints.
defs[:]=[w for w in defs if w['key'] not in ('faderUni','faderBi')]
# Horizontal peak scale: 61 real frames, -60..0 dBFS. 840x30 exact per frame.
mw,mh=840,30
meter=Image.new('RGB',(mw,mh*61),'#101513');md=ImageDraw.Draw(meter)
for n in range(61):
 for j in range(60):
  c=('#a2c980' if j<48 else '#efc46e' if j<57 else '#ee7760') if j<n else '#36433e'
  md.rounded_rectangle((j*14+2,n*mh+2,j*14+12,n*mh+mh-3),radius=3,fill=c)
meter.save(path/'live-peak.png')
# All 24 labelled permutation frames match choice ordering exactly.
route_names=('TAPE','ECHO','DOUBLE','LO-FI');colors=('#d6ac68','#93bfb1','#8bb1ca','#ce9e86')
route_w,route_h=718,124
routes=Image.new('RGB',(route_w,route_h*24),'#121b1b')
for i,perm in enumerate(itertools.permutations(range(4))):
 im=Image.new('RGB',(route_w,route_h),'#121b1b');d=ImageDraw.Draw(im)
 for j,module in enumerate(perm):
  x=4+j*180
  d.rounded_rectangle((x,15,x+157,109),radius=9,fill='#2b3735',outline=colors[module],width=3)
  txt(d,(x+78,33),str(j+1),19,colors[module],'ma')
  txt(d,(x+78,65),route_names[module],24,'#f1e9d8','mm')
  if j<3:d.line((x+159,62,x+177,62),fill='#c1cbbd',width=3);d.polygon([(x+177,62),(x+169,56),(x+169,68)],fill='#c1cbbd')
 routes.paste(im,(0,i*route_h))
routes.save(path/'route-order.png')
devs=['patefon','radio40','vinyl','radio60','boombox','guitar','hifi','studio','neutral']
devices=Image.new('RGBA',(440,210*9))
for i,dev in enumerate(devs):
 im=Image.open(assets/f'device_{dev}.png').convert('RGBA').resize((440,210),Image.Resampling.LANCZOS);devices.paste(im,(0,i*210))
devices.save(path/'live-device.png')
def comp(children,name,kind,data,rect,focus='No',remap=()):
 children.append({'version':2,'componentData':{'version':1,'name':name,'type':kind,'data':data},'handle remapping':{'version':1,'map':[{'key':k,'value':v} for k,v in remap]},'bounds':{'version':1,'acceptsHWFocus':focus,'showWhenDataModelInvalid':'Hide','whenVisible':'Always','boundsType':'Absolute','bounds':' '.join(map(str,rect))}})
def strip(children,name,param,fn,n,rect):
 comp(children,name,'Image',{'version':2,'imageType':'FilmStrip','colour':'0','image':fn,'numFrames':n,'handleName':'Data'},rect,remap=[('Data',f'Parameter {indices[param]}')])
def value(children,name,param,rect):
 # Direct numeric peak: provides an independent test of native handle updating.
 comp(children,name,'Label',{'version':1,'textStyle':{'version':1,'font':{'version':1,'name':'Titillium Web','style':'Regular','height':29.0},'colour':'ffdbe7da','justification':'horizontallyCentred verticallyCentred','case':'Original'},'type':'Value','handleName':'Data'},rect,remap=[('Data',f'Parameter {indices[param]}')])
def levels(draw,children,x,y):
 for i,(p,title) in enumerate([('v_in','INPUT'),('v_out','OUTPUT')]):
  yy=y+100*i;txt(draw,(x,yy),title,25,'#dbe7db')
  value(children,title+' value',p,(x+680,yy-5,160,40))
  strip(children,title+' peak',p,'live-peak.png',61,(x,yy+40,mw,mh))
 for dB in (-60,-48,-36,-24,-12,0):
  xx=x+int((dB+60)*mw/60)
  txt(draw,(xx,y+179),str(dB),21,'#a8b8b0','la' if dB==-60 else 'ra' if dB==0 else 'ma')
 txt(draw,(x+mw,y+208),'dBFS  •  peak',21,'#9bafa3','ra')
titles={'MAIN':'MAGNETIC TAPE MACHINE','ROUTING':'SIGNAL CHAIN','PERFORM':'XY PERFORMANCE','XY X MAP':'X AXIS  /  FOUR ASSIGNMENTS','XY Y MAP':'Y AXIS  /  FOUR ASSIGNMENTS','XY MAN':'MANUAL AXES','TAPE':'TAPE  /  MAGNETICS','T LEVEL':'TAPE  /  LEVELS & COLOR','TAPE FX':'TAPE  /  TRANSPORT & WEAR','ECHO':'ECHO  /  TIME & FEEDBACK','MOTOR':'ECHO  /  MOTOR & TAPE','MACHINE':'ECHO  /  TAPE TRANSPORT','DOUBLE':'DOUBLETRACK  /  DECKS','DECK MIX':'DOUBLETRACK  /  LEVELS','FLANGE':'DOUBLETRACK  /  FLANGE','LO-FI':'LO-FI  /  PLAYBACK DEVICE','CABINET':'LO-FI  /  AMPLIFIER & CAB','LOFI FX':'LO-FI  /  WEAR & FILTERS'}
titles.update({f'HEAD {i}':f'ECHO  /  HEAD {i}' for i in range(1,5)})
for t,entry in zip(tabs,qm):
 name=t['tabName'];key,sub=positions[name]
 t['fnKeyIndex']=key;t['fnKeySubIndex']=sub;entry['Tab']=key+1;entry['SubTab']=sub+1
 children=t['componentDefinition']['componentsData'];active={}
 im=Image.open(assets/'metal_dark.png').convert('RGB');draw=ImageDraw.Draw(im)
 accent=('#c6d3ac','#d9ae6b','#93bfb1','#93bfb1','#8bb1ca','#ce9e86')[key]
 draw.rounded_rectangle((4,4,997,622),radius=10,fill='#151f20',outline='#586866',width=2)
 draw.rectangle((8,8,993,52),fill='#263536')
 draw.rectangle((8,51,993,54),fill=accent)
 txt(draw,(20,8),titles[name],30,'#f0ebdc');txt(draw,(980,12),f'{sub+1}/{len(groups[key])}',26,accent,'ra')
 compact=name=='PERFORM'
 for e in children:
  x,y,w,h=map(int,e['bounds']['bounds'].split())
  assert (w,h)==(278,107),(name,e['componentData']['name'],(x,y,w,h))
  col=[23,343,663,983].index(x);row=[45,196,346,497].index(y)
  assert row<2,(name,row)
  if compact:e['componentData']['type']+='Compact'
  if name=='ROUTING' and (col,row)!=(0,0):
   # Generated order is route + four switches. Position switches as a bank
   # below the chain graphic; Q-Link map is rederived from these slots.
   slot=row*4+col-1;col=slot;row=1
  xx=14+246*col;yy=(64+274*row)
  hh=122 if compact else 256
  bounds(e,xx,yy,232,hh);active.setdefault(row,[]).append((col,e))
  draw.rounded_rectangle((xx,yy,xx+231,yy+hh-1),radius=12,fill='#293638',outline='#5d726a',width=2)
  draw.line((xx+15,yy+2,xx+217,yy+2),fill=accent,width=2)
 rects=[]
 for row in range(4):
  cells=active.get(row,[])
  if cells:
   cols=[c for c,_ in cells];x1=14+246*min(cols)-2;x2=14+246*max(cols)+232+2
   rects.append(f'{x1} {64+274*row-2} {x2-x1} {126 if compact else 260}')
  else:rects.append('0 0 0 0')
 t['qlinkBoundsData']=rects
 if name=='ROUTING':
  # RowTopDown hardware mapping: slots top row Q13..16, second Q9..12.
  maps={f'Q-Link {i}':-1 for i in range(1,17)}
  for row,cells in active.items():
   for col,c in cells:
    prm=int(c['handle remapping']['map'][0]['value'].split()[-1])
    maps[f'Q-Link {13-4*row+col}']=prm
  entry['Q-Links']=maps
  strip(children,'Requested chain','m_route','route-order.png',24,(258,123,718,124))
  txt(draw,(266,82),'SERIAL SIGNAL PATH',25,accent)
  txt(draw,(266,274),'Select order  •  all 24 permutations',24,'#a8bab1')
 elif name in ('TAPE','T LEVEL','TAPE FX'):
  strip(children,'Tape power status','t_enabled','tape-status.png',2,(720,10,153,39))
  if name=='TAPE FX':
   txt(draw,(22,360),'TAPE POWER: switch on from TAPE or ROUTING',28,accent)
   txt(draw,(22,405),'WOW: slow pitch motion  •  FLUTTER: fast pitch motion',24,'#c6d3ca')
 elif name=='MAIN':
  draw.rounded_rectangle((12,338,988,611),radius=10,fill='#111b1b',outline='#52665f',width=2)
  levels(draw,children,75,355)
 elif name=='PERFORM':
  # 960 x 392 active pad: over
  # twice the previous pad. The neutral physical corner is 0,0.
  x0,y0,w,h=18,215,960,392
  draw.rounded_rectangle((x0,y0,x0+w,y0+h),radius=12,fill='#102426',outline='#7cb5a6',width=2)
  for n in range(1,10):
   xx=x0+n*w//10;draw.line((xx,y0+1,xx,y0+h-1),fill='#304746',width=1)
  for n in range(1,5):
   yy=y0+n*h//5;draw.line((x0+1,yy,x0+w-1,yy),fill='#304746',width=1)
  # Separate readouts remain visible even when the host clips the puck at zero.
  txt(draw,(26,184),'RELEASE TO 0,0    /    4 targets per axis',22,accent)
  for axis,x in [('X',610),('Y',790)]:
   txt(draw,(x,183),axis,24,'#ffcc78')
   value(children,axis+' position','m_pad_'+axis.lower(),(x+26,181,125,33))
  draw.line((x0+1,y0+h-2,x0+w-1,y0+h-2),fill='#ffcc78',width=4)
  draw.line((x0+2,y0,x0+2,y0+h-2),fill='#98e6db',width=4)
  txt(draw,(x0+w-30,y0+h-39),'X',26,'#ffcc78')
  txt(draw,(x0+14,y0+6),'Y',26,'#98e6db')
  puck=Image.new('RGBA',(58,58))
  marker=ImageDraw.Draw(puck)
  marker.ellipse((2,2,55,55),fill='#132829',outline='#fff2c2',width=4)
  marker.ellipse((11,11,46,46),fill='#ffb449')
  marker.line((29,0,29,57),fill='#ffffff',width=3)
  marker.line((0,29,57,29),fill='#ffffff',width=3)
  puck.save(path/'xy-puck.png')
  comp(children,'Momentary XY','XYPad',{'version':1,'xPositionHandle':f'ResetOnGestureEnd/Parameter {indices["m_pad_x"]}','yPositionHandle':f'ResetOnGestureEnd/Parameter {indices["m_pad_y"]}','image':'xy-puck.png'},(x0,y0,w,h),'Yes')
 elif name=='MACHINE':
  draw.rounded_rectangle((12,336,988,610),radius=10,fill='#101b1a',outline='#55716a',width=2)
  draw.line((146,492,831,492),fill='#a47b57',width=7)
  strip(children,'Reel left','v_phase','live-reel.png',48,(46,350,176,176))
  strip(children,'Reel right','v_phase','live-reel.png',48,(780,350,176,176))
  strip(children,'Capstan','v_roller','live-roller.png',32,(470,421,56,56))
  for i in range(4):
   x=312+i*94;strip(children,f'Head {i+1} state',f'e_h{i+1}_on','live-head.png',2,(x,521,62,62))
   txt(draw,(x+31,584),f'H{i+1}',20,accent,'ma')
 elif name=='CABINET':
  strip(children,'Playback device','l_device','live-device.png',9,(268,360,440,210))
 # Keep the Q-Link overlay strip free of editable widgets.
 draw.rectangle((1000,0,1279,627),fill='#1a2627')
 draw.line((1000,0,1000,627),fill=accent,width=2)
 txt(draw,(1140,48),'JERZY AUDIO',28,accent,'ma')
 txt(draw,(1140,94),'MAGNETIC',23,'#dfe5dc','ma')
 txt(draw,(1140,124),'TAPE MACHINE',23,'#dfe5dc','ma')
 for i,(g,label) in enumerate(zip(groups,('LIVE / ROUTE / XY','TAPE','ECHO','HEADS','DOUBLE','LO-FI'))):
  yy=204+i*53
  if i==key:draw.rounded_rectangle((1014,yy-5,1266,yy+33),radius=6,fill='#354844',outline=accent,width=1)
  txt(draw,(1028,yy),label,21,accent if key==i else '#9eb1ab')
 fn=f'panel-{key+1}-{sub+1}.png';im.save(path/fn,optimize=True)
 bg=t['componentDefinition']['backgroundData']
 for key_ in ['focussed','unfocussed']:bg[key_]['image']=fn
q['Program Mode Q-Links']=dict(qm[0]['Q-Links'])
# Remove images no live component references, avoiding extra decoded asset footprint.
reference_text=json.dumps(tui)
for filename in ('knob_128.png','fader_h_uni.png','fader_h_bi.png','toggle_on.png','toggle_off.png'):
 if filename not in reference_text and (path/filename).is_file():(path/filename).unlink()
assert all(v==-1 or v not in (indices['v_in'],indices['v_out'],indices['v_phase'],indices['v_roller']) for row in qm for v in row['Q-Links'].values())
for t,e in zip(tabs,qm):
 assert (t['fnKeyIndex']+1,t['fnKeySubIndex']+1)==(e['Tab'],e['SubTab'])
 for c in t['componentDefinition']['componentsData']:
  x,y,w,h=map(int,c['bounds']['bounds'].split());assert x>=0 and y>=0 and x+w<=1000 and y+h<=628
(path/'TUI.json').write_text(json.dumps(tui,indent=2,ensure_ascii=False)+'\n')
(path/'Q-Links.json').write_text(json.dumps(q,indent=2,ensure_ascii=False)+'\n')
print(f'PASS {len(tabs)} pages, exact-size native artwork and six host tab groups')
