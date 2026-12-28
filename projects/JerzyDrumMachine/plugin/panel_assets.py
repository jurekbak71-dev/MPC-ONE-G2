"""Generate the instrument face behind the SDK's live Q-Link controls."""
from pathlib import Path
from PIL import Image,ImageDraw
out=Path(__file__).parent/'assets'
out.mkdir(exist_ok=True)
im=Image.new('RGB',(1280,628),'#1b191c')
d=ImageDraw.Draw(im)
for x in (0,1268):
 d.rectangle((x,0,x+11,627),fill='#382a27')
for col in range(4):
 x=col*320
 d.line((x+319,24,x+319,601),fill='#625e61')
 d.line((x+34,8,x+285,8),fill='#ae3141',width=3)
 for i in range(4):
  cx=x+46+i*76
  d.ellipse((cx-5,610,cx+5,620),fill='#aa3541',outline='#e9566b')
im.save(out/'drumlog.png')
# Same dark round caps and radial pointer as the standalone panel, 127 positions.
import math
strip=Image.new('RGBA',(77,77*127))
for frame in range(127):
 face=Image.new('RGBA',(308,308))
 pen=ImageDraw.Draw(face)
 pen.ellipse((9,15,299,305),fill='#080809')
 pen.ellipse((12,8,296,292),fill='#39383c',outline='#858386',width=4)
 pen.ellipse((21,16,287,282),fill='#555459')
 angle=(frame/126-.5)*4.8
 def point(r):
  return (154+r*math.sin(angle),150-r*math.cos(angle))
 pen.line([point(41),point(138)],fill='#f0ede5',width=15)
 strip.paste(face.resize((77,77),Image.Resampling.LANCZOS),(0,77*frame))
strip.save(out/'jerzy.png')
