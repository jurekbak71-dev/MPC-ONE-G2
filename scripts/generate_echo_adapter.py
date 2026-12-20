#!/usr/bin/env python3
"""Generate stage-4 native adapter and ergonomic control pages; keep stage-1 IDs stable."""
import json,pathlib,itertools
R=pathlib.Path(__file__).resolve().parents[1]
P=R/'plugins/MagneticTapeMachine'
d=json.loads((R/'gui/parameter_map.json').read_text())
params=[p for p in d['parameters'] if p['id'].startswith('e_')]
master=next(p for p in d['parameters'] if p['id']=='m_out')
params.insert(0,master)
# append only implemented controls; new modules start off to preserve stage-1 sound
existing=[p['id'] for p in params]
for v in d['parameters']:
 id=v['id']
 if id.startswith(('t_','d_','l_')) and id!='l_ir' or id in ('m_in','m_mix'):
  if id not in existing:
   p=dict(v)
   if id in ('t_enabled','d_enabled','l_enabled'):p['default']=0
   params.append(p)
# Append controls and audio-thread telemetry. Never change stage-2 indices.
def new(id,label,lo,hi,default,unit='',kind='knob',options=None,telemetry=False):
 p=dict(id=id,label=label,min=lo,max=hi,default=default,unit=unit,kind=kind)
 if options:p['options']=options
 if telemetry:p['telemetry']=True
 params.append(p)
targets=['None','Tape Drive','Echo Time','Echo Feedback','Echo Mix','Double Lag','Double Width','Double Blend','Lo-Fi Bandwidth','Lo-Fi Drive']
new('m_x','Macro X',0,100,50,'%')
new('m_y','Macro Y',0,100,50,'%')
new('m_amount','XY Amount',0,100,100,'%')
new('m_smooth','XY Glide',0,250,35,'ms')
new('m_target_x','X Target',0,9,1,kind='select',options=targets)
new('m_target_y','Y Target',0,9,4,kind='select',options=targets)
new('m_xy_on','XY On',0,1,0,kind='toggle')
for id,label in [('v_in','Input Peak'),('v_out','Output Peak'),('v_phase','Tape Phase'),('v_roller','Roller Phase')]:
 new(id,label,0,1,0,telemetry=True)
# Stage 4: append only. Legacy centered axes and targets remain for old states.
new('m_route','Chain Order',0,23,0,kind='select',options=['>'.join(x) for x in itertools.permutations(('T','E','D','L'))])
new('m_pad_x','Pad X',0,100,0,'%')
new('m_pad_y','Pad Y',0,100,0,'%')
new('m_return','XY Return',0,1000,120,'ms')
new('m_live','Live Meters',0,1,1,kind='toggle')
for axis in ('x','y'):
 for slot in range(1,5):
  if slot>1:new(f'm_target_{axis}{slot}',f'{axis.upper()}{slot} Target',0,9,0,kind='select',options=targets)
  new(f'm_depth_{axis}{slot}',f'{axis.upper()}{slot} Depth',-100,100,100 if slot==1 else 0,'%')
