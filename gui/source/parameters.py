import json
from pathlib import Path
R=Path(__file__).resolve().parents[1]
def p(id,label,min=0,max=100,default=50,unit='%',step=1,kind='knob',options=None):
 d=dict(id=id,label=label,min=min,max=max,default=default,unit=unit,step=step,kind=kind)
 if options:d['options']=options
 return d
def sel(id,label,opts,default=0):return p(id,label,0,len(opts)-1,default,'',1,'select',opts)
def tog(id,label,default=0):return p(id,label,0,1,default,'',1,'toggle')
P={}
def group(mod,name,*params):
 P.setdefault(mod,[]).append(dict(bank=name,params=list(params)))
group('TAPE','Character',p('t_drive','Drive',0,24,8,'dB',.1),p('t_bias','Bias',-100,100,0),sel('t_speed','Speed',['3.75 ips','7.5 ips','15 ips','30 ips'],2),p('t_mix','Mix',0,100,100))
group('TAPE','Magnetics',p('t_hyst','Hysteresis'),p('t_comp','Compression'),p('t_bump','Head Bump'),p('t_hf','HF Loss',0,100,12))
group('TAPE','Mechanics',p('t_wow','Wow',0,100,12),p('t_flutter','Flutter',0,100,8),p('t_age','Age',0,100,10),p('t_drop','Dropout',0,100,0))
group('TAPE','Levels',p('t_in','Input',-24,24,0,'dB',.1),p('t_out','Output',-24,12,0,'dB',.1),p('t_noise','Hiss',0,100,0),p('t_cross','Crosstalk',0,100,4))
group('ECHO','Essentials',p('e_time','Delay Time',20,1200,320,'ms'),p('e_fb','Feedback',0,120,40),p('e_mech','Mechanics',0,100,35),p('e_mix','Mix',0,100,33))
group('ECHO','Motor',p('e_speed','Motor Speed',25,200,100),p('e_inertia','Inertia',0,100,40),p('e_wow','Wow',0,100,14),p('e_flutter','Flutter',0,100,8))
group('ECHO','Tape Loop',p('e_age','Tape Age',0,100,20),p('e_splice','Splice',0,100,5),p('e_slip','Slip',0,100,3),p('e_hf','Repeat loss',0,100,35))
group('ECHO','Transport',sel('e_sync','Clock',['Free','BPM']),sel('e_div','Division',['1/16','1/8','1/8D','1/4','1/4D','1/2'],3),p('e_noise','Noise',0,100,0),p('e_output','Output',-24,12,0,'dB',.1))
for i in range(1,5):
 group('ECHO',f'Head {i}',p(f'e_h{i}_level','Level',0,100,75),p(f'e_h{i}_pan','Pan',-100,100,[-60,60,-30,30][i-1]),p(f'e_h{i}_pos','Position',5,400,100*i,'%'),p(f'e_h{i}_fb','Feedback send',0,100,25))
