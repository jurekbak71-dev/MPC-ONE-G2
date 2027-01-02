"""Generate the actual single-screen MPC skin and its original filmstrip assets."""
import sys, json, math, random
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
sdk=Path(sys.argv[1]).resolve(); sys.path.insert(0,str(sdk/'tools'))
import gen_ui as g
root=Path(__file__).resolve().parent
skins=root/'skins'; skins.mkdir(exist_ok=True)
params=json.loads((root/'parameters.json').read_text())['params']
def font(size):
    for path in [sdk/'tools/fonts/TitilliumWeb-Bold.ttf',Path('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf')]:
        if path.exists(): return ImageFont.truetype(str(path),size)
    return ImageFont.load_default(size=size)
def center(draw,xy,text,size,fill):
    draw.text(xy,text,font=font(size),fill=fill,anchor='mm',stroke_width=0)
# dark brushed steel + copper rails, physically drawn assets for plugin only
bg=Image.new('RGB',(1280,628),(17,22,28)); d=ImageDraw.Draw(bg)
rng=random.Random(137)
for y in range(628):
    n=rng.randrange(0,7); d.line((0,y,1280,y),fill=(21+n,27+n,34+n))
d.rounded_rectangle((4,4,654,480),radius=11,fill=(32,39,45),outline=(125,137,148),width=2)
d.rounded_rectangle((662,4,1018,480),radius=11,fill=(25,32,38),outline=(174,114,65),width=2)
d.rounded_rectangle((4,486,1018,624),radius=11,fill=(31,38,44),outline=(174,114,65),width=2)
for x in [9,171,333,495]:
    for y in [7,125,243,361]:
        d.rounded_rectangle((x,y,x+153,y+115),radius=8,outline=(77,86,94),width=1)
d.rectangle((1025,0,1279,627),fill=(13,18,24))
bg.save(skins/'panel.png')
frames=81
def strip(name,w,h,paint,n=frames):
    im=Image.new('RGBA',(w,h*n))
    for k in range(n):
        frame=Image.new('RGBA',(w,h),(0,0,0,0)); paint(frame,k/(n-1));im.paste(frame,(0,k*h))
    im.save(skins/name)
def knob(im,v):
    # supersampled dial, engraved metallic top and copper ring
    size=im.width; m=3; h=Image.new('RGBA',(size*m,size*m),(0,0,0,0)); d=ImageDraw.Draw(h); c=size*m/2
    def ellipse(r,fill,outline=None,width=1):d.ellipse((c-r,c-r,c+r,c+r),fill=fill,outline=outline,width=width)
    ellipse(c-2,(9,12,15,255),(150,157,164,255),3)
    ellipse(c-8,(30,34,41,255),(191,126,69,255),4)
    for n in range(25):
        a=math.radians(135+n*270/24)
        d.line((c+math.cos(a)*(c-8),c+math.sin(a)*(c-8),c+math.cos(a)*(c-14),c+math.sin(a)*(c-14)),fill=(210,212,214,220),width=2)
    for r in range(int(c-18),0,-1):
        shade=132+int(35*(1-r/(c-18)));ellipse(r,(shade,shade+5,shade+8,255))
    ellipse(c-22,None,(222,225,230,255),3)
    a=math.radians(135+270*v)
    d.line((c+math.cos(a)*(c-40),c+math.sin(a)*(c-40),c+math.cos(a)*(c-18),c+math.sin(a)*(c-18)),fill=(15,75,182,255),width=10)
    d.line((c+math.cos(a)*(c-38),c+math.sin(a)*(c-38),c+math.cos(a)*(c-19),c+math.sin(a)*(c-19)),fill=(105,201,255,255),width=4)
    im.alpha_composite(h.resize((size,size),Image.Resampling.LANCZOS))