def f(x): return f'{float(x):.6f}f'
def q(x):return json.dumps(x,ensure_ascii=True)
decl=[];mapping={}
for i,p in enumerate(params):
 id=p['id'];mapping[id]=i;label=p['label']; # unique native display labels for repeated head parameter labels
 if id.startswith('e_h') and id[3].isdigit():label=f'H{id[3]} '+{'level':'Level','pan':'Pan','pos':'Position','fb':'Send','on':'On','pol':'Invert'}[id.split('_')[-1]]
 if id=='m_out':label='Master Out'
 if id=='e_fb':label='Feedback'
 if id.startswith(('t_','d_','l_')):label={'t':'Tape','d':'Double','l':'Lo-Fi'}[id[0]]+' '+label
 if id=='m_in':label='Master In'
 if id=='m_mix':label='Global Mix'
 # Short, unique labels for native control cells
 labels={'t_enabled':'Tape On','d_enabled':'Double On','l_enabled':'Lo-Fi On','t_model':'Machine','t_tape':'Tape Formula','t_hyst':'Tape Memory','t_age':'Reel Age','t_comp':'Tape Comp','t_bump':'Head Bump','t_cross':'Crosstalk','d_mode':'Double Mode','d_phase':'Mix Mode','d_sweep':'Sweep Time','d_lag':'Lag Time','d_zero':'Through Zero','d_auto':'Auto Flange','l_device':'Device','l_cab':'Cabinet','l_amp':'Amp Type','l_mono':'Playback','l_res':'Cab Resonance','l_band':'Bandwidth','l_size':'Speaker Size'}
 label=labels.get(id,label)
 p['native_label']=label
 if p.get('options'):
  exp='mpc::choiceParam('+q(id)+','+q(label)+',{'+','.join(q(x) for x in p['options'])+'},'+str(p['default'])+')'
 elif p['kind']=='toggle':exp='mpc::boolParam('+q(id)+','+q(label)+','+('true' if p['default'] else 'false')+')'
 else:exp='mpc::floatParam('+q(id)+','+q(label)+','+','.join(f(p[k]) for k in ('min','max','default'))+','+q(p['unit'])+','+str(2 if id=='d_rate' else 1 if id=='d_sweep' else 0)+')'
 if p.get('telemetry'):decl.append('        { auto p='+exp+'; p.automatable=false; addParam(p); }')
 else:decl.append('        addParam('+exp+');')
# Full-state, reproducible built-in programs. First retains 0.1 sound.
patches=[
 ('Echo Init',{}),
 ('Clean Studio Tape',{'t_enabled':1,'e_enabled':0,'t_model':1,'t_tape':2,'t_drive':4,'t_age':0,'t_wow':0,'t_flutter':0,'t_comp':25,'t_hf':4}),
 ('Vintage Cassette',{'t_enabled':1,'e_enabled':0,'t_model':5,'t_tape':5,'t_speed':0,'t_drive':12,'t_age':62,'t_wow':28,'t_flutter':24,'t_noise':18,'t_drop':12}),
 ('Four Heads',{'e_h2_on':1,'e_h4_on':1,'e_fb':58,'e_mix':40,'e_time':225}),
 ('Stereo Double',{'e_enabled':0,'d_enabled':1,'d_mode':0,'d_lag':22,'d_width':135,'d_blend':45}),
 ('Tape Flange',{'e_enabled':0,'d_enabled':1,'d_mode':1,'d_auto':1,'d_zero':1,'d_lag':0,'d_phase':1,'d_feedback':20,'d_blend':50}),
 ('Valve Radio',{'e_enabled':0,'l_enabled':1,'l_device':1,'l_mono':1,'l_band':65,'l_hum':8,'l_noise':10,'l_crack':8}),
 ('Worn Echo',{'t_enabled':1,'e_enabled':1,'t_model':2,'t_tape':5,'t_age':45,'e_time':270,'e_fb':52,'d_enabled':1,'d_lag':15,'d_blend':30,'l_enabled':1,'l_device':4,'l_mix':30,'m_out':-3})
]
for name,overrides in patches:
 assert set(overrides)<=set(mapping)
 for key,value in overrides.items():
  p=params[mapping[key]]
  assert p['min']<=value<=p['max'],(name,key,value)
 decl.append('        addProgram('+q(name)+',{'+','.join(f(overrides.get(p['id'],p['default'])) for p in params)+'});')

