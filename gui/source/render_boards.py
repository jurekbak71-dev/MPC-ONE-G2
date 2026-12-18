from PIL import Image,ImageDraw,ImageFont
import json
from pathlib import Path
R=Path(__file__).resolve().parents[1];A=R/'assets';O=R/'previews';O.mkdir(exist_ok=True)
D=json.loads((R/'parameter_map.json').read_text());m={p['id']:p for p in D['parameters']};s={p['id']:p['default'] for p in D['parameters']}
F='/usr/share/fonts/truetype/artifacts/inter/Inter_400Regular.ttf';FB='/usr/share/fonts/truetype/artifacts/inter/Inter_700Bold.ttf';FM='/usr/share/fonts/truetype/artifacts/dm-mono/DMMono_400Regular.ttf'
mods=list(D['banks']);accent=['#e1ac68','#91c2a0','#8fc2df','#cfa17a','#bcb58f'];white='#e5eadc';muted='#a9b5a5';border='#666f62'
def ft(size,b=False,mono=False):return ImageFont.truetype(FM if mono else FB if b else F,size)
def asset(n):return Image.open(A/(n+'.png')).convert('RGBA')
def value(p):
 v=p['default'];return p['options'][v] if p.get('options') else (str(v)+(' '+p['unit'] if p['unit'] else ''))
