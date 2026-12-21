#!/usr/bin/env python3
"""Verify native-sized filmstrip/button frames, actual layout and unique native controls."""
import json,re,pathlib,sys
from collections import Counter
from PIL import Image
p=pathlib.Path(sys.argv[1])
t=json.loads((p/'TUI.json').read_text())
q=json.loads((p/'Q-Links.json').read_text())
params=json.loads(pathlib.Path(sys.argv[2]).read_text())['params']
def rect(e):return tuple(map(int,e['bounds']['bounds'].split()))
def box(r):x,y,w,h=r;return (x,y,x+w,y+h)
def intersects(a,b):
 x,y,r,d=box(a);X,Y,R,D=box(b)
 return min(r,R)>max(x,X) and min(d,D)>max(y,Y)
types={w['key']:w['value'] for w in t['pageData']['componentDefinitions']['localComponentDefinitions']}
def imsize(name):return Image.open(p/name).size
count=0
for name,defn in types.items():
 if not name.startswith(('knobUni','knobBi','toggle')):continue
 limit=122 if name.endswith('Compact') else 256
 for e in defn['componentsData']:
  x,y,w,h=rect(e);assert x>=0 and y>=0 and x+w<=232 and y+h<=limit,(name,e)
  typ=e['componentData']['type'];d=e['componentData']['data']
  if typ=='Knob' and d['knobType']=='FilmStrip':
   assert imsize(d['filmStrip'])==(w,h*d['numFrames']),(name,'knob size')
  if typ=='Button':
   assert imsize(d['onImage'])==imsize(d['offImage'])==(w,h),(name,'switch size')
  if typ in ('Knob','Button'):count+=1
seen=Counter()
for tab,qt in zip(t['pageData']['tabs'],q['Screen Mode Q-Links']['map']):
 es=tab['componentDefinition']['componentsData']
 slots=[e for e in es if e['componentData']['type'] in types]
 actual=set()
 for i,e in enumerate(slots):
  assert len(e['handle remapping']['map'])==1
  n=int(e['handle remapping']['map'][0]['value'].split()[-1])
  seen[n]+=1;actual.add(n)
  assert all(not intersects(rect(e),rect(z)) for z in slots[i+1:]),(tab['tabName'],'overlap')
 for e in es:
  x,y,w,h=rect(e);assert x>=0 and y>=0 and x+w<=1000 and y+h<=628
  d=e['componentData']['data'];kind=e['componentData']['type']
  if kind=='Image' and d.get('imageType')=='FilmStrip':
   assert imsize(d['image'])==(w,h*d['numFrames']),(tab['tabName'],d['image'],'strip dimensions')
  if kind=='XYPad':
   assert w>=900 and h>=380
   assert d['xPositionHandle']=='ResetOnGestureEnd/Parameter 118' and d['yPositionHandle']=='ResetOnGestureEnd/Parameter 119'
 assert actual=={v for v in qt['Q-Links'].values() if v!=-1},(tab['tabName'],actual,qt['Q-Links'])
expected=Counter(i for i,v in enumerate(params) if not v.get('telemetry'))
expected[next(i for i,v in enumerate(params) if v['id']=='t_enabled')]+=1
assert seen==expected,seen
print(f'PASS: {count} matched native-size widget definitions, each of {len(seen)} editable parameters, {sum(seen.values())} slots (Tape On shared with ROUTING); no slot overlap; exact Q-Link maps and filmstrip dimensions.')
