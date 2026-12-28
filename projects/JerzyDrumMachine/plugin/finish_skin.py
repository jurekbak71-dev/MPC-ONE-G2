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
assert len(maps)==6 and len(params)==290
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
   d['data']['textStyle']['font']['height']=20. if title else 23.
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
 font=ImageFont.truetype('DejaVuSans-Bold.ttf',24 if step else 22)
 for state in ['off','on']:
  lit=state=='on'
  file=name+'_'+state+'.png'
  info[state+'Image']=file
  im=Image.new('RGB',(w,h),'#1b191c')
  d=ImageDraw.Draw(im)
  if step:
   d.ellipse((w//2-8,5,w//2+8,21),fill='#ff5366' if lit else '#44232a')
  top=30 if step else 2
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
 obj['componentsData']=[button(key,str(i+1),74,109,1,1)]
 defs.append(dict(key=key,value=obj))

for i,(tab,m) in enumerate(zip(tabs,maps)):
 assert (tab['fnKeyIndex'],tab['fnKeySubIndex'],m['Tab'],m['SubTab'])==(i,0,i+1,1)
 items=tab['componentDefinition']['componentsData']
 for j,c in enumerate(items):
  x,y=21+j%4*320,j//4*107
  if i==2:
   c['componentData']['type']='Mini'+c['componentData']['type']
   c['bounds']['bounds']=f'{j%2*213+1} {j//2*107} 210 107'
  else:c['bounds']['bounds']=f'{x} {y} 278 107'
 tab['qlinkBoundsData']=(['0 0 426 214','0 214 426 214'] if i==2 else
                         [f'2 {107*j} 1276 107' for j in range((len(items)+3)//4)])
 if i==2:
  for mode,ids in enumerate([[54,55,56,57],[61,62,63],[252,253,254,64,255,256,257,258,259,260,261,262,263,264,265,266]]):
   for j,index in enumerate(ids):
    kind='knobUniMenu' if params[index]['kind']=='choice' else 'knobBi' if index in (57,253,261,262,265,266) else 'knobUni'
    items.append(bind(index,'Mini'+kind,428+213*(j%4),107*(j//4),210,107,(52,mode)))
 items.append(bind(73,'PartBar',5,430,1270,66))
 for t in range(11):
  tune,decay=(24+2*t,25+2*t) if t<8 else [(48,47),(51,50),(40,41)][t-8]
  sound=[tune,decay,2+2*t,3+2*t]
  rows={0:[sound],3:[sound,[268+2*t,269+2*t]],5:[[3+2*t,268+2*t,269+2*t,267]]}
  for row,indices in enumerate(rows.get(i,[])):
   for col,index in enumerate(indices):
    kind='toggle' if index>=267 else 'knobBi' if index in (tune,3+2*t) else 'knobUni'
    items.append(bind(index,kind,21+320*col,107*((2 if i==3 else 3)+row),278,107,(73,t)))
  for k in range(16):
   items.append(bind(76+t*16+k,'DrumStep'+str(k+1),3+80*k,505,74,109,(73,t)))
 for item in items:
  x,y,w,h=map(int,item['bounds']['bounds'].split())
  assert x>=0 and y>=0 and x+w<=1280 and y+h<=628
# Validate all 198 selection states, including hidden components and touch targets.
covered=set()
for tab in tabs:
 for t in range(11):
  for mode in range(3):
   visible=[]
   steps=[]
   for item in tab['componentDefinition']['componentsData']:
    b=item['bounds']
    if 'additionalInvalidatingHandles' in b:
     _,v,_,key=b['additionalInvalidatingHandles'][0].split('/')
     if int(v)!={'Parameter 73':t,'Parameter 52':mode}[key]:continue
    index=int(item['handle remapping']['map'][0]['value'].split()[1])
    covered.add(index)
    if 76<=index<252:steps.append(index)
    x,y,w,h=map(int,b['bounds'].split())
    assert all(x+w<=a or a+c<=x or y+h<=b0 or b0+d<=y for a,b0,c,d in visible)
    visible.append((x,y,w,h))
   assert steps==list(range(76+t*16,92+t*16))
assert covered==set(range(len(params))),set(range(len(params)))-covered
path.write_text(json.dumps(ui,indent=2))
