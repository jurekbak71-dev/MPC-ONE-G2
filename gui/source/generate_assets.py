from PIL import Image, ImageDraw, ImageFont, ImageFilter
import numpy as np, math, json, os
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; A=ROOT/'assets'; A.mkdir(exist_ok=True)
rng=np.random.default_rng(42); assets={}
def save(im,n,role,frames=1,bind=None,pivot=None):
    im.save(A/(n+'.png'),optimize=True)
    assets[n]={'file':'assets/'+n+'.png','width':im.width,'height':im.height,'frames':frames,'frame_height':im.height//frames,'layout':'vertical','role':role,'binding':bind,'pivot':pivot}
def blank(w,h): return Image.new('RGBA',(w,h),(0,0,0,0))
def grad(w,h,top,bottom):
    a=np.linspace(0,1,h)[:,None,None]; t=np.array(top)[None,None,:]; b=np.array(bottom)[None,None,:]
    return Image.fromarray(np.uint8(np.repeat(t*(1-a)+b*a,w,1)),'RGB').convert('RGBA')
def disc(s,outer,inner,mode='metal'):
    y,x=np.mgrid[:s,:s]; c=(s-1)/2; dx=x-c;dy=y-c;r=np.hypot(dx,dy)/c;theta=np.arctan2(dy,dx)
    ang=(np.sin(theta*2+0.9)+1)/2
    v=np.clip(.22+.55*(1-r)+.22*ang+(.055*np.sin(r*310) if mode=='metal' else 0),0,1)
    t=np.array(outer);b=np.array(inner);rgb=np.clip(t[None,None,:]*(1-v[:,:,None])+b[None,None,:]*v[:,:,None],0,255)
    alpha=np.clip((1-r)*c,0,1)*255
    return Image.fromarray(np.dstack((rgb,alpha)).astype('uint8'),'RGBA')
def strip(im,n,count,lo,hi,role,bind):
    w,h=im.size; out=blank(w,h*count)
    for i in range(count):
        ang=lo+(hi-lo)*i/(count-1);out.paste(im.rotate(-ang,resample=Image.Resampling.BICUBIC), (0,i*h))
    save(out,n,role,count,bind,[w/2,h/2])
# textures
w,h=1280,628
a=np.zeros((h,w,3)); noise=rng.normal(0,2.1,(h,w));grain=rng.normal(0,2,(h,1))
for k,base in enumerate([45,48,47]): a[:,:,k]=np.clip(base+noise+grain+np.linspace(9,-9,h)[:,None],0,255)
save(Image.fromarray(a.astype('uint8')).convert('RGBA'),'metal_dark','static brushed graphite panel')
# knobs
N=104; knob=blank(N,N); d=ImageDraw.Draw(knob); d.ellipse((4,7,100,103),fill=(0,0,0,120))
knob.alpha_composite(disc(96,(17,19,19),(112,114,106)),(4,2));d=ImageDraw.Draw(knob)
for i in range(56):
    ang=2*math.pi*i/56; p=[(52+43*math.cos(ang),50+43*math.sin(ang)),(52+47*math.cos(ang),50+47*math.sin(ang))];d.line(p,fill=(16,18,17,200),width=2)
knob.alpha_composite(disc(78,(68,73,71),(202,204,194)),(13,11));d=ImageDraw.Draw(knob)
d.ellipse((16,14,88,86),outline=(215,216,204,150),width=1);d.rounded_rectangle((49,12,55,33),radius=2,fill='#f2b66e');d.rounded_rectangle((50,13,54,30),radius=1,fill='#fff0c8')
save(knob,'knob_face','rotating knob foreground',bind='normalized parameter',pivot=[52,52]);strip(knob,'knob_128',128,-137,137,'MPC knob filmstrip','normalized parameter')
# reel: tape pack separate from hub; transparent triangular-ish openings
s=216; reel=blank(s,s);reel.alpha_composite(disc(s,(43,47,45),(206,211,198))); d=ImageDraw.Draw(reel)
d.ellipse((7,7,208,208),outline='#afb3a8',width=3);d.ellipse((21,21,195,195),outline='#555a53',width=1)
for k in range(3):
    th=2*math.pi*k/3-math.pi/2
    pts=[]
    for j in range(45):
        t=th-.65+1.3*j/44;pts.append((108+85*math.cos(t),108+85*math.sin(t)))
    for j in range(31):
        t=th+.56-1.12*j/30;pts.append((108+46*math.cos(t),108+46*math.sin(t)))
    d.polygon(pts,fill=(0,0,0,0)); 
    for r in [33,]:
        x=108+r*math.cos(th);y=108+r*math.sin(th);d.ellipse((x-4,y-4,x+4,y+4),fill='#343733')
reel.alpha_composite(disc(52,(35,38,36),(167,170,158)),(82,82)); d=ImageDraw.Draw(reel);d.ellipse((96,96,120,120),fill='#242823',outline='#a0a89c',width=2)
save(reel,'reel_face','rotating reel flange',bind='mechanical phase',pivot=[108,108]);strip(reel,'reel_48',48,0,352.5,'reel filmstrip','mechanical phase')
pack=blank(216,216); d=ImageDraw.Draw(pack)
for r in range(101,22,-1):
    g=int(36+6*math.sin(r*1.57)+.1*r);d.ellipse((108-r,108-r,108+r,108+r),fill=(g+19,g+3,g-9,255))
save(pack,'tape_pack','tape wound on reel',bind='spool fill',pivot=[108,108])
roller=disc(60,(22,26,25),(153,156,146));d=ImageDraw.Draw(roller);d.ellipse((19,19,41,41),fill='#303632',outline='#a8aba0');d.line((30,5,30,15),fill='#cdb885',width=3)
save(roller,'roller','pinch roller',pivot=[30,30]);strip(roller,'roller_32',32,0,348.75,'roller filmstrip','mechanical phase')
# tape moving strip
for nm,base in [('tape_motion', '#806141')]:
    out=blank(128,12*24)
    for k in range(24):
        d=ImageDraw.Draw(out); d.rectangle((0,k*12,127,k*12+11),fill=base)
        for x in range(-24,150,24):
            d.line((x+k,k*12+1,x+k+7,k*12+1),fill='#c8a576',width=2)
    save(out,nm,'moving tape transport',24,'mechanical phase')
# head off/on
def head(active):
    im=blank(76,75); d=ImageDraw.Draw(im);d.rounded_rectangle((3,4,73,73),radius=8,fill='#111614',outline='#606760',width=2)
    im.alpha_composite(grad(58,46,(180,185,173),(66,73,66)),(9,8));d=ImageDraw.Draw(im);d.rounded_rectangle((9,8,66,54),radius=4,outline='#c7c9bc',width=1);d.rectangle((34,8,41,54),fill='#333d36');d.rectangle((37,8,39,54),fill='#b7bca9')
    d.ellipse((33,60,43,70),fill='#ffb96a' if active else '#3a3b34',outline='#5d5f55')
    return im
for n,active in [('head_off',False),('head_on',True)]:save(head(active),n,'head state',bind='head enabled')
# LEDs / buttons
for color,col in [('amber',(255,178,85)),('green',(112,226,162)),('red',(255,83,70)),('blue',(100,196,255))]:
    for st in [0,1]:
        im=blank(30,30); d=ImageDraw.Draw(im);d.ellipse((2,2,28,28),fill='#121815',outline='#71776c',width=1)
        if st:
            halo=blank(30,30);dh=ImageDraw.Draw(halo);dh.ellipse((5,5,25,25),fill=(*col,150));im.alpha_composite(halo.filter(ImageFilter.GaussianBlur(4)))
        d=ImageDraw.Draw(im);d.ellipse((8,8,22,22),fill=col if st else '#393e38');d.ellipse((11,10,16,13),fill='#fff6d8' if st else '#62685d');save(im,f'led_{color}_{st}','status LED',bind='boolean state')
for n,color in [('pad_off',(34,39,37)),('pad_on',(128,91,51)),('pad_pressed',(205,146,77)),('switch_off',(43,48,44)),('switch_on',(93,115,87))]:
    im=grad(112,60,tuple(min(255,v+27) for v in color),color);d=ImageDraw.Draw(im); d.rounded_rectangle((1,1,110,58),radius=6,outline='#9b9f8c',width=1);d.line((6,55,106,55),fill='#131715',width=3);save(im,n,'button state',bind='state')
# VU meter face and needle filmstrip (transparent)
F='/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'; ft=lambda n:ImageFont.truetype(F,n)
meter=grad(340,142,(234,207,149),(156,122,67));d=ImageDraw.Draw(meter);d.rounded_rectangle((1,1,338,140),radius=8,outline='#4e4632',width=4)
pivot=(170,139)
for i,val in enumerate([-20,-15,-10,-7,-5,-3,0,1,2,3]):
    ang=math.radians(-145+110*i/9);x=pivot[0]+103*math.cos(ang);y=pivot[1]+103*math.sin(ang);x2=pivot[0]+114*math.cos(ang);y2=pivot[1]+114*math.sin(ang); col='#a02c22' if val>=0 else '#362e1c';d.line((x,y,x2,y2),fill=col,width=2);d.text((pivot[0]+124*math.cos(ang),pivot[1]+124*math.sin(ang)),str(val),font=ft(10),fill=col,anchor='mm')
d.text((170,83),'VU',font=ft(24),fill='#493d24',anchor='mm');d.text((170,106),'VOLUME UNITS',font=ft(8),fill='#5e5034',anchor='mm')
save(meter,'vu_face','static VU scale',pivot=[170,139])
out=blank(340,142*101)
for i in range(101):
    im=blank(340,142);d=ImageDraw.Draw(im);ang=math.radians(-145+110*i/100);d.line((170,139,170+110*math.cos(ang),139+110*math.sin(ang)),fill='#2b2420',width=2);d.ellipse((163,132,177,146),fill='#65543b');out.paste(im,(0,i*142))
save(out,'vu_needle_101','VU needle overlay',101,'DSP VU value',[170,139])
# XY grid and puck
xy=grad(350,180,(22,37,35),(12,23,23));d=ImageDraw.Draw(xy);d.rounded_rectangle((1,1,348,178),radius=6,outline='#60756e',width=2)
for i in range(1,10):d.line((i*35,0,i*35,179),fill='#304945');d.line((0,i*18,349,i*18),fill='#304945')
save(xy,'xy_grid','XY static field'); p=blank(48,48);d=ImageDraw.Draw(p);d.ellipse((3,3,44,44),fill=(112,220,181,70),outline='#98e8d1',width=2);d.ellipse((15,15,32,32),fill='#d3ffe8');save(p,'xy_puck','touch position indicator',bind='XY position',pivot=[24,24])
# speaker cone, excursion frames
def speaker(r=110,exc=0):
    im=blank(r,r);im.alpha_composite(disc(r,(28,29,25),(84,84,76)));d=ImageDraw.Draw(im);d.ellipse((7,7,r-8,r-8),outline='#66695f',width=3)
    im.alpha_composite(disc(r-22,(37,39,34),(89,90,81)),(11,11));d=ImageDraw.Draw(im); rr=int(r*.19+exc*4);c=r/2;d.ellipse((c-rr,c-rr,c+rr,c+rr),fill='#292b27',outline='#6b6d5f',width=2)
    return im
save(speaker(),'speaker_cone','speaker cone',pivot=[55,55])
out=blank(110,110*17)
for i in range(17):out.paste(speaker(110,(i-8)/8),(0,i*110))
save(out,'speaker_excursion_17','speaker excursion filmstrip',17,'low-frequency excursion',[55,55])
# original styled equipment plates, separate moving speaker/disc overlays.
def device(name,body,kind,count=1):
    im=blank(460,220);d=ImageDraw.Draw(im)
    d.rounded_rectangle((11,25,449,210),radius=18,fill=(0,0,0,130));d.rounded_rectangle((8,14,447,198),radius=13,fill=body,outline='#aaae99',width=2)
    if kind=='radio':
        d.rounded_rectangle((23,29,257,180),radius=9,fill='#352f24',outline='#c7b48a',width=2)
        for y in range(36,175,5):d.line((30,y,249,y),fill='#827356',width=2)
        d.rounded_rectangle((275,37,429,86),radius=4,fill='#e2c482',outline='#5e4d32',width=2);d.line((287,64,414,64),fill='#513b23',width=1)
        for x in range(289,415,13):d.line((x,53,x,64),fill='#6c5638',width=1)
        for x in [309,393]:im.alpha_composite(disc(52,(30,30,27),(152,140,110)),(x-26,104))
    elif kind=='turntable':
        d.rectangle((18,24,280,185),fill='#333936',outline='#8e9688',width=2)
        d.ellipse((56,24,225,193),fill='#111817',outline='#9fa698',width=3)
        for r in range(80,17,-4):d.ellipse((140-r,108-r,140+r,108+r),outline='#3a4039',width=1)
        d.ellipse((114,82,166,134),fill='#af6846');d.ellipse((136,104,144,112),fill='#dde0ca')
        d.ellipse((330,30,363,63),fill='#aeb5a5',outline='#6c7166');d.line((346,46,360,122,230,149),fill='#c5cbbe',width=7);d.rounded_rectangle((216,143,242,154),radius=3,fill='#292d29')
        if name=='patefon':
            d.polygon([(318,45),(385,15),(439,54),(403,106),(330,76)],fill='#a7733c',outline='#d7b17b');d.ellipse((383,15,441,106),fill='#4c3322',outline='#e3b46d',width=5)
    else:
        pos=[(26,43),(322,43)] if count==2 else [(175,44)]
        for x,y in pos:
            d.rounded_rectangle((x-8,y-10,x+118,y+118),radius=7,fill='#1d211e',outline='#6d7369',width=2);im.alpha_composite(speaker(),(x,y))
        if count==2:
            d.rounded_rectangle((152,45,307,142),radius=5,fill='#242a25',outline='#8c9585',width=2);d.rectangle((162,55,297,73),fill='#9dba96');d.rectangle((168,87,291,130),fill='#343a33',outline='#8a9385')
        for x in [164,192,220,248,276]:d.ellipse((x,166,x+18,184),fill='#c1bcaa',outline='#3b3e39')
        if kind=='amp':
            d.rectangle((28,20,428,39),fill='#af8954');d.text((230,29),'VALVE / CABINET',font=ft(10),fill='#29251d',anchor='mm')
    save(im,'device_'+name,'original device panel illustration')
for args in [('patefon','#6a4e32','turntable'),('radio40','#6d5035','radio'),('vinyl','#565f56','turntable'),('radio60','#767d70','radio'),('boombox','#7a8179','box',2),('guitar','#343733','amp'),('hifi','#5c503c','box',2),('studio','#242e2d','box',2),('neutral','#343a36','box',2)]:device(*args)
(ROOT/'asset_manifest.json').write_text(json.dumps(assets,indent=2,ensure_ascii=False))
print('Assets:',len(assets))
# Extra animation-ready playback parts: platen + stylus are independent.
record=blank(170,170);d=ImageDraw.Draw(record);d.ellipse((0,0,169,169),fill='#141917',outline='#9fa698',width=3)
for r in range(80,17,-4):d.ellipse((85-r,85-r,85+r,85+r),outline='#3a4039',width=1)
d.ellipse((59,59,111,111),fill='#af6846');d.line((85,59,85,72),fill='#e8bd93',width=2);d.ellipse((81,81,89,89),fill='#dde0ca')
save(record,'vinyl_disc','rotating vinyl platter',bind='record phase',pivot=[85,85]);strip(record,'vinyl_48',48,0,352.5,'vinyl filmstrip','record phase')
stylus=blank(170,160);d=ImageDraw.Draw(stylus);d.ellipse((115,0,148,33),fill='#aeb5a5',outline='#6c7166');d.line((131,16,145,92,15,119),fill='#c5cbbe',width=7);d.rounded_rectangle((1,113,27,124),radius=3,fill='#292d29');save(stylus,'stylus','static tonearm overlay',pivot=[131,16])
needle=blank(6,42);d=ImageDraw.Draw(needle);d.rectangle((2,0,3,41),fill='#a83c31');save(needle,'radio_needle','radio tuning indicator',bind='tuning position',pivot=[3,21])
for base,names in [('head_state',['head_off','head_on']),('pad_states',['pad_off','pad_on','pad_pressed']),('switch_state',['switch_off','switch_on'])]+[(f'led_{c}_state',[f'led_{c}_0',f'led_{c}_1']) for c in ['amber','green','red','blue']]:
 ims=[Image.open(A/(x+'.png')).convert('RGBA') for x in names];w,h=ims[0].size;out=blank(w,h*len(ims))
 for i,im in enumerate(ims):out.paste(im,(0,i*h))
 save(out,base,'discrete state filmstrip',len(ims),'state')
(ROOT/'asset_manifest.json').write_text(json.dumps(assets,indent=2,ensure_ascii=False))
print('Assets including playback and state strips:',len(assets))
