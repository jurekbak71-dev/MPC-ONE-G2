#!/usr/bin/env python3
"""Build a deterministic 44.1 kHz PCM16 bank from the pinned CC0 source sets."""
import argparse, pathlib, struct, subprocess, numpy as np, json, hashlib
p=argparse.ArgumentParser()
p.add_argument('--yr',type=pathlib.Path,required=True)
p.add_argument('--swag',type=pathlib.Path,required=True)
p.add_argument('--blue',type=pathlib.Path,help='verified Black And Blue Basses recordings')
p.add_argument('--legacy',action='store_true',help='small 0.3.0 bank for comparison')
p.add_argument('--out',type=pathlib.Path,default=pathlib.Path(__file__).parent/'Content/BassBank.bin')
a=p.parse_args()
records=[]
def add(path,art,root,layer=1,rr=0,limit=7):
    raw=subprocess.check_output(['ffmpeg','-v','error','-i',str(path),'-ac','1','-ar','44100','-f','f32le','-'])
    x=np.frombuffer(raw,dtype='<f4').copy()
    if not len(x): raise ValueError(path)
    x-=np.mean(x); peak=np.max(np.abs(x))
    # Preserve the physical attack; remove only leading silence.
    idx=np.flatnonzero(np.abs(x)>peak*.008)
    x=x[max(0,int(idx[0])-65):][:int(44100*limit)]
    n=len(x); tail=min(n//2,441)
    x[-tail:]*=np.linspace(1,0,tail); x[:min(16,n)]*=np.linspace(0,1,min(16,n))
    hz=440*2**((root-69)/12)
    if art<6 or art==9:
        # Estimate actual tuning of the real string around its annotated fundamental.
        y=x[min(2205,n//8):min(44100,n)]
        nfft=262144; spec=np.abs(np.fft.rfft(y*np.hanning(len(y)),nfft))
        lo=int(hz*.94*nfft/44100); hi=int(hz*1.06*nfft/44100)+1
        k=lo+int(np.argmax(spec[lo:hi]))
        v=np.log(np.maximum(spec[k-1:k+2],1e-12))
        delta=.5*(v[0]-v[2])/(v[0]-2*v[1]+v[2]) if v[0]-2*v[1]+v[2] else 0
        actual=(k+np.clip(delta,-.5,.5))*44100/nfft
        rootFloat=root+12*np.log2(actual/hz)
    else: rootFloat=root
    # Match recording levels modestly; velocity response remains in DSP.
    x*=.78/max(np.max(np.abs(x)),1e-8)
    pcm=np.round(np.clip(x,-1,1)*32767).astype('<i2')
    records.append(struct.pack('<IIIIfI',art,root,layer,rr,rootFloat,len(pcm))+pcm.tobytes())
    print(path.name,art,root,layer,rr,round(rootFloat,3),len(pcm))
for art,kind in enumerate(['finger','pick']):
    for root,name in enumerate(['E','F','F#','G','G#','A','A#','B','C','C#','D','D#']+(['E2'] if art else []),28):
        add(a.yr/'samples'/kind/(name+'.flac'),art,root)
roots=[('eb2',27),('gb2',30),('a2',33),('c3',36),('eb3',39),('gb3',42),('a3',45)]
if not a.legacy: roots += [('c4',48),('eb4',51),('gb4',54),('a4',57),('c5',60),('eb5',63)]
for name,root in roots:
    for layer,v in enumerate(['p','f','fff']):
        for rr in range((2 if name in ['a2','eb3'] else 1) if a.legacy else 4):
            add(a.swag/'notes'/f'{name}_{v}_rr{rr+1}.wav',5,root,layer,rr)
for art,name in [(6,'mutedslap'),(7,'palm'),(8,'fingering')]:
    for rr in range(2):add(a.swag/'noises'/f'noise_{name}_rr{rr+1}.wav',art,36,1,rr)
if a.blue:
    for row in json.loads((pathlib.Path(__file__).parent/'extra_samples.json').read_text()):
        path=(a.blue if row['folder']=='blue' else a.swag)/row['path']
        data=path.read_bytes()
        assert hashlib.sha1(f'blob {len(data)}\0'.encode()+data).hexdigest()==row['sha'], path
        add(path,row['art'],row['root'],row['layer'],row['rr'],3.8 if row['art']==9 else 1.2)
a.out.parent.mkdir(parents=True,exist_ok=True)
a.out.write_bytes(b'JBB2'+struct.pack('<I',len(records))+b''.join(records))
print('Bank:',len(records),'records',a.out.stat().st_size,'bytes')