strip('dial.png',72,72,knob)
def button(name,label,w,h,active):
    im=Image.new('RGBA',(w,h),(0,0,0,0)); d=ImageDraw.Draw(im)
    d.rounded_rectangle((1,1,w-2,h-2),radius=9,fill=(12,15,18),outline=(150,158,165),width=2)
    d.rounded_rectangle((5,5,w-6,h-6),radius=7,fill=(48,64,61) if active else (48,54,60),outline=(87,103,109),width=2)
    d.line((12,8,w-12,8),fill=(132,144,148),width=2)
    d.ellipse((10,h//2-6,22,h//2+6),fill=(31,240,116) if active else (245,61,65))
    center(d,(w/2+6,h/2),label,(19 if name.startswith('riff_') and len(label)>7 and w<180 else 23) if w>120 else 19,(255,255,255))
    im.save(skins/(name+('_on.png' if active else '_off.png')))
def track(im,v):
    d=ImageDraw.Draw(im);w,h=im.size
    d.rounded_rectangle((1,1,w-2,h-2),radius=8,fill=(10,16,24),outline=(120,129,140),width=2)
    d.rounded_rectangle((10,12,w-11,h-13),radius=5,fill=(29,45,63))
    x=10+int(v*(w-20));d.rectangle((10,12,x,h-13),fill=(26,118,231))
    d.rounded_rectangle((max(5,x-8),5,min(w-6,x+8),h-6),radius=4,fill=(206,221,233))
strip('touch.png',700,60,track,41)
def meter(im,v):
    d=ImageDraw.Draw(im); w,h=im.size
    d.rounded_rectangle((0,0,w-1,h-1),radius=4,fill=(7,12,16),outline=(85,104,121))
    db=20*math.log10(max(v,1e-6)); frac=max(0,min(1,(db+60)/60)); cells=int(frac*25)
    for i in range(25):
        col=(32,177,255) if i<20 else (240,177,53) if i<23 else (245,68,67)
        d.rectangle((3+i*11,4,11+i*11,h-5),fill=col if i<cells else (27,39,49))
strip('meter.png',280,27,meter)
# Exact parameter index binding; all sixteen primary parameters in single tab.
obj=g.obj; entry=g.entry; D=[('Data','Parameter 0')]
def text(n,txt,bounds,height=24,param=0,kind='Text',color='ffffffff'):
    return entry(n,'Label',g.label_data(kind,color,height,'horizontallyCentred verticallyCentred',text=txt if kind=='Text' else None,weight='Bold'),bounds,'No','Show','Always',[('Data',f'Parameter {param}')])
def image(n,img,box,param=None):
    data=obj(('version',2),('imageType','Regular' if param is None else 'FilmStrip'),('colour','0'),('image',img))
    if param is not None:data.extend([('numFrames',frames),('handleName','Data')])
    return entry(n,'Image',data,box,'No','Show','Always',[] if param is None else [('Data',f'Parameter {param}')])
children=[image('panel','panel.png','0 0 1280 628')]
dial_children=[
 entry('focus','Focus',g.focus_data('ff35b9ff'),'0 0 153 115','No','Show','WhenFocussed'),
 entry('name','Label',g.label_data('Name','ffffffff',23,'horizontallyCentred verticallyCentred',weight='Bold'),'0 0 153 27','No','Show','Always'),
 entry('dial','Knob',g.knob_filmstrip_data('dial.png',frames,'Vertical'),'40 25 72 72','No','Show','Always'),
 entry('value','Label',g.label_data('Value','ffbde9ff',22,'horizontallyCentred verticallyCentred',weight='Bold'),'0 94 153 23','No','Show','Always')]
defs=[('dial',g.component_definition(g.control_actions('knob overlay'),dial_children,'00000000')),
 ('knob overlay',g.overlay_component('KnobOverlay',g.knob_overlay_data(False),'0'))]
for i in range(16):
    x=9+162*(i%4); y=7+118*(i//4)
    children.append(entry(params[i]['id'],'dial',obj(('version',1),('handleName','Data')),f'{x} {y} 153 115','Yes','Show','Always',[('Data',f'Parameter {i}')]))
# eight radio pads, 5 styles and 3 models, state follows actual same choice parameter as knob
labels=[('Finger',2,0,5),('Pick',2,1,5),('Slap',2,2,5),('Pop',2,3,5),('Mute',2,4,5),('P-style',1,0,3),('J-style',1,1,3),('Fretless',1,2,3)]
for i,(label,p,id,n) in enumerate(labels):
    name=f'pad{i}';w,h=164,72
    for active in (False,True):button(name,label,w,h,active)
    x=672+172*(i%2);y=10+82*(i//2)
    children.append(entry(name,'Button',g.button_data(name+'_on.png',name+'_off.png',id,n),f'{x} {y} {w} {h}','No','Show','Always',[('Data',f'Parameter {p}')]))
for i,label in enumerate(['AMP','COMP','CAB','LEGATO']):
    name=f'switch{i}';w,h=156,55
    for active in (False,True):button(name,label,w,h,active)
    children.append(entry(name,'Button',g.button_data(name+'_on.png',name+'_off.png',1,1),f'{9+i*162} 493 {w} {h}','No','Show','Always',[('Data',f'Parameter {16+i}')]))
children.extend([text('touch_name','TOUCH MORPH','10 553 245 45',24,20),entry('touch','Knob',g.knob_filmstrip_data('touch.png',41,'Horizontal'),'275 553 700 60','Yes','Show','Always',[('Data','Parameter 20')]),
 text('meters','OUTPUT L / R','670 345 345 32',24),
 text('L','L','675 385 31 27',23),image('meter_l','meter.png','711 385 280 27',21),
 text('R','R','675 422 31 27',23),image('meter_r','meter.png','711 422 280 27',22)])
replace=[obj(('key',f'Parameter {p["index"]}'),('value',p['choices'])) for p in params if p['choices']]
tab=obj(('version',1),('tabName','BASS'),('fnKeyIndex',0),('fnKeySubIndex',0),('componentDefinition',g.component_definition([],children,'ff171e25')),('qlinkBoundsData',[f'{9+162*c} 7 153 469' for c in range(4)]))
# Riff page: 8 chord slots + 8 Q-Link controls, separate controls for audition/export.
riff_ids=list(range(23,39))
riff_bg=bg.copy(); rd=ImageDraw.Draw(riff_bg)
rd.rounded_rectangle((662,4,1018,480),radius=11,fill=(25,32,38),outline=(174,114,65),width=2)
for i in range(5):
    x=672+172*(i%2);y=7+118*(i//2)
    rd.rounded_rectangle((x,y,x+153,y+115),radius=8,outline=(77,86,94),width=1)
rd.rounded_rectangle((4,486,1018,624),radius=11,fill=(31,38,44),outline=(174,114,65),width=2)
riff_bg.save(skins/'riff_panel.png')
riff_children=[image('riff_panel','riff_panel.png','0 0 1280 628')]
riff_knobs=[]
for i,pidx in enumerate(riff_ids):
    x=9+162*(i%4);y=7+118*(i//4)
    riff_knobs.append((pidx,x,y))
for i,pidx in enumerate(range(39,44)):
    riff_knobs.append((pidx,672+172*(i%2),7+118*(i//2)))
for pidx,x,y in riff_knobs:
    riff_children.append(entry(params[pidx]['id'],'dial',obj(('version',1),('handleName','Data')),f'{x} {y} 153 115','Yes','Show','Always',[('Data',f'Parameter {pidx}')]))
riff_buttons=[
 ('riff_stop','STOP',44,0,3,9,493,156,55),
 ('riff_preview','PREVIEW',44,1,3,171,493,156,55),
 ('riff_sync','SYNC',44,2,3,333,493,156,55),
 ('riff_export','EXPORT MIDI',47,1,1,495,493,203,55),
 ('riff_loop','LOOP',45,1,1,672,371,156,55),
 ('riff_new','GENERATE',46,1,1,844,371,156,55)]
for name,label,pidx,bid,n,x,y,w,h in riff_buttons:
    for active in (False,True):button(name,label,w,h,active)
    riff_children.append(entry(name,'Button',g.button_data(name+'_on.png',name+'_off.png',bid,n),f'{x} {y} {w} {h}','No','Show','Always',[('Data',f'Parameter {pidx}')]))
riff_children.extend([text('chord_hint','1 CHORD / BAR','844 264 155 32',18),
 text('chord_hint2','SKIP --','844 300 155 32',18),
 text('export_status_name','MIDI EXPORT','710 492 292 27',21),
 text('export_status','', '710 521 292 27',21,48,'Value'),
 text('riff_hint','PREVIEW: LOCAL  /  SYNC: MPC TRANSPORT','10 557 990 45',24)])
riff_tab=obj(('version',1),('tabName','RIFF'),('fnKeyIndex',1),('fnKeySubIndex',0),('componentDefinition',g.component_definition([],riff_children,'ff171e25')),('qlinkBoundsData',[f'{9+162*c} 7 153 469' for c in range(4)]))
tui=obj(('pageData',obj(('version',1),('componentDefinitions',obj(('version',2),('importFiles',[]),('localComponentDefinitions',[obj(('key',n),('value',v)) for n,v in defs]))),('replacementStrings',replace),('info',obj(('version',1),('type','CompleteDescription'))),('tabs',[tab,riff_tab]))))
qmap={g.slot_qlink(i//4,i%4):i for i in range(16)}
rmap={g.slot_qlink(i//4,i%4):pidx for i,pidx in enumerate(riff_ids)}
ql=obj(('version',4),('info',obj(('version',1),('type','CompleteDescription'))),('Screen Mode Q-Links',obj(('version',4),('map',[obj(('Tab',1),('SubTab',1),('Bank Direction','Column'),('Q-Links',obj(*[(f'Q-Link {q}',qmap[q]) for q in range(1,17)]))),obj(('Tab',2),('SubTab',1),('Bank Direction','Column'),('Q-Links',obj(*[(f'Q-Link {q}',rmap[q]) for q in range(1,17)])))]))),('Program Mode Q-Links',obj(*[(f'Q-Link {i+1}',i) for i in range(16)])))
(skins/'TUI.json').write_text(g.dump_json(tui)+'\n');(skins/'Q-Links.json').write_text(g.dump_json(ql)+'\n')
print('Two pages, separate 16-Q-Link mappings; BASS preserved, RIFF controls within safe width 1025.')
# Static visual proof; not hardware screenshot
preview=bg.convert('RGBA'); d=ImageDraw.Draw(preview)
dial=Image.open(skins/'dial.png')
for i,p in enumerate(params[:16]):
    x=9+162*(i%4);y=7+118*(i//4)
    center(d,(x+76,y+13),p['name'],22,'white')
    v=(p['default']-p['min'])/max(.0001,p['max']-p['min']);k=round(v*(frames-1))
    preview.alpha_composite(dial.crop((0,k*72,72,k*72+72)),(x+40,y+25))
    st=p['choices'][round(p['default'])] if p['choices'] else f'{p["default"]:.2f}'.rstrip('0').rstrip('.')
    center(d,(x+76,y+106),st,22,(189,233,255))
for i,(label,p,id,n) in enumerate(labels):
    name=f'pad{i}';preview.alpha_composite(Image.open(skins/(name+('_on.png' if id==params[p]['default'] else '_off.png'))),(672+172*(i%2),10+82*(i//2)))
for i in range(4):preview.alpha_composite(Image.open(skins/(f'switch{i}'+('_on.png' if params[16+i]['default'] else '_off.png'))),(9+162*i,493))
center(d,(132,575),'TOUCH MORPH',24,'white')
preview.alpha_composite(Image.open(skins/'touch.png').crop((0,0,700,60)),(275,553))
center(d,(842,361),'OUTPUT L / R',24,'white')
for j,y in enumerate([385,422]):
    center(d,(691,y+13),'LR'[j],23,'white')
    preview.alpha_composite(Image.open(skins/'meter.png').crop((0,0,280,27)),(711,y))
preview.save(root/'GUI-preview.png')

# Static visual proof of RIFF page, using actual skin images and parameter defaults.
preview=riff_bg.convert('RGBA');d=ImageDraw.Draw(preview)
for pidx,x,y in riff_knobs:
    p=params[pidx];center(d,(x+76,y+13),p['name'],22,'white')
    v=(p['default']-p['min'])/max(.0001,p['max']-p['min']);k=round(v*(frames-1))
    preview.alpha_composite(dial.crop((0,k*72,72,k*72+72)),(x+40,y+25))
    st=p['choices'][round(p['default'])] if p['choices'] else f'{p["default"]:.2f}'.rstrip('0').rstrip('.')
    center(d,(x+76,y+106),st,22,(189,233,255))
for name,label,pidx,bid,n,x,y,w,h in riff_buttons:
    preview.alpha_composite(Image.open(skins/(name+('_on.png' if params[pidx]['default']==bid else '_off.png'))),(x,y))
center(d,(921,280),'1 CHORD / BAR',18,'white');center(d,(921,316),'SKIP --',18,'white')
center(d,(856,505),'MIDI EXPORT',21,'white');center(d,(856,534),'Ready',21,(189,233,255))
center(d,(505,580),'PREVIEW: LOCAL  /  SYNC: MPC TRANSPORT',24,'white')
preview.save(root/'GUI-riff-preview.png')