group('DECO','Double track',p('d_lag','Lag Time',-40,300,18,'ms',.1),p('d_wob','Wobble',0,100,20),p('d_width','Width',0,200,110),p('d_blend','Blend',0,100,50))
group('DECO','Modulation',p('d_drift','Drift',0,100,15),p('d_rate','Rate',.05,10,.4,'Hz',.05),p('d_depth','Depth',0,100,25),p('d_feedback','Feedback',-95,95,0))
group('DECO','Decks',sel('d_phase','Mix Mode',['Sum','Invert','Bounce']),p('d_a','Deck A Level',-24,12,0,'dB',.1),p('d_b','Deck B Level',-24,12,0,'dB',.1),p('d_out','Output',-24,12,0,'dB',.1))
group('DECO','Flange',p('d_flange','Sweep',0,100,50),p('d_sweep','Sweep Time',.1,10,2,'s',.1),tog('d_zero','Through Zero',1),p('d_cross','Crossfeed',0,100,0))
group('LO-FI','Character',p('l_age','Age',0,100,27),p('l_dist','Distortion',0,100,15),p('l_band','Bandwidth',0,100,66),p('l_mix','Mix',0,100,100))
group('LO-FI','Speaker',p('l_size','Speaker Size',0,100,50),p('l_res','Cab Resonance',0,100,25),p('l_drive','Amp Drive',0,100,15),p('l_width','Stereo Width',0,200,100))
group('LO-FI','Artifacts',p('l_noise','Noise',0,100,5),p('l_crack','Crackle',0,100,10),p('l_hum','Hum',0,100,0),p('l_rumble','Rumble',0,100,5))
group('LO-FI','Filter',p('l_low','Low Cut',20,2000,80,'Hz'),p('l_high','High Cut',1000,20000,12000,'Hz',100),p('l_wow','Speed Drift',0,100,0),p('l_out','Output',-24,12,0,'dB',.1))
group('PERFORMANCE','Macros',p('m_x','Macro X',0,100,35),p('m_y','Macro Y',0,100,55),p('m_in','Input',-24,24,0,'dB',.1),p('m_out','Output',-24,12,0,'dB',.1))
group('PERFORMANCE','Global',p('m_mix','Global Mix',0,100,100),p('m_smooth','Smoothing',0,250,35,'ms'),sel('m_quality','Quality',['Eco','Normal','High'],1),sel('m_xy','XY Mode',['Latch','Spring','Morph']))
group('PERFORMANCE','Gesture',sel('m_gesture','Gesture Mode',['Free','BPM Sync']),sel('m_len','Length',['1 bar','2 bars','4 bars','8 bars'],1),p('m_gspeed','Gesture Speed',25,200,100),p('m_amount','Macro Amount',0,100,100))
allparams=[i for banks in P.values() for b in banks for i in b['params']]
extra=[
sel('t_model','Machine',['Multitrack 24','Mastering 2T','Home Reel','European 2T','Cassette 4T','Compact Cassette','Tube Reel','Custom']),
sel('t_tape','Tape formula',['Standard ferric','Low noise','High output','Chrome','Metal','Worn']),
sel('d_mode','Doubletrack Mode',['Double Tracking','Through-Zero Flanger','Tape Chorus','Stereo Spread','Slapback','Bounce','ADT']),
sel('l_device','Playback device',['Patefon · 1920s','Valve Radio · 1940s','Vinyl Turntable','Transistor Radio','Boom Box','Guitar Amplifier','Hi-Fi','Studio Quality','Neutral']),
sel('l_cab','Cabinet',['1×8','1×12','2×12','4×12'],1),
sel('l_amp','Amplifier',['Valve','Solid state']),
sel('l_ir','IR source',['Modelled','User IR']),
sel('l_mono','Playback',['Stereo','Mono']),
tog('e_stop','Tape Stop'),tog('e_freeze','Freeze'),tog('e_osc','Oscillate'),tog('d_auto','Auto Flange'),
* [tog(f'e_h{i}_on',f'Head {i}',1 if i in (1,3) else 0) for i in range(1,5)],
* [tog(f'e_h{i}_pol',f'Head {i} Invert') for i in range(1,5)],
* [tog(f'{m}_enabled',f'{name} enabled',1) for m,name in [('t','Tape'),('e','Echo'),('d','Deco'),('l','Lo-Fi')]]
]
# add to selector metadata separate from Q-Link banks.
param=allparams+extra
for i,x in enumerate(param):x['index_candidate']=i
schema={'status':'design proposal only; not native SDK JSON','banks':P,'extra':extra,'parameters':param,'xy':{'TAPE':['t_drive','t_bias'],'ECHO':['e_time','e_fb'],'DECO':['d_lag','d_wob'],'LO-FI':['l_age','l_band'],'PERFORMANCE':['m_x','m_y']},'routing':['TAPE','ECHO','DECO','LO-FI']}
(R/'parameter_map.json').write_text(json.dumps(schema,indent=2,ensure_ascii=False))
print(len(param),'params;',sum(len(x) for x in P.values()),'banks')