values={
 'timeMs':'read(k_e_time)','feedback':'read(k_e_fb)','mechanics':'pct(k_e_mech)','mix':'pct(k_e_mix)',
 'speed':'pct(k_e_speed)','inertia':'pct(k_e_inertia)','wow':'pct(k_e_wow)','flutter':'pct(k_e_flutter)',
 'age':'pct(k_e_age)','splice':'pct(k_e_splice)','slip':'pct(k_e_slip)','hfLoss':'pct(k_e_hf)','noise':'pct(k_e_noise)',
 'outputDb':'get(k_e_output)','sync':'getInt(k_e_sync)!=0','division':'getInt(k_e_div)','stop':'getBool(k_e_stop)',
 'freeze':'getBool(k_e_freeze)','oscillate':'getBool(k_e_osc)','enabled':'getBool(k_e_enabled)'}
s='''// Stage 5: rebuilt tape DSP; existing serial path, multi-target XY, bounded telemetry.
#include "mpc_plugin.h"
#include "magnetic_modules.h"
#include "performance.h"
class MagneticTapeMachine final : public mpc::Plugin {
public:
    enum Index { '''+','.join('k_'+p['id']+'='+str(i) for i,p in enumerate(params))+''' };
    static mpc::PluginInfo info() {
        mpc::PluginInfo i; i.name="Jerzy Magnetic Tape Machine 0.5.1"; i.vendor="Jerzy Audio";
        i.uniqueId=MPC_FOURCC('J','M','T','1'); i.version=501; i.isInstrument=false;
        i.numInputs=2;i.numOutputs=2;i.tailSamples=0;return i;
    }
    MagneticTapeMachine() : mpc::Plugin(info()) {
'''+ '\n'.join(decl)+'''
    }
    void prepare(double sr,int maxBlock) override { echo_.prepare(sr);tape_.prepare(float(sr)); double_.prepare(float(sr)); lofi_.prepare(float(sr)); capacity_=std::max(1,maxBlock);left_.resize(capacity_);right_.resize(capacity_);dryL_.resize(capacity_);dryR_.resize(capacity_);masterCoeff_=magnetic::smoothCoeff(.016f,echo_.sampleRate()); resetMix(); perf_.reset(); meter_.reset(); route_.reset(getInt(k_m_route),echo_.sampleRate()); reported_.fill(-1.f); }
    void reset() override { echo_.reset();tape_.reset();double_.reset();lofi_.reset();resetMix(); perf_.reset(); meter_.reset(); route_.reset(getInt(k_m_route),echo_.sampleRate()); reported_.fill(-1.f); }
    void process(mpc::ProcessContext& ctx) override {
        if (ctx.numFrames<=0 || ctx.numOutputs<1 || !ctx.outputs || !ctx.outputs[0]) return;
        magnetic::EchoParameters p;
        magnetic::Assignments assign{};
        assign[0]={{{getInt(k_m_target_x),get(k_m_depth_x1)}, {getInt(k_m_target_x2),get(k_m_depth_x2)}, {getInt(k_m_target_x3),get(k_m_depth_x3)}, {getInt(k_m_target_x4),get(k_m_depth_x4)}}};
        assign[1]={{{getInt(k_m_target_y),get(k_m_depth_y1)}, {getInt(k_m_target_y2),get(k_m_depth_y2)}, {getInt(k_m_target_y3),get(k_m_depth_y3)}, {getInt(k_m_target_y4),get(k_m_depth_y4)}}};
        perf_.advanceMulti(getBool(k_m_xy_on),get(k_m_x),get(k_m_y),get(k_m_pad_x),get(k_m_pad_y),get(k_m_amount),get(k_m_smooth),get(k_m_return),assign,ctx.numFrames,echo_.sampleRate());
        route_.request(getInt(k_m_route));
        auto read=[this](int i) {
            switch(i) {
                case k_t_drive:return perf_.apply(1,get(i),0,24,12);
                case k_e_time:return perf_.apply(2,get(i),20,1200,300);
                case k_e_fb:return perf_.feedback(get(i));
                case k_e_mix:return perf_.apply(4,get(i),0,100,50);
                case k_d_lag:return perf_.apply(5,get(i),-40,300,50);
                case k_d_width:return perf_.apply(6,get(i),0,200,75);
                case k_d_blend:return perf_.apply(7,get(i),0,100,50);
                case k_l_band:return perf_.apply(8,get(i),0,100,50);
                case k_l_drive:return perf_.apply(9,get(i),0,100,50);
                default:return get(i);
            }
        };
        auto pct=[&read](int i){return read(i)*.01f;};
'''+ '\n'.join(f'        p.{k}={v};' for k,v in values.items())+'\n'
for i in range(1,5):
 s+=f'        p.heads[{i-1}]={{pct(k_e_h{i}_level),pct(k_e_h{i}_pan),pct(k_e_h{i}_pos),pct(k_e_h{i}_fb),getBool(k_e_h{i}_on),getBool(k_e_h{i}_pol)}};\n'
