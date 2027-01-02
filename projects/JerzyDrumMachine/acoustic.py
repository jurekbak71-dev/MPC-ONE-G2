"""Build the separate TimGM6mb drum assets. Requires libfluidsynth3 and timgm6mb-soundfont."""
import ctypes as c,sys,wave,math,struct,shutil
from pathlib import Path
out=Path(sys.argv[1])/'Acoustic'
out.mkdir(parents=True,exist_ok=True)
sf=Path('/usr/share/sounds/sf2/TimGM6mb.sf2')
lib=c.CDLL('libfluidsynth.so.3')
P,I,F,S=c.c_void_p,c.c_int,c.c_float,c.c_char_p
def fn(n,r,*args):
 f=getattr(lib,n);f.argtypes=args;f.restype=r;return f
settings=fn('new_fluid_settings',P)()
for key in [b'synth.reverb.active',b'synth.chorus.active',b'synth.threadsafe-api']:
 fn('fluid_settings_setint',I,P,S,I)(settings,key,0)
fn('fluid_settings_setnum',I,P,S,c.c_double)(settings,b'synth.sample-rate',44100.)
s=fn('new_fluid_synth',P,P)(settings)
bank=fn('fluid_synth_sfload',I,P,S,I)(s,bytes(sf),1)
assert bank>=0
for i,(key,duration) in enumerate(zip([36,38,43,48,42,46,37,49],[.68,.78,1.,.92,.34,1.3,.32,2.7])):
 fn('fluid_synth_all_sounds_off',I,P,I)(s,-1)
 assert fn('fluid_synth_program_select',I,P,I,I,I,I)(s,9,bank,128,0)==0
 def render(n):
  a=(F*n)();b=(F*n)()
  assert fn('fluid_synth_write_float',I,P,I,P,I,I,P,I,I)(s,n,a,0,1,b,0,1)==0
  return [(x+y)*.5 for x,y in zip(a,b)]
 render(512)
 assert fn('fluid_synth_noteon',I,P,I,I,I)(s,9,key,116)==0
 a=render(int(44100*duration))
 peak=max(map(abs,a));assert peak>.0001
 start=max(0,next(j for j,x in enumerate(a) if abs(x)>peak*.006)-12)
 a=a[start:]
 print(i,len(a),round(peak,5))
 with wave.open(str(out/(str(i)+'.wav')),'wb') as w:
  w.setparams((1,2,44100,0,'NONE',''))
  w.writeframes(b''.join(struct.pack('<h',round(x/peak*30300*min(1,(len(a)-j)/1600))) for j,x in enumerate(a)))
for src in [sf,Path('/usr/share/common-licenses/GPL-2'),Path('/usr/share/doc/timgm6mb-soundfont/copyright'),Path(__file__)]:
 shutil.copyfile(src,out/src.name)
(out/'README.txt').write_text('TimGM6mb percussion samples, Tim Brechbill 2004 and David Bolton 2010. GPL-2. Modified 2027-01-02: isolated percussion, normalized, trimmed and faded using FluidSynth. SoundFont source, GPL-2 and recipe included. Run python3 acoustic.py Content on Debian with libfluidsynth3 and timgm6mb-soundfont.\n')
