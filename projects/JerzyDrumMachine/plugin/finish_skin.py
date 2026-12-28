"""Run after SDK generation. Pair sub-tabs with Q-Link maps and build a real step strip."""
import copy,json,sys
from pathlib import Path
from PIL import Image,ImageDraw
root=Path(sys.argv[1])
tui=root/'TUI.json'
links=root/'Q-Links.json'
ui=json.loads(tui.read_text())
ql=json.loads(links.read_text())
data=ui['pageData']
defs=data['componentDefinitions']['localComponentDefinitions']
tabs=data['tabs']
maps=ql['Screen Mode Q-Links']['map']
# Function keys correspond to percussion families. Repeated presses cycle sub-tabs.
groups=[[0,8,9,10,11],[1,12,13,14,15],[2,16,17],[3,19,18],[4,6,7],[5]]
assert sorted(sum(groups,[]))==list(range(len(tabs))) and len(tabs)==len(maps)==20
for fn,group in enumerate(groups):
 for sub,i in enumerate(group):
  tabs[i].update(fnKeyIndex=fn,fnKeySubIndex=sub)
  maps[i].update(Tab=fn+1,SubTab=sub+1)
# Derive compact real buttons from the SDK toggle (preserves its gesture and parameter binding).
toggle=next(x for x in defs if x['key']=='toggle')
for k in range(16):
 key=copy.deepcopy(toggle)
 key['key']='DrumStep'+str(k+1)
 children=key['value']['componentsData']
 children[:]=[c for c in children if c['componentData']['type'] in ('Focus','Button')]
 for c in children:
  c['bounds']['bounds']='0 0 74 105'
  if c['componentData']['type']!='Button':continue
  for state in ['off','on']:
   name='step%d_%s.png'%(k+1,state)
   c['componentData']['data'][state+'Image']=name
   im=Image.new('RGB',(74,105),'#1b191c')
   d=ImageDraw.Draw(im)
   d.ellipse((27,3,47,23),fill='#ff5366' if state=='on' else '#512931')
   d.rounded_rectangle((2,32,71,101),4,fill='#982339' if state=='on' else '#504f54',outline='#858386')
   glyph=Image.new('L',(18,14))
   ImageDraw.Draw(glyph).text((9,7),str(k+1),fill=255,anchor='mm')
   im.paste('#f6f1e8',(10,45,64,87),glyph.resize((54,42)))
   im.save(root/name)
 defs.append(key)
def components(i):
 return tabs[i]['componentDefinition']['componentsData']
for i in range(8,19):
 steps=components(i)
 assert len(steps)==16
 for k,step in enumerate(steps):
  step['componentData']['type']='DrumStep'+str(k+1)
  step['bounds']['bounds']=f'{3+80*k} 504 74 105'
 # One contiguous hardware bank per quartet. Preserve the SDK's bottom-up numbering.
 old=maps[i]['Q-Links'].copy()
 maps[i]['Bank Direction']='Column'
 for k in range(16):
  maps[i]['Q-Links']['Q-Link '+str(1+4*(k//4)+3-k%4)]=old['Q-Link '+str(13+k%4-4*(k//4))]
 tabs[i]['qlinkBoundsData']=[f'{320*j} 498 319 119' for j in range(4)]
 # Use the upper area to edit the same instrument family while entering steps.
 family=0 if i<12 else 1 if i<16 else 2 if i<18 else 3
 for k,c in enumerate(components(family)[:12]):
  item=copy.deepcopy(c)
  item['bounds']['bounds']=f'{23+k%4*320} {45+k//4*150} 278 107'
  steps.append(item)
# Put an immediately playable bass-drum row underneath the four front-panel columns.
for k,c in enumerate(components(0)):
 c['bounds']['bounds']=f'{23+k%4*320} {15+k//4*119} 278 107'
tabs[0]['qlinkBoundsData']=[f'{13+320*j} 5 298 473' for j in range(4)]
components(0).extend(copy.deepcopy(components(8)[:16]))
for i in range(8,19):
 assert sorted(maps[i]['Q-Links'].values())==list(range(76+(i-8)*16,92+(i-8)*16))
for tab,m in zip(tabs,maps):
 assert (tab['fnKeyIndex']+1,tab['fnKeySubIndex']+1)==(m['Tab'],m['SubTab'])
 for c in tab['componentDefinition']['componentsData']:
  x,y,w,h=map(int,c['bounds']['bounds'].split())
  assert x>=0 and y>=0 and x+w<=1280 and y+h<=628
tui.write_text(json.dumps(ui,indent=2))
links.write_text(json.dumps(ql,indent=2))
