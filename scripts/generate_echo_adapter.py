#!/usr/bin/env python3
"""Generate the SDK adapter and developer UI from the approved GUI parameter ID proposal.
The other audio modules are intentionally not exposed until implemented.
"""
import json,pathlib
R=pathlib.Path(__file__).resolve().parents[1]
P=R/'plugins/MagneticTapeMachine'
d=json.loads((R/'gui/parameter_map.json').read_text())
params=[p for p in d['parameters'] if p['id'].startswith('e_')]
master=next(p for p in d['parameters'] if p['id']=='m_out')
params.insert(0,master)
def f(x): return f'{float(x):.6f}f'
def q(x):return json.dumps(x,ensure_ascii=True)
decl=[];mapping={}
for i,p in enumerate(params):
 id=p['id'];mapping[id]=i;label=p['label']; # unique native display labels for repeated head parameter labels
 if id.startswith('e_h') and id[3].isdigit():label=f'H{id[3]} '+{'level':'Level','pan':'Pan','pos':'Position','fb':'Send','on':'On','pol':'Invert'}[id.split('_')[-1]]
 if id=='m_out':label='Master Out'
 if id=='e_fb':label='Feedback'
 p['native_label']=label
 if p.get('options'):
  exp='mpc::choiceParam('+q(id)+','+q(label)+',{'+','.join(q(x) for x in p['options'])+'},'+str(p['default'])+')'
 elif p['kind']=='toggle':exp='mpc::boolParam('+q(id)+','+q(label)+','+('true' if p['default'] else 'false')+')'
 else:exp='mpc::floatParam('+q(id)+','+q(label)+','+','.join(f(p[k]) for k in ('min','max','default'))+','+q(p['unit'])+',0)'
 decl.append('        addParam('+exp+');')
values={
 'timeMs':'get(k_e_time)','feedback':'pct(k_e_fb)','mechanics':'pct(k_e_mech)','mix':'pct(k_e_mix)',
 'speed':'pct(k_e_speed)','inertia':'pct(k_e_inertia)','wow':'pct(k_e_wow)','flutter':'pct(k_e_flutter)',
 'age':'pct(k_e_age)','splice':'pct(k_e_splice)','slip':'pct(k_e_slip)','hfLoss':'pct(k_e_hf)','noise':'pct(k_e_noise)',
 'outputDb':'get(k_e_output)','sync':'getInt(k_e_sync)!=0','division':'getInt(k_e_div)','stop':'getBool(k_e_stop)',
 'freeze':'getBool(k_e_freeze)','oscillate':'getBool(k_e_osc)','enabled':'getBool(k_e_enabled)'}
s='''// Stage 1: genuine four-head DSP only; other planned modules deliberately absent.
#include "mpc_plugin.h"
#include "echo_core.h"
class MagneticTapeMachine final : public mpc::Plugin {
public:
    enum Index { '''+','.join('k_'+p['id']+'='+str(i) for i,p in enumerate(params))+''' };
    static mpc::PluginInfo info() {
        mpc::PluginInfo i; i.name="Magnetic Tape Machine"; i.vendor="Jerzy Audio";
        i.uniqueId=MPC_FOURCC('J','M','T','1'); i.version=100; i.isInstrument=false;
        i.numInputs=2;i.numOutputs=2;i.tailSamples=0;return i;
    }
    MagneticTapeMachine() : mpc::Plugin(info()) {
'''+ '\n'.join(decl)+'''
    }
    void prepare(double sr,int) override { echo_.prepare(sr);master_=magnetic::dbGain(get(k_m_out)); masterCoeff_=magnetic::smoothCoeff(.016f,echo_.sampleRate()); }
    void reset() override { echo_.reset();master_=magnetic::dbGain(get(k_m_out)); }
    void process(mpc::ProcessContext& ctx) override {
        if (ctx.numFrames<=0 || ctx.numOutputs<1 || !ctx.outputs || !ctx.outputs[0]) return;
        magnetic::EchoParameters p;
        auto pct=[this](int i){return get(i)*.01f;};
'''+ '\n'.join(f'        p.{k}={v};' for k,v in values.items())+'\n'
for i in range(1,5):
 s+=f'        p.heads[{i-1}]={{pct(k_e_h{i}_level),pct(k_e_h{i}_pan),pct(k_e_h{i}_pos),pct(k_e_h{i}_fb),getBool(k_e_h{i}_on),getBool(k_e_h{i}_pol)}};\n'
