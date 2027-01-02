"""Install six touch tabs with fixed Q-Link banks and a common part/step editor."""
import copy,json,sys
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
root=Path(sys.argv[1])
params=json.loads(Path(sys.argv[2]).read_text())['params']
path=root/'TUI.json'
# Preserve both version fields of MPC overlays, in their original order.
def pairs(items):
 obj={}
 for key,value in items:
  if key in obj:
   assert key=='version' and '_baseVersion' not in obj
   key='_baseVersion'
  obj[key]=value
 return obj
ui=json.loads(path.read_text(),object_pairs_hook=pairs)
data=ui['pageData']
defs=data['componentDefinitions']['localComponentDefinitions']
tabs=data['tabs']
maps=json.loads((root/'Q-Links.json').read_text())['Screen Mode Q-Links']['map']
assert [t['tabName'] for t in tabs]==['DRUMS','SAMPLE','MULTI','SEQ','FX','MIX']
assert len(maps)==6 and len(params)==702
assert params[73]['choices']==['BD','SD','LT','HT','CH','OH','RS','CP','SP1','SP2','MULTI']
assert params[76]['name']=='BD 1' and params[251]['name']=='MULTI 16'
template=tabs[0]['componentDefinition']['componentsData'][0]
def definition(name):
 return next(x['value'] for x in defs if x['key']==name)
def bind(index,kind,x,y,w,h,condition=None):
 c=copy.deepcopy(template)
 c['componentData'].update(name=params[index]['name'],type=kind)
 c['handle remapping']['map'][0]['value']='Parameter '+str(index)
 b=c['bounds']
 b['bounds']=f'{x} {y} {w} {h}'
 if condition:
  selector,value=condition
  size=len(params[selector]["choices"]) or 2
  b.update(version=2,additionalInvalidatingHandles=[f'IndexedEnabling/{value}/{size}/Parameter {selector}'])
 return c

known={x['key'] for x in data['replacementStrings']}
for p in params:
 key='Parameter '+str(p['index'])
 if p['choices'] and key not in known:
  data['replacementStrings'].append(dict(key=key,value=p['choices']))
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import surface as panel
import shutil
for name in ['Rotary97','Run17']:shutil.copy(panel.art/(name+'.png'),root)
ql=root/'Q-Links.json'
qdata=json.loads(ql.read_text())
seen=set()
def register(key,obj):
 if key not in seen:
  defs.append(dict(key=key,value=obj));seen.add(key)
def add(kind,i,x,y,w,h,title,n,count,sel,v):
 key=f'{kind}{i}_{w}_{n}_'+title.replace(' ','').replace('-','')
 item=bind(i,key,x,y,w,h,(sel,v) if sel>=0 else None)
 if key in seen:return item
 if kind in ('key','step'):
  obj=copy.deepcopy(definition('toggle'))
  a=next(c for c in obj['componentsData'] if c['componentData']['type']=='Button')
  a['bounds']['bounds']=f'0 0 {w} {h}'
  info=a['componentData']['data']
  info.update(buttonId=n,numButtonsInGroup=count)
  for state in ('off','on'):
   f=key+state+'.png'
   info[state+'Image']=f
   panel.face(w,h,title,state=='on',kind=='step',i in (72,575,629,320,321)).save(root/f)
  obj['componentsData']=[a]
 else:
  value=kind=='value'
  obj=copy.deepcopy(definition('knobUniMenu' if params[i]['choices'] else 'knobUni'))
  if i in (533,700,701) or 674<=i<=677:obj['ignoreMousePresses']=True
  for c in obj['componentsData']:
   d=c['componentData'];a=d['data']
   rect=f'0 0 {w} {h}'
   if d['type']=='Knob':
    if value:
     f=f'select{w}_{int(i>=641)}.png'
     if not (root/f).exists():
      tile=panel.face(w,h,'',False)
      film=Image.new('RGBA',(w,h*2))
      for j in range(2):film.paste(panel.face(w,h,'',True) if j and i>=641 else tile,(0,j*h))
      film.save(root/f)
     a.update(version=3,filmStrip=f,numFrames=2)
     handle=a.pop('handleName');a['dragOrientation']='Vertical';a['handleName']=handle
    else:
     rect='0 0 80 80';a.update(filmStrip='Rotary97.png',numFrames=97)
   if d['type']=='Label':
    label=a['type']=='Name'
    if label:a.update(type='Text',text=title)
    st=a['textStyle']
    if value:
     rect=f'6 {4 if label else h//2-4} {w-12} {h//2-4}'
     st['colour']='ff171c21' if label else 'ff005736'
     size=(22 if label else 26) if h>60 else 22
    else:
     rect='84 0 117 32' if label else '85 39 113 31'
     st['colour']='ffe6e6e9' if label else 'ff58ffac'
     size=23 if label else 24
     if len(title)>8 and label:size=22
     if not label and (i in (74,596,415,302) or 597<=i<=606):size=22
    st['font']['height']=float(size);st['justification']='horizontallyCentred verticallyCentred'
   c['bounds']['bounds']=rect
  obj['componentsData'].sort(key=lambda c:c['componentData']['type']=='Focus')
 register(key,obj)
 return item
