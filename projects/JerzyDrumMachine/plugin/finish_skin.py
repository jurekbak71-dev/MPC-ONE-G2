"""Install six touch tabs with fixed Q-Link banks and a common part/step editor."""
import copy,json,sys
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
root=Path(sys.argv[1])
params=json.loads(Path(sys.argv[2]).read_text())['params']
path=root/'TUI.json'
ui=json.loads(path.read_text())
data=ui['pageData']
defs=data['componentDefinitions']['localComponentDefinitions']
tabs=data['tabs']
maps=json.loads((root/'Q-Links.json').read_text())['Screen Mode Q-Links']['map']
assert [t['tabName'] for t in tabs]==['DRUMS','SAMPLE','MULTI','SEQ','FX','MIX']
assert len(maps)==6 and len(params)==596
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
  size=len(params[selector]['choices'])
  b.update(version=2,additionalInvalidatingHandles=[f'IndexedEnabling/{value}/{size}/Parameter {selector}'])
 return c

# Compact knobs on MULTI leave space for all sixteen USER controls in place.
for name in ['knobUni','knobBi','knobUniMenu']:
 obj=copy.deepcopy(definition(name))
 for c in obj['componentsData']:
  d=c['componentData']
  if d['type']=='Focus':c['bounds']['bounds']='0 0 210 107'
  if d['type']=='Knob':c['bounds']['bounds']='3 15 77 77'
  if d['type']=='Label':
   title=d['data']['type']=='Name'
   c['bounds']['bounds']='83 15 125 35' if title else '83 52 125 38'
   d['data']['textStyle']['font']['height']=19. if title else 22.
 defs.append(dict(key='Mini'+name,value=obj))
known={x['key'] for x in data['replacementStrings']}
for p in params:
 key='Parameter '+str(p['index'])
 if p['choices'] and key not in known:
  data['replacementStrings'].append(dict(key=key,value=p['choices']))