# Native mappings from GUI IDs, with explicit plain/unit conversions.
maps=[
 ('TapeParameters','t','tape_',{'model':'getInt(k_t_model)','formula':'getInt(k_t_tape)','speed':'getInt(k_t_speed)','drive':'read(k_t_drive)','bias':'pct(k_t_bias)','mix':'pct(k_t_mix)','hyst':'pct(k_t_hyst)','comp':'pct(k_t_comp)','bump':'pct(k_t_bump)','hf':'pct(k_t_hf)','wow':'pct(k_t_wow)','flutter':'pct(k_t_flutter)','age':'pct(k_t_age)','drop':'pct(k_t_drop)','inputDb':'get(k_t_in)','outputDb':'get(k_t_out)','noise':'pct(k_t_noise)','cross':'pct(k_t_cross)','enabled':'getBool(k_t_enabled)'}),
 ('DoubleParameters','d','double_',{'mode':'getInt(k_d_mode)','phase':'getInt(k_d_phase)','lag':'read(k_d_lag)','wob':'pct(k_d_wob)','width':'pct(k_d_width)','blend':'pct(k_d_blend)','drift':'pct(k_d_drift)','rate':'get(k_d_rate)','depth':'pct(k_d_depth)','feedback':'pct(k_d_feedback)','aDb':'get(k_d_a)','bDb':'get(k_d_b)','outDb':'get(k_d_out)','flange':'pct(k_d_flange)','sweep':'get(k_d_sweep)','cross':'pct(k_d_cross)','zero':'getBool(k_d_zero)','autoFlange':'getBool(k_d_auto)','enabled':'getBool(k_d_enabled)'}),
 ('LofiParameters','l','lofi_',{'device':'getInt(k_l_device)','cab':'getInt(k_l_cab)','amp':'getInt(k_l_amp)','mono':'getBool(k_l_mono)','age':'pct(k_l_age)','dist':'pct(k_l_dist)','band':'pct(k_l_band)','mix':'pct(k_l_mix)','size':'pct(k_l_size)','res':'pct(k_l_res)','drive':'pct(k_l_drive)','width':'pct(k_l_width)','noise':'pct(k_l_noise)','crack':'pct(k_l_crack)','hum':'pct(k_l_hum)','rumble':'pct(k_l_rumble)','low':'get(k_l_low)','high':'get(k_l_high)','wow':'pct(k_l_wow)','outDb':'get(k_l_out)','enabled':'getBool(k_l_enabled)'})]
for cls,var,engine,assign in maps:
 s+=f'        magnetic::{cls} {var}p;\n'+''.join(f'        {var}p.{key}={value};\n' for key,value in assign.items())