def render(page):
 im=asset('metal_dark');d=ImageDraw.Draw(im);i=mods.index(page);ac=accent[i]
 def rect(box,fill,outline=None,r=0,w=1):
  (d.rounded_rectangle(box,radius=r,fill=fill,outline=outline,width=w) if r else d.rectangle(box,fill=fill,outline=outline,width=w))
 def t(x,y,txt,size=12,color=white,b=False,mono=False,anchor='lm'):d.text((x,y),txt,font=ft(size,b,mono),fill=color,anchor=anchor)
 def paste(n,x,y,w=None,h=None,rot=0):
  a=asset(n);a=a.rotate(rot,resample=Image.Resampling.BICUBIC) if rot else a
  if w:a=a.resize((w,h or w),Image.Resampling.LANCZOS)
  im.alpha_composite(a,(x,y))
 def button(x,y,w,h,txt,on=False):
  rect((x,y,x+w,y+h),'#5f6e54' if on else '#373e36','#9ca68c' if on else '#667161',4);t(x+w/2,y+h/2,txt,11,white,True,anchor='mm')
 def field(x,y,w,label,txt):
  t(x,y+15,label,10,muted,True);off=max(67,len(label)*7+8);rect((x+off,y,x+w,y+32),'#141b16',border,4);t(x+off+9,y+16,txt,12,white,mono=True);t(x+w-11,y+16,'▾',12,muted,anchor='mm')
 # master header
 rect((0,0,1279,59),'#b6b9a7');d.line((0,59,1279,59),fill='#444c40',width=2);t(20,29,'MAGNETIC',29,'#202720',True);t(220,30,'TAPE MACHINE / JERZY AUDIO',10,'#434b40',True);t(439,28,'PRESET',10,'#41483d',True);rect((494,12,683,47),'#e2e4d3','#77806e',4);t(505,29,'Studio Warmth',13,'#242b22',True)
 for x,w,txt in [(690,59,'SAVE'),(755,75,'IMPORT'),(836,76,'EXPORT'),(918,74,'PAUSE')]:
  rect((x,12,x+w,47),'#d0d4c2','#77806e',4);t(x+w/2,30,txt,11,'#232a22',True,anchor='mm')
 rect((1050,14,1260,45),'#263229','#667361',4);t(1062,29,'● GUI DEMO · NO AUDIO',11,'#f1bc79',mono=True)
 rect((0,60,1279,108),'#202621')
 for j,name in enumerate(mods):
  x=12+j*252;rect((x,67,x+245,101),'#454b42' if page==name else '#333b33',accent[j] if page==name else border,4,2 if page==name else 1);paste('led_'+['amber','green','blue','amber','green'][j]+'_1',x+8,75,18);t(x+35,85,name,14,white,True);t(x+234,85,['Magnetics','4 heads','Doubletrack','Playback','Live control'][j],10,muted,anchor='rm')
 for box in [(12,118,651,467),(662,118,1013,467),(1024,118,1266,467),(12,478,1003,617),(1014,478,1266,617)]:rect(box,'#232a24',border,6)
 title={'TAPE':('MAGNETIC RECORDING','RECORD / REPRO'),'ECHO':('FOUR-HEAD LOOP','TAPE TRANSPORT'),'DECO':('DUAL DECK TRACKING','DECK A / DECK B'),'LO-FI':('PLAYBACK DEVICES','SPEAKER / ELECTRONICS'),'PERFORMANCE':('PERFORMANCE PADS','TOUCH · 4 × 4')}
 rect((13,119,650,157),'#3b4339',border,4);t(24,138,title[page][0],14,white,True);t(449,138,title[page][1],10,muted,mono=True,anchor='rm')
 if page!='PERFORMANCE':button(551,124,91,28,'● ACTIVE',True)
 if page=='TAPE':
  field(24,166,302,'MACHINE','Multitrack 24');field(338,166,301,'TAPE FORMULA','Standard ferric')
 elif page=='ECHO':
  field(24,166,235,'CLOCK','Free');field(271,166,240,'DIVISION','1/4');button(525,166,114,32,'POLARITY')
 elif page=='DECO':
  field(24,166,318,'MODE','Double Tracking');field(354,166,285,'MIX MODE','Sum')
 elif page=='LO-FI':
  field(24,166,360,'DEVICE','Patefon · 1920s');field(399,166,240,'PLAYBACK','Stereo')
 if page!='PERFORMANCE':
  rect((22,205,641,424),'#17221b','#788472',5)
  # realistic shadow in bay
  for k in range(10):d.rectangle((23+k,206+k,640-k,423-k),outline=(22+k*2,30+k*2,25+k*2))
  if page in ['TAPE','ECHO','DECO']:
   if page=='TAPE':positions=[(89,216,190),(388,216,190)]
   elif page=='ECHO':positions=[(35,216,157),(468,216,157)]
   else:positions=[(56,216,180),(425,216,180)]
   for j,(x,y,z) in enumerate(positions):
    paste('tape_pack',x,y,z);paste('reel_face',x,y,z,rot=23+j*52)
    t(x+z/2,416,('DECK A','DECK B')[j] if page=='DECO' else ('SUPPLY','TAKE-UP')[j],10,'#bbbfac',mono=True,anchor='mm')
   rect((110,385 if page=='ECHO' else 394,552,397 if page=='ECHO' else 406),'#88613e');d.line((110,386 if page=='ECHO' else 395,552,386 if page=='ECHO' else 395),fill='#d1b08a',width=2)
   if page=='ECHO':
    for k in range(4):
     x=177+k*77;button(x,303,68,78,'',k in [0,2]);paste('head_on' if k in [0,2] else 'head_off',x+9,308,50);t(x+34,369,'H'+str(k+1)+' · POS',9,'#e5c7a6',mono=True,anchor='mm')
   elif page=='TAPE':paste('roller',244,378,35);paste('roller',391,378,35);paste('head_on',304,365,58);t(332,250,'REC / REPRO',11,muted,mono=True,anchor='mm')
   else:
    rect((234,254,429,358),'#15221c','#68876f',4);t(331,270,'RELATIVE LAG',11,'#a8c9b0',mono=True,anchor='mm');t(331,306,'18.0 ms',24,'#edc28a',True,True,anchor='mm');d.line((253,332,410,332),fill='#bcb384',width=5);t(331,346,'A ← ZERO → B',10,muted,mono=True,anchor='mm')
  else:paste('device_patefon',102,205,460,220)
  if page=='TAPE':t(24,444,'Two spools · magnetic record / playback',11,muted,mono=True);button(516,431,125,29,'MODEL INFO')
  elif page=='ECHO':
   for j,l in enumerate(['TAPE STOP','FREEZE','OSCILLATE','HEAD EDIT']):button(23+j*155,431,148,29,l)
  elif page=='DECO':
   for j,l in enumerate(['AUTO FLANGE','THROUGH ZERO','MONO CHECK']):button(23+j*206,431,198,29,l,j==1)
  elif page=='LO-FI':
   field(24,430,200,'AMP','Valve');field(230,430,200,'CAB','1×12');field(438,430,202,'IR','Modelled')
 else:
  t(24,172,'Tap toggles · hold momentary · save scene below',11,muted,mono=True);button(521,160,119,28,'MAP / LEARN')
  padnames=['TAPE','ECHO','DECO','LO-FI','HEAD 1','HEAD 2','HEAD 3','HEAD 4','TAPE STOP','FREEZE','FLANGE','OSCILLATE','SCENE 1','SCENE 2','SCENE 3','SCENE 4']
  for j,name in enumerate(padnames):
   x=23+j%4*155;y=193+j//4*59;active=j in [0,1,2,3,4,6];paste('pad_on' if active else 'pad_off',x,y,149,54);t(x+7,y+8,f'{j+1:02}',9,muted,mono=True);t(x+74,y+23,name,13,white,True,anchor='mm');t(x+74,y+39,'Recall' if j>=12 else 'Hold' if j in [8,10,11] else 'Toggle',9,'#bfc4b7',mono=True,anchor='mm')
  for j,l in enumerate(['SAVE SCENE','● RECORD XY','▶ LOOP XY','CLEAR']):button(23+j*155,431,148,29,l)
 # XY card
 rect((663,119,1012,157),'#3b4339',border,4);t(674,138,'TOUCH / XY',14,white,True);t(1002,138,page,10,muted,mono=True,anchor='rm')
 pair=D['xy'][page];xparam,yparam=[m[x] for x in pair]
 xv=(xparam['default']-xparam['min'])/(xparam['max']-xparam['min']);yv=(yparam['default']-yparam['min'])/(yparam['max']-yparam['min'])
 t(674,177,'X '+value(xparam),11,white,mono=True);t(1001,177,'Y '+value(yparam),11,white,mono=True,anchor='rm')
 paste('xy_grid',673,195,330,192);px=673+int(xv*330);py=195+int((1-yv)*192);d.line((px,195,px,386),fill='#83b6a1');d.line((673,py,1002,py),fill='#83b6a1');paste('xy_puck',px-19,py-19,38)
 for x,p in [(673,xparam),(841,yparam)]:rect((x,395,x+161,424),'#151f19',border,4);t(x+7,410,p['label'],11,white,mono=True)
 for j,l in enumerate(['LATCH','SPRING','MORPH','CENTER']):button(673+j*83,431,79,29,l,j==0)
 # VU
 for j,lab in enumerate(['INPUT VU','OUTPUT VU']):
  y=128+j*112;t(1035,y+5,lab,10,muted,mono=True);t(1254,y+5,'DEMO',10,'#eac48b',mono=True,anchor='rm')
  rect((1034,y+15,1257,y+103),'#141b15',border,6);paste('vu_face',1038,y+18,215,82)
  needle=asset('vu_needle_101').crop((0,49*142,340,50*142)).resize((215,82));im.alpha_composite(needle,(1038,y+18))
 for j,lab in enumerate(['IN L','IN R','OUT L','OUT R']):
  yy=352+j*18;t(1035,yy+5,lab,10,muted,mono=True);rect((1076,yy,1256,yy+10),'#151e17','#485744')
  for k in range(17):rect((1079+10*k,yy+2,1085+10*k,yy+8),'#749a60' if k<10+j%3 else '#29392b')
 t(1035,432,'ANIMATION PREVIEW',10,'#eac48b',True,mono=True);t(1035,449,'No signal telemetry / no DSP',10,muted,mono=True)
 # banks
 rect((13,479,1002,510),'#313930',border,4);t(23,495,'Q-LINK BANK',10,muted,mono=True);bs=D['banks'][page];bw=(873-4*(len(bs)-1))//len(bs)
 for j,b in enumerate(bs):button(123+j*(bw+4),483,bw,23,b['bank'],j==0)
 for j,p in enumerate(bs[0]['params']):
  x=13+j*247
  if j:d.line((x,511,x,615),fill=border)
  v=(p['default']-p['min'])/(p['max']-p['min']);paste('knob_face',x+15,521,83,rot=137-274*v);t(x+112,535,'Q'+str(j+1),10,muted,mono=True);t(x+112,556,p['label'],14,white,True);t(x+112,582,value(p),16,'#eac08b',mono=True)
 t(1025,493,'SIGNAL CHAIN',10,muted,mono=True);t(1256,493,'REORDER',10,muted,mono=True,anchor='rm')
 for j,lab in enumerate(mods[:4]):
  y=503+j*25;button(1025,y,168,22,str(j+1)+' · '+lab);button(1198,y,25,22,'▲');button(1229,y,25,22,'▼')
 im.convert('RGB').save(O/(page+'-board.png'),quality=95)
for page in mods:render(page)
# contact sheet
boards=[Image.open(O/(p+'-board.png')) for p in mods];canvas=Image.new('RGB',(1280,3*332+60),'#141b16');draw=ImageDraw.Draw(canvas);draw.text((18,17),'MAGNETIC  /  GUI DESIGN · 5 SCREENS',font=ft(22,True),fill=white)
for i,im in enumerate(boards):canvas.paste(im.resize((628,308),Image.Resampling.LANCZOS),(8+i%2*638,54+i//2*332))
canvas.save(R/'Magnetic_GUI_Boards.png')