def button(name,title,w,h,index,count):
 step=count==1
 a=copy.deepcopy(next(c for c in definition('toggle')['componentsData'] if c['componentData']['type']=='Button'))
 a['componentData']['name']=name
 a['bounds']['bounds']=f'0 0 {w} {h}'
 info=a['componentData']['data']
 info.update(buttonId=index,numButtonsInGroup=count)
 font=ImageFont.truetype('DejaVuSans-Bold.ttf',30 if step else 26)
 for state in ['off','on']:
  lit=state=='on'
  file=name+'_'+state+'.png'
  info[state+'Image']=file
  im=Image.new('RGB',(w,h),'#1b191c')
  d=ImageDraw.Draw(im)
  if step:
   d.ellipse((w//2-8,5,w//2+8,21),fill='#ff5366' if lit else '#44232a')
  top=24 if step else 2
  fill='#a8243c' if lit else ('#46444a' if step else '#2d2b30')
  if step and int(title)%4==1 and not lit:fill='#59565d'
  d.rounded_rectangle((1,top,w-2,h-3),6,fill=fill,outline='#fb6078' if lit else '#69676e')
  d.text((w//2,(top+h)//2-2),title,font=font,anchor='mm',fill='#fffaf6')
  im.save(root/file)
 return a

selector=copy.deepcopy(definition('toggle'))
selector['componentsData']=[]
for i,title in enumerate(params[73]['choices']):
 c=button('Part'+str(i),title,110,66,i,11)
 c['bounds']['bounds']=f'{116*i} 0 110 66'
 selector['componentsData'].append(c)
defs.append(dict(key='PartBar',value=selector))
for i in range(16):
 key='DrumStep'+str(i+1)
 obj=copy.deepcopy(definition('toggle'))
 obj['componentsData']=[button(key,str(i+1),76,137,1,1)]
 defs.append(dict(key=key,value=obj))


# Shorten fixed rows to make room for a taller 16-step strip.
for key in ['knobUni','knobBi','knobUniMenu','MiniknobUni','MiniknobBi','MiniknobUniMenu','toggle']:
 for c in definition(key)['componentsData']:
  x,y,w,h=map(int,c['bounds']['bounds'].split())
  c['bounds']['bounds']=f'{x} {max(0,y-6)} {w} {min(h,97)}'
# Touch-only controls alongside the four complete Q-Link banks.
for i,(tab,m) in enumerate(zip(tabs,maps)):
 assert (tab['fnKeyIndex'],tab['fnKeySubIndex'],m['Tab'],m['SubTab'])==(i,0,i+1,1)
 assert len(m['Q-Links'])==16 and min(m['Q-Links'].values())>=0
 items=tab['componentDefinition']['componentsData']
 assert len(items)==16
 # 4 columns of 278px, with room for an extra column on DRUMS/SAMPLE.
 for j,c in enumerate(items):
  c['bounds']['bounds']=f'{21+j%4*320} {j//4*98} 278 97'
 tab['qlinkBoundsData']=[f'2 {98*j} 1276 97' for j in range(4)]
 if i in range(6):
  # A separate touch strip uses compact controls, not additional sub-tabs.
  for j,c in enumerate(items):
   x=4+j%4*224
   if c['componentData']['type']=='toggle':
    c['componentData']['type']='SmallSwitch'
   else:c['componentData']['type']='Mini'+c['componentData']['type']
   c['bounds']['bounds']=f'{x} {98*(j//4)} 210 97'
  tab['qlinkBoundsData']=[f'2 {98*j} 891 97' for j in range(4)]
 def extra(j,idx,condition=None,kind=None):
  par=params[idx]
  if kind is None:kind='SmallSwitch' if par['kind']=='bool' else 'MiniknobUniMenu' if par['kind']=='choice' else 'MiniknobUni'
  item=bind(idx,kind,898+190*(j%2),98*(j//2),190,97,condition)
  if kind.startswith('Mini'):item['componentData']['type']=kind.replace('Mini','Side')
  items.append(item)
  return item
 if i==0:
  for t in range(4):extra(0,42+t,(73,t))
  for j,index in enumerate([312,315,414,294,295,296,297],1):extra(j,index)
 if i==1:
  for t in (8,9):extra(0,46+3*(t-8),(73,t))
  for j,index in enumerate([312,315,414,294,295,296,297],1):extra(j,index)
 if i==2:
  extra(0,410,(73,10))
  for group,ids in enumerate([[54,55,56,57,53,59,60],[61,62,63,58,59,60],
                              [64,53,58,59,60,40,41],[252,253,254,53,58,59,60],
                              [255,256,257,258,259,260,262],[263,264,265,266,261,260,259]],1):
   for j,index in enumerate(ids,1):extra(j,index,(410,group))
 if i==4:
  for j,index in enumerate([531,532,528,533,530,529,290,534]):
   extra(j,index,kind='Readout' if index in (533,534) else None)
 if i==5:
  for j,index in enumerate(range(519,527)):extra(j,index)
 if i==3:
  for j,index in enumerate(range(318,326)):extra(j,index)
 items.append(bind(535,'ViewProbe',1,620,2,2))
 items.append(bind(527,'RunningLight',2,461,1276,16))
 items.append(bind(73,'PartBar',5,394,1270,66))
 for k in range(16):
  items.append(bind((580 if i==5 else 328)+k,'DrumStep'+str(k+1),2+80*k,477,76,137))
for kind in ['knobUni','knobBi','knobUniMenu']:
 obj=copy.deepcopy(definition('Mini'+kind))
 for c in obj['componentsData']:
  x,y,w,h=map(int,c['bounds']['bounds'].split())
  c['bounds']['bounds']=f'{x} {y} {min(188-x,w)} {h}'
  if c['componentData']['type']=='Label':c['componentData']['data']['textStyle']['font']['height']=17.
 defs.append(dict(key='Side'+kind,value=obj))
small=copy.deepcopy(definition('toggle'))
for c in small['componentsData']:
 a=c['componentData']
 if a['type']=='Focus':c['bounds']['bounds']='0 0 188 97'
 if a['type']=='Label':
  title=a['data']['type']=='Name'
  a['data']['textStyle']['font']['height']=18.
  c['bounds']['bounds']='5 0 180 30' if title else '6 40 77 40'
 if a['type']=='Button':c['bounds']['bounds']='95 26 84 68'
defs.append(dict(key='SmallSwitch',value=small))
# One readout for the current bank. Frame zero is dark.
strip=Image.new('RGB',(1276,17*16),'#1b191c')
draw=ImageDraw.Draw(strip)
for j in range(16):
 x=38+80*j;y=16*(j+1)+8
 draw.rounded_rectangle((x-25,y-6,x+25,y+5),5,fill='#39ff8b')
strip.save(root/'playhead.png')
led=copy.deepcopy(definition('knobUni'))
led['componentsData']=[next(c for c in led['componentsData'] if c['componentData']['type']=='Knob')]
light=led['componentsData'][0]
light['bounds']['bounds']='0 0 1276 16'
light['componentData']['data'].update(filmStrip='playhead.png',numFrames=17)
led['ignoreMousePresses']=True
defs.append(dict(key='RunningLight',value=led))
for name in ['Readout','ViewProbe']:
 obj=copy.deepcopy(definition('MiniknobUni'))
 obj['ignoreMousePresses']=True
 obj['componentsData']=[c for c in obj['componentsData'] if c['componentData']['type']=='Label' and (name=='Readout' or c['componentData']['data']['type']!='Name')]
 for c in obj['componentsData']:
  title=c['componentData']['data']['type']=='Name'
  c['bounds']['bounds']=('10 12 168 32' if title else '10 48 168 36') if name=='Readout' else '0 0 2 2'
  c['componentData']['data']['textStyle']['font']['height']=23. if name=='Readout' else 1.
 defs.append(dict(key=name,value=obj))
# Size each caption against the available width rather than shrinking a whole row.
f=ImageFont.truetype('DejaVuSans.ttf',100)
made=set()
for tab in tabs:
 for item in tab['componentDefinition']['componentsData']:
  kind=item['componentData']['type']
  if kind.startswith('DrumStep') or kind in ('PartBar','RunningLight','ViewProbe','Readout'):continue
  idx=int(item['handle remapping']['map'][0]['value'].split()[1])
  key=kind+'P'+str(idx)
  item['componentData']['type']=key
  if key in made:continue
  made.add(key)
  obj=copy.deepcopy(definition(kind))
  for component in obj['componentsData']:
   d=component['componentData']
   if d['type']!='Label':continue
   title=d['data']['type']=='Name'
   par=params[idx]
   width=int(component['bounds']['bounds'].split()[2])
   candidates=[par['name']] if title else par['choices'] or [par['display'],'-00.00']
   extent=max(f.getlength(v) for v in candidates)
   size=max(17,min(30 if title else 28,int(106*(width-3)/max(extent,1))))
   d['data']['textStyle']['font']['height']=float(size)
  defs.append(dict(key=key,value=obj))
for tab in tabs:
 for t in range(11):
  for group in range(7):
   current={'Parameter 73':t,'Parameter 410':group}
   rects=[];hits=[]
   for item in tab['componentDefinition']['componentsData']:
    b=item['bounds']
    if any(int(h.split('/')[1])!=current[h.split('/')[-1]] for h in b.get('additionalInvalidatingHandles',[])):continue
    index=int(item['handle remapping']['map'][0]['value'].split()[1])
    if 328<=index<344 or 580<=index<596:hits.append(index)
    x,y,w,h=map(int,b['bounds'].split())
    assert x>=0 and y>=0 and x+w<=1280 and y+h<=628
    assert all(x+w<=a or a+c<=x or y+h<=b0 or b0+d<=y for a,b0,c,d in rects)
    rects.append((x,y,w,h))
   assert hits==(list(range(580,596)) if tab['tabName']=='MIX' else list(range(328,344)))
path.write_text(json.dumps(ui,indent=2))