s+='''        const float* l=ctx.inputs && ctx.numInputs>0?ctx.inputs[0]:nullptr;
        const float* r=ctx.inputs && ctx.numInputs>1?ctx.inputs[1]:l;
        float* ol=ctx.outputs[0]; float* orr=ctx.numOutputs>1?ctx.outputs[1]:nullptr;
        echo_.process(l,r,ol,orr,static_cast<std::size_t>(ctx.numFrames),p,ctx.transport.bpm);
        const float target=magnetic::dbGain(get(k_m_out));
        for(int i=0;i<ctx.numFrames;++i){master_+=masterCoeff_*(target-master_);ol[i]*=master_;if(orr&&orr!=ol)orr[i]*=master_;}
    }
private:
    magnetic::Echo echo_;float master_=1.f,masterCoeff_=.001f;
};
MPC_PLUGIN_ENTRY(MagneticTapeMachine)
'''
(P/'src/MagneticTapeMachine.cpp').write_text(s)
byid={p['id']:p for p in params}
def control(id):
 p=byid[id];c={'param':p['native_label'],'widget':'switch' if p['kind']=='toggle' else 'knob'}
 if p.get('options'):c['overlay']='menu'
 return c
pages=[]
for name,ids in [('ECHO',['e_time','e_fb','e_mech','e_mix','e_speed','e_inertia','e_wow','e_flutter','e_enabled','m_out']),('LOOP',['e_age','e_splice','e_slip','e_hf','e_sync','e_div','e_noise','e_output','e_stop','e_freeze','e_osc'])]:
 pages.append({'name':name,'controls':[control(x) for x in ids]})
for i in range(1,5):
 ids=[f'e_h{i}_{x}' for x in ['level','pan','pos','fb','on','pol']]
 pages.append({'name':f'HEAD {i}','controls':[control(x) for x in ids]})
(P/'ui.json').write_text(json.dumps({'kit':'amber','qlinkGroups':'rows','knobImage':'knob_128.png','knobFrames':128,'style':{'background':'ff232a24','text':'ffe5eadc','muted':'ffadb9a9'},'pages':pages},indent=2,ensure_ascii=False)+'\n')
manifest={'name':'Magnetic Tape Machine','manufacturer':'Jerzy Audio','version':'0.1.0','format':'vst2','kind':'effect','uid':'JMT1','numInputs':2,'numOutputs':2,'category':'Effect','shortName':'Magnetic','knobs':[{'parameter':mapping[x],'label':n} for x,n in [('e_time','Time'),('e_fb','Feedback'),('e_mix','Mix')]],'shiftKnobs':[{'parameter':mapping[x],'label':n} for x,n in [('e_mech','Mechanics'),('e_speed','Speed'),('m_out','Output')]],'file32':'VST/magnetic-tape-machine-arm32.so','file64':'VST/magnetic-tape-machine-arm64.so','description':'Development milestone: four-head stereo tape echo. Not a complete or hardware-validated release.','license':'All rights reserved; no source license selected yet.'}
(P/'plugin.json').write_text(json.dumps(manifest,indent=2)+'\n')
(R/'docs/echo_native_parameter_map.json').write_text(json.dumps({'status':'stage 1 implemented ECHO parameter indices; never reorder after release','params':params,'index':mapping},indent=2,ensure_ascii=False))
print(len(params),'implemented native parameters')
