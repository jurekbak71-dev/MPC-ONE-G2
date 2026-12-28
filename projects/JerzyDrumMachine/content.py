"""Generate two original percussion one-shots and one synth cycle. Preserve user WAVs."""
import math,random,struct,sys,wave
from pathlib import Path
out=Path(sys.argv[1])
out.mkdir(parents=True,exist_ok=True)
sr=44100
rng=random.Random(310)
def write(name,frames):
 path=out/(name+'.wav')
 if path.exists():return
 with wave.open(str(path),'wb') as w:
  w.setparams((1,2,sr,0,'NONE',''))
  w.writeframes(b''.join(struct.pack('<h',round(30000*max(-1,min(1,x)))) for x in frames))
def wood(t):
 return math.exp(-30*t)*(.6*math.sin(847*math.tau*t)+.28*math.sin(1319*math.tau*t))+.1*math.exp(-430*t)*rng.uniform(-1,1)
def shaker():
 old=0
 for i in range(sr//2):
  t=i/sr
  x=rng.uniform(-1,1)
  yield (x-old)*.45*min(1,t*120)*math.exp(-16*t)
  old=x
write('SP1',(wood(i/sr) for i in range(sr//2)))
write('SP2',shaker())
write('USER',(sum(math.sin(math.tau*k*i/2048)/k for k in (1,2,3,5))*.54 for i in range(2048)))