for i,file,w,h,frames in [(527,'Run17.png',1278,16,17),(535,None,2,2,0)]:
 obj=copy.deepcopy(definition('knobUni'));obj['ignoreMousePresses']=True
 c=next(c for c in obj['componentsData'] if c['componentData']['name']==('knob' if file else 'value'))
 c['bounds']['bounds']=f'0 0 {w} {h}'
 if file:c['componentData']['data'].update(filmStrip=file,numFrames=frames)
 else:c['componentData']['data']['textStyle']['font']['height']=1.
 obj['componentsData']=[c];register('read'+str(i),obj)
tabs.append(copy.deepcopy(tabs[3]))
tabs[-1].update(tabName='SONG',fnKeySubIndex=1)
qm=qdata['Screen Mode Q-Links']['map']
qm.append(copy.deepcopy(qm[3]))
qm[-1]['SubTab']=2
def cell(p,row):
 if (p,row[6]) in [(3,'SONG'),(6,'BACK SEQ')]:
  r=list(row);r[7]=int(p==3);r[8]=2
  c=add(*r)
  c['handle remapping']['map'][0]['value']='CurrentSubTab'
  return c
 return add(*row)
for p,tab in enumerate(tabs):
 q=qdata['Screen Mode Q-Links']['map'][p]
 q['Bank Direction']='Column'
 for j,i in enumerate(panel.maps[p]):q['Q-Links'][f'Q-Link {13+j//4-4*(j%4)}']=i
 tab['qlinkBoundsData']=[f'{11+216*j} 41 211 338' for j in range(4)]
 body=tab['componentDefinition']
 bg=f'Panel{p}.png';panel.bg(p).save(root/bg)
 for state in ['focussed','unfocussed']:body['backgroundData'][state]['image']=bg
 body['componentsData']=[cell(p,row) for row in panel.items(p)]+[bind(527,'read527',1,497,1278,16),bind(651 if p==6 else 648+p,'read535',1278,495,2,2)]
tabs.insert(4,tabs.pop());qm.insert(4,qm.pop())
ql.write_text(json.dumps(qdata,indent=2))
# Drop only intermediate styling templates. All live controls and overlays stay.
used={c['componentData']['type'] for tab in tabs for c in tab['componentDefinition']['componentsData']}
defs[:]=[d for d in defs if d['key'] in used or 'overlay' in d['key'].lower()]
raw=json.dumps(ui,indent=2).replace('"_baseVersion":','"version":')
assert json.loads(raw,object_pairs_hook=pairs)==ui
for obj in defs:
 for c in obj['value']['componentsData']:
  d=c['componentData']
  if d['type'] in ('KnobOverlay','MenuOverlay'):
   assert list(d['data'])[:2]==['version','_baseVersion']
   assert d['data']['version']==(2 if d['type']=='KnobOverlay' else 1)
path.write_text(raw)