s+='''        if(capacity_<=0)return;
        const float* l=ctx.inputs && ctx.numInputs>0?ctx.inputs[0]:nullptr;
        const float* r=ctx.inputs && ctx.numInputs>1?ctx.inputs[1]:l;
        float* ol=ctx.outputs[0]; float* orr=ctx.numOutputs>1?ctx.outputs[1]:nullptr;
        const float target=magnetic::dbGain(get(k_m_out)), inputTarget=magnetic::dbGain(get(k_m_in)), mixTarget=pct(k_m_mix);
        // Chunk preallocated scratch space even if host exceeds its advertised maxBlock.
        for(int offset=0;offset<ctx.numFrames;) {
            int n=route_.span(std::min(capacity_,ctx.numFrames-offset));
            for(int i=0;i<n;++i){
                auto sample=magnetic::safeStereo(l?l[offset+i]:0,r?r[offset+i]:(l?l[offset+i]:0));
                meter_.input(sample.l,sample.r);
                input_+=masterCoeff_*(inputTarget-input_);
                dryL_[i]=left_[i]=sample.l*input_;dryR_[i]=right_[i]=sample.r*input_;
            }
            for(int module:magnetic::routeOrder(route_.active())){
                switch(module){
                    case 0:tape_.process(left_.data(),right_.data(),n,tp);break;
                    case 1:echo_.process(left_.data(),right_.data(),left_.data(),right_.data(),static_cast<std::size_t>(n),p,ctx.transport.bpm);break;
                    case 2:double_.process(left_.data(),right_.data(),n,dp);break;
                    case 3:lofi_.process(left_.data(),right_.data(),n,lp);break;
                }
            }
            for(int i=0;i<n;++i){master_+=masterCoeff_*(target-master_);mix_+=masterCoeff_*(mixTarget-mix_);
                const float wet=mix_*route_.tick();
                ol[offset+i]=magnetic::clean(magnetic::lerp(dryL_[i],left_[i],wet)*master_);
                const float outR=magnetic::clean(magnetic::lerp(dryR_[i],right_[i],wet)*master_);
                if(orr&&orr!=ol)orr[offset+i]=outR;
                meter_.output(ol[offset+i],orr&&orr!=ol?outR:ol[offset+i]);
            }
            offset+=n;
        }
        if(meter_.advance(ctx.numFrames,echo_.sampleRate())){
            const bool notify=getBool(k_m_live);
            publish(k_v_in,meter_.inValue(),notify,1.f/60.f);publish(k_v_out,meter_.outValue(),notify,1.f/60.f);
            if(p.enabled){ const auto t=echo_.telemetry();publish(k_v_phase,t.phase,notify,1.f/48.f);publish(k_v_roller,std::fmod(t.phase*5.f,1.f),notify,1.f/32.f); }
        }
    }
    bool formatValue(int index,float value,std::string& out) override {
        if(index==k_v_in||index==k_v_out){char b[24];std::snprintf(b,sizeof(b),"%.1f dB",value*60.f-60.f);out=b;return true;}
        return false;
    }
private:
    magnetic::Performance perf_;magnetic::PeakTelemetry meter_;magnetic::RouteTransition route_;
    std::array<float,4> reported_{{-1.f,-1.f,-1.f,-1.f}};
    void publish(int i,float v,bool notify,float threshold){
        set(i,v);
        auto& last=reported_[i-k_v_in];
        if(!notify){last=-1.f;return;}
        if(last<0.f||std::abs(v-last)>=threshold||(v==0.f&&last!=0.f)){last=v;notifyHostParameterChanged(i);}
    }
    void resetMix(){master_=magnetic::dbGain(get(k_m_out));input_=magnetic::dbGain(get(k_m_in));mix_=get(k_m_mix)*.01f;}
    magnetic::Echo echo_;magnetic::Tape tape_;magnetic::Doubletrack double_;magnetic::Lofi lofi_;
    std::vector<float> left_,right_,dryL_,dryR_;int capacity_=0;
    float master_=1.f,input_=1.f,mix_=1.f,masterCoeff_=.001f;
};
MPC_PLUGIN_ENTRY(MagneticTapeMachine)
'''
(P/'src/MagneticTapeMachine.cpp').write_text(s)
byid={p['id']:p for p in params}
def control(id):
 if id is None:return "empty"
 p=byid[id]
 widget='switch' if p['kind']=='toggle' else 'knob'
 if p.get('options'):
  widget='knob'

 c={'param':p['native_label'],'widget':widget}
 if p.get('options') and widget=='knob':c['overlay']='menu'
 if p['min']<0<p['max'] and widget=='knob':c['polarity']='bipolar'
 return c
