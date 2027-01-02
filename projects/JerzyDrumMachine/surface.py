"""One physical layout for the launcher and the MPC skin. Positions in 1280x628."""
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
art=Path(__file__).parent/'art'
faces=Image.open(art/'Faces.png').convert('RGBA')
tabs=['DRUMS','SAMPLE','MULTI','SEQ','FX','MIX']
voice=[73,306,307,640,411,412,413,317,304,305,312,315,293,294,295,327]
maps=[voice,voice,
 [306,307,304,305,410,632,633,634,635,636,637,638,298,299,301,300],
 [291,73,292,293,294,326,295,327,298,299,300,303,301,302,296,297],
 [73,304,305,0,417,418,419,317,415,639,314,312,416,316,315,414],
 [596,74,293,574,304,305,414,0,519,524,525,526,520,521,522,523]]
labels=[
 'Part Tune Decay Voice Model Tone Punch FX_drive Gain Pan Dly_mix Rev_mix Step Length Rate Swing',
 'Part Tune Decay Attack Model Tone Punch FX_drive Gain Pan Dly_mix Rev_mix Step Length Rate Swing',
 'Tune Decay Gain Pan Multi_edit Note Attack Release Ratio Index Index_EG Noise Velocity Chance Ratchet Offset',
 'Slot Part Bank Step Length All_length Rate Swing Velocity Chance Offset Ramp Ratchet Alternate Triplet Poly',
 'Part Gain Pan Master Filter Cutoff Res FX_drive Dly_type Time Feedback Dly_mix Rev_type Room Rev_mix Send',
 'Group Lane Step Value Gain Pan Send Master DJ_filter Low Mid High Threshold Ratio Attack Release']
multi=['Note Attack Release Ratio Index Index_EG Noise']*2+[
 'Algo Color Peak EG Attack Release Noise','Morph Note EG Attack Release Tune Decay',
 'Wave Detune Balance Note EG Attack Release','Filter Cutoff Res Keytrack Shape EG_time Cut_EG','LFO Speed Pitch_LFO Cut_LFO Pitch_EG EG_time Shape']
side=[[308,309,1,267,296,297,290,292]]*2+[
 [308,309,1,267,293,73,290,292],[318,319,323,324,322,325,320,321],
 [308,309,531,528,533,529,290,530],[71,576,575,72,579,577,75,578]]
names=['MUTE SOLO PATTERN PAD_FOLLOW TRIPLET POLY PAD_MODE BANK']*2+[
 'MUTE SOLO PATTERN PAD_FOLLOW STEP PART PAD_MODE BANK','SAVE LOAD COPY PASTE SYNC RANDOM CLR_PART CLR_ALL',
 'MUTE SOLO DLY_SYNC PAD_RGB RGB_OUT LEARN PAD_MODE PAD_MAP','MOTION WRITE STEP_REC LIVE_REC NEXT_LOCK CLR_STEP CLR_LANE CLR_MOTION']