pages=[]
def page(name,ids):pages.append({'name':name,'controls':[control(x) for x in ids]})
page('MAIN',['m_in','m_mix','m_out','m_live'])
page('ROUTING',['m_route','t_enabled','e_enabled','d_enabled','l_enabled'])
page('PERFORM',['m_xy_on','m_amount','m_smooth','m_return'])
page('XY X MAP',['m_target_x','m_depth_x1','m_target_x2','m_depth_x2','m_target_x3','m_depth_x3','m_target_x4','m_depth_x4'])
page('XY Y MAP',['m_target_y','m_depth_y1','m_target_y2','m_depth_y2','m_target_y3','m_depth_y3','m_target_y4','m_depth_y4'])
page('XY MAN',['m_x','m_y','m_pad_x','m_pad_y'])
page('TAPE',['t_enabled','t_model','t_tape','t_speed','t_drive','t_bias','t_hyst','t_comp'])
page('T LEVEL',['t_in','t_out','t_mix','t_bump','t_hf','t_noise','t_cross'])
page('TAPE FX',['t_wow','t_flutter','t_age','t_drop'])
page('ECHO',['e_time','e_fb','e_hf','e_mix','e_sync','e_div','e_output','e_mech'])
page('MOTOR',['e_speed','e_inertia','e_wow','e_flutter','e_slip','e_splice','e_age','e_noise'])
page('MACHINE',['e_stop','e_freeze','e_osc'])
for i in range(1,5):
 page(f'HEAD {i}',[f'e_h{i}_{x}' for x in ['level','pan','pos','fb','on','pol']])
page('DOUBLE',['d_mode','d_lag','d_width','d_blend','d_wob','d_drift','d_rate','d_depth'])
page('DECK MIX',['d_a','d_b','d_out'])
page('FLANGE',['d_flange','d_sweep','d_feedback','d_cross','d_phase','d_zero','d_auto'])
page('LO-FI',['l_device','l_band','l_dist','l_mix','l_size','l_res','l_drive','l_width'])
page('CABINET',['l_cab','l_amp','l_mono','l_out'])
page('LOFI FX',['l_age','l_noise','l_crack','l_hum','l_low','l_high','l_rumble','l_wow'])
(P/'ui.json').write_text(json.dumps({'kit':'amber','qlinkGroups':'rows','knobImage':'knob_128.png','knobFrames':128,'style':{'background':'ff232a24','text':'ffe5eadc','muted':'ffadb9a9'},'pages':pages},indent=2,ensure_ascii=False)+'\n')
manifest={'name':'Jerzy Magnetic Tape Machine 0.5.1','manufacturer':'Jerzy Audio','version':'0.5.1','format':'vst2','kind':'effect','uid':'JMT1','numInputs':2,'numOutputs':2,'category':'Effect','shortName':'Magnetic','knobs':[{'parameter':mapping[x],'label':n} for x,n in [('e_time','Time'),('e_fb','Feedback'),('e_mix','Mix')]],'shiftKnobs':[{'parameter':mapping[x],'label':n} for x,n in [('e_mech','Mech'),('e_speed','Speed'),('m_out','Output')]],'file32':'VST/magnetic-tape-machine-arm32.so','file64':'VST/magnetic-tape-machine-arm64.so','description':'Development test: rebuilt tape DSP and on-screen Tape power/status; hardware validation pending.','license':'All rights reserved; no source license selected yet.'}
(P/'plugin.json').write_text(json.dumps(manifest,indent=2)+'\n')
(R/'docs/native_parameter_map.json').write_text(json.dumps({'status':'stage 5 implemented parameters; all 136 unchanged; telemetry not automatable','params':params,'index':mapping},indent=2,ensure_ascii=False))
print(len(params),'implemented native parameters')