parts='BD SD LT HT CH OH RS CP SP1 SP2 MULTI'.split()
maps.append([654,662,655,663,656,664,657,665,658,666,659,667,660,668,661,669])
labels.append(' '.join(f'Patt_{i} Cycles_{i}' for i in range(1,9)))
def bg(page):
 im=Image.new('RGB',(1280,628),'#18191d')
 for i in range(4):
  x=160+i%2*216;y=100+(page*2+i//2)*43
  im.paste(faces.crop((x,y,x+216,y+43)),(8+i*216,0))
  col=faces.crop((600,250,816,589))
  for j in range(4):
   y=84*j
   col.paste(col.crop((26,y,29,y+38)).resize((124,38)),(85,y))
  im.paste(col,(8+i*216,43))
 if page==6:
  d=ImageDraw.Draw(im)
  d.rectangle((0,0,877,42),fill='#24262b')
  for j in range(4):d.text((116+216*j,20),f'{1+2*j} / {2+2*j}',font=ImageFont.truetype('DejaVuSans-Bold.ttf',23),anchor='mm',fill='#64ffae')
 return im
def face(w,h,title,lit,step=False,red=False):
 if step:
  x=0 if lit else 80
  im=faces.crop((x,100,x+78,241))
 else:
  x=0 if not lit else 396 if red else 198
  im=faces.crop((x,0,x+196,96))
 im=im.resize((w,h),Image.Resampling.LANCZOS)
 if title:
  d=ImageDraw.Draw(im)
  for n in range(31 if step else min(27,h//2),10,-1):
   f=ImageFont.truetype('DejaVuSans-Bold.ttf',n)
   if f.getlength(title)<w-14:break
  d.text((w//2,int(h*(.58 if step else .47))),title,font=f,anchor='mm',fill='white' if step else '#12181b')
 return im
def items(p):
 # type, id, rect, caption, radio index, group size, visibility selector, option
 for j,i in enumerate(maps[p]):
  x=14+j//4*216;y=44+j%4*84
  variations=[(-1,0,labels[p].split()[j])]
  if i==640:variations=[(73,k,v) for k,v in enumerate(['BD Drive','Snappy','LT Detune','HT Detune','Send','Send','Send','Send','Attack','Attack','Send'])]
  if i==639:variations=[(531,0,'Time'),(531,1,'Division')]
  if 632<=i<=638:variations=[(410,k,m.split()[i-632]) for k,m in enumerate(multi)]
  if i==74:variations=[(596,k,'Lane') for k in range(11)]
  for selector,k,name in variations:
   yield ('key' if i in (296,297) else 'dial',596+k if i==74 and k else i,x,y,205,80,name.replace('_',' '),1,1,selector,k)
 if p==6:
  for j,(i,title) in enumerate([(670,'SONG'),(671,'LOOP'),(672,'SWITCH'),(673,'LENGTH'),(674,'POS'),(677,'PASS'),(675,'NOW'),(676,'NEXT')]):
   yield ('key' if j<2 else 'value',i,880+198*(j%2),96*(j//2),196,96,title,1,1,-1,0)
  for j,(i,title) in enumerate([(1,'PATTERN'),(71,'MOTION'),(290,'PAD MODE'),(291,'SLOT'),(319,'LOAD'),(318,'SAVE'),(1,'BACK SEQ')]):
   yield ('value' if j in (2,3) else 'key',i,5+182*j,385,179,55,title,1,1,-1,0)
  for j,(i,title) in enumerate([(696,'BANK'),(697,'TRACK'),(698,'OPEN'),(699,'STORE D'),(700,'STATUS'),(701,'BPM')]):
   yield ('key' if j in (2,3) else 'value',i,5+212*j,441,208,56,title,1,1,-1,0)
  for j in range(16):yield ('key',678+j,1+j*80,514,78,111,str(j+1),1,1,-1,0)
  return
 for j,i in enumerate(side[p]):
  yield ('value' if i in (290,292,293,73,533,530) else 'key',i,880+198*(j%2),96*(j//2),196,96,names[p].split()[j].replace('_',' '),1,1,-1,0)
 pitch=92 if p in (0,3) else 103
 for j,name in enumerate(parts):yield ('key',73,5+j*pitch,385,pitch-1,55,name,j,11,-1,0)
 if p==0:yield ('key',695,1017,385,119,55,'ACOUSTIC',1,1,-1,0)
 if p==3:yield ('key',1,1017,385,119,55,'SONG',1,1,-1,0)
 yield ('key',607+p,1138,385,137,55,'CTRL',1,1,-1,0)
 for j in range(4):yield ('key',292,5+66*j,441,65,56,'ABCD'[j],j,4,-1,0)
 for j,(i,title) in enumerate([(623,'AUTO'),(624,'A-D MIDI'),(625,'COPY 16'),(626,'PASTE 16'),(627,'x2 LEN'),(628,'LOCKS ONLY'),(629,'CLR 16'),(631,'CLR POINT'),(630,'UNDO CLR')]):
  if p==3 and j>=2:
   i=641+j-2
   title=['GROOVE','GRID','DEPTH','TIME Q','VOL Q','LEVELS','ACCENT'][j-2]
  yield ('value' if i==624 or i>=641 else 'key',i,269+112*j,441,111,56,title,1,1,-1,0)
 for j in range(16):yield ('step',(580 if p==5 else 328)+j,1+j*80,514,78,111,str(j+1),1,1,-1,0)
def check():
 import re
 src=(Path(__file__).parent/'plugin'/'Live.hpp').read_text().split('gridMap[6][8]={')[1].split('};')[0]
 assert [int(x) for x in re.findall(r'\d+',src)]==sum(side,[])
 for p in range(7):
  assert len(maps[p])==16
  seen=[]
  for kind,i,x,y,w,h,title,n,count,sel,v in items(p):
   assert 0<=x<=1280-w and 0<=y<=628-h
   for a,b,c,d,s,t in seen:
    assert (sel==s and v!=t) or x+w<=a or a+c<=x or y+h<=b or b+d<=y
   seen.append((x,y,w,h,sel,v))
check()

# Pack native RGB pixels and generate a bounds table for SDL. No image
# decoder, font engine or external resource paths on the instrument.
def pack(folder):
 import sys
 out=Path(folder)
 with (out/'Surface.bin').open('wb') as f,(Path(__file__).parent/'launcher'/'Layout.inc').open('w') as src:
  def emit(im):
   off=f.tell()//4
   dst=Image.new('RGB',im.size,'#191a1d')
   dst.paste(im,(0,0),im.getchannel('A') if 'A' in im.getbands() else None)
   f.write(dst.tobytes('raw','BGRX'))
   return off
  for p in range(7):emit(bg(p))
  print('constexpr int dialBase=',emit(Image.open(art/'Rotary97.png')),';',file=src)
  print('constexpr int lightsBase=',emit(Image.open(art/'Run17.png')),';',file=src)
  print('constexpr int fontBase=',end='',file=src)
  glyphs=Image.new('RGB',(22*96,32))
  d=ImageDraw.Draw(glyphs);font=ImageFont.truetype('DejaVuSans-Bold.ttf',21)
  for ch in range(32,128):d.text(((ch-32)*22+11,15),chr(ch),anchor='mm',font=font,fill='white')
  print(emit(glyphs),';',file=src)
  print('constexpr Cell cells[]={',file=src)
  cache={}
  for p in range(7):
   for kind,i,x,y,w,h,title,n,count,sel,v in items(p):
    off=on=0
    if kind!='dial':
     key=(kind,title,w,h)
     if key not in cache:
      cache[key]=[emit(face(w,h,title if kind!='value' else '',lit,kind=='step',i in (72,575,629,320,321))) for lit in (False,True)]
     off,on=cache[key]
    print('{'+','.join(map(str,[p,i,x,y+80,w,h,n,count,sel,v,off,on,int(kind=='value')]))+',"'+title+'"},',file=src)
  print('};',file=src)
  print('constexpr int surfaceSize=',f.tell()//4,';',file=src)
if __name__=='__main__':
 import sys
 pack(sys.argv[1])
