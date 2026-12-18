// Stage 1: genuine four-head DSP only; other planned modules deliberately absent.
#include "mpc_plugin.h"
#include "echo_core.h"
class MagneticTapeMachine final : public mpc::Plugin {
public:
    enum Index { k_m_out=0,k_e_time=1,k_e_fb=2,k_e_mech=3,k_e_mix=4,k_e_speed=5,k_e_inertia=6,k_e_wow=7,k_e_flutter=8,k_e_age=9,k_e_splice=10,k_e_slip=11,k_e_hf=12,k_e_sync=13,k_e_div=14,k_e_noise=15,k_e_output=16,k_e_h1_level=17,k_e_h1_pan=18,k_e_h1_pos=19,k_e_h1_fb=20,k_e_h2_level=21,k_e_h2_pan=22,k_e_h2_pos=23,k_e_h2_fb=24,k_e_h3_level=25,k_e_h3_pan=26,k_e_h3_pos=27,k_e_h3_fb=28,k_e_h4_level=29,k_e_h4_pan=30,k_e_h4_pos=31,k_e_h4_fb=32,k_e_stop=33,k_e_freeze=34,k_e_osc=35,k_e_h1_on=36,k_e_h2_on=37,k_e_h3_on=38,k_e_h4_on=39,k_e_h1_pol=40,k_e_h2_pol=41,k_e_h3_pol=42,k_e_h4_pol=43,k_e_enabled=44 };
    static mpc::PluginInfo info() {
        mpc::PluginInfo i; i.name="Magnetic Tape Machine"; i.vendor="Jerzy Audio";
        i.uniqueId=MPC_FOURCC('J','M','T','1'); i.version=100; i.isInstrument=false;
        i.numInputs=2;i.numOutputs=2;i.tailSamples=0;return i;
    }
    MagneticTapeMachine() : mpc::Plugin(info()) {
        addParam(mpc::floatParam("m_out","Master Out",-24.000000f,12.000000f,0.000000f,"dB",0));
        addParam(mpc::floatParam("e_time","Delay Time",20.000000f,1200.000000f,320.000000f,"ms",0));
        addParam(mpc::floatParam("e_fb","Feedback",0.000000f,120.000000f,40.000000f,"%",0));
        addParam(mpc::floatParam("e_mech","Mechanics",0.000000f,100.000000f,35.000000f,"%",0));
        addParam(mpc::floatParam("e_mix","Mix",0.000000f,100.000000f,33.000000f,"%",0));
        addParam(mpc::floatParam("e_speed","Motor Speed",25.000000f,200.000000f,100.000000f,"%",0));
        addParam(mpc::floatParam("e_inertia","Inertia",0.000000f,100.000000f,40.000000f,"%",0));
        addParam(mpc::floatParam("e_wow","Wow",0.000000f,100.000000f,14.000000f,"%",0));
        addParam(mpc::floatParam("e_flutter","Flutter",0.000000f,100.000000f,8.000000f,"%",0));
        addParam(mpc::floatParam("e_age","Tape Age",0.000000f,100.000000f,20.000000f,"%",0));
        addParam(mpc::floatParam("e_splice","Splice",0.000000f,100.000000f,5.000000f,"%",0));
        addParam(mpc::floatParam("e_slip","Slip",0.000000f,100.000000f,3.000000f,"%",0));
        addParam(mpc::floatParam("e_hf","Repeat loss",0.000000f,100.000000f,35.000000f,"%",0));
        addParam(mpc::choiceParam("e_sync","Clock",{"Free","BPM"},0));
        addParam(mpc::choiceParam("e_div","Division",{"1/16","1/8","1/8D","1/4","1/4D","1/2"},3));
        addParam(mpc::floatParam("e_noise","Noise",0.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::floatParam("e_output","Output",-24.000000f,12.000000f,0.000000f,"dB",0));
        addParam(mpc::floatParam("e_h1_level","H1 Level",0.000000f,100.000000f,75.000000f,"%",0));
        addParam(mpc::floatParam("e_h1_pan","H1 Pan",-100.000000f,100.000000f,-60.000000f,"%",0));
        addParam(mpc::floatParam("e_h1_pos","H1 Position",5.000000f,400.000000f,100.000000f,"%",0));
        addParam(mpc::floatParam("e_h1_fb","H1 Send",0.000000f,100.000000f,25.000000f,"%",0));
        addParam(mpc::floatParam("e_h2_level","H2 Level",0.000000f,100.000000f,75.000000f,"%",0));
        addParam(mpc::floatParam("e_h2_pan","H2 Pan",-100.000000f,100.000000f,60.000000f,"%",0));
        addParam(mpc::floatParam("e_h2_pos","H2 Position",5.000000f,400.000000f,200.000000f,"%",0));
        addParam(mpc::floatParam("e_h2_fb","H2 Send",0.000000f,100.000000f,25.000000f,"%",0));
        addParam(mpc::floatParam("e_h3_level","H3 Level",0.000000f,100.000000f,75.000000f,"%",0));
        addParam(mpc::floatParam("e_h3_pan","H3 Pan",-100.000000f,100.000000f,-30.000000f,"%",0));
        addParam(mpc::floatParam("e_h3_pos","H3 Position",5.000000f,400.000000f,300.000000f,"%",0));
        addParam(mpc::floatParam("e_h3_fb","H3 Send",0.000000f,100.000000f,25.000000f,"%",0));
        addParam(mpc::floatParam("e_h4_level","H4 Level",0.000000f,100.000000f,75.000000f,"%",0));
        addParam(mpc::floatParam("e_h4_pan","H4 Pan",-100.000000f,100.000000f,30.000000f,"%",0));
        addParam(mpc::floatParam("e_h4_pos","H4 Position",5.000000f,400.000000f,400.000000f,"%",0));
        addParam(mpc::floatParam("e_h4_fb","H4 Send",0.000000f,100.000000f,25.000000f,"%",0));
        addParam(mpc::boolParam("e_stop","Tape Stop",false));
        addParam(mpc::boolParam("e_freeze","Freeze",false));
        addParam(mpc::boolParam("e_osc","Oscillate",false));
        addParam(mpc::boolParam("e_h1_on","H1 On",true));
        addParam(mpc::boolParam("e_h2_on","H2 On",false));
        addParam(mpc::boolParam("e_h3_on","H3 On",true));
        addParam(mpc::boolParam("e_h4_on","H4 On",false));
        addParam(mpc::boolParam("e_h1_pol","H1 Invert",false));
        addParam(mpc::boolParam("e_h2_pol","H2 Invert",false));
        addParam(mpc::boolParam("e_h3_pol","H3 Invert",false));
        addParam(mpc::boolParam("e_h4_pol","H4 Invert",false));
        addParam(mpc::boolParam("e_enabled","Echo enabled",true));
    }
    void prepare(double sr,int) override { echo_.prepare(sr);master_=magnetic::dbGain(get(k_m_out)); masterCoeff_=magnetic::smoothCoeff(.016f,echo_.sampleRate()); }
    void reset() override { echo_.reset();master_=magnetic::dbGain(get(k_m_out)); }
    void process(mpc::ProcessContext& ctx) override {
        if (ctx.numFrames<=0 || ctx.numOutputs<1 || !ctx.outputs || !ctx.outputs[0]) return;
        magnetic::EchoParameters p;
        auto pct=[this](int i){return get(i)*.01f;};
        p.timeMs=get(k_e_time);
        p.feedback=pct(k_e_fb);
        p.mechanics=pct(k_e_mech);
        p.mix=pct(k_e_mix);
        p.speed=pct(k_e_speed);
        p.inertia=pct(k_e_inertia);
        p.wow=pct(k_e_wow);
        p.flutter=pct(k_e_flutter);
        p.age=pct(k_e_age);
        p.splice=pct(k_e_splice);
        p.slip=pct(k_e_slip);
        p.hfLoss=pct(k_e_hf);
        p.noise=pct(k_e_noise);
        p.outputDb=get(k_e_output);
        p.sync=getInt(k_e_sync)!=0;
        p.division=getInt(k_e_div);
        p.stop=getBool(k_e_stop);
        p.freeze=getBool(k_e_freeze);
        p.oscillate=getBool(k_e_osc);
        p.enabled=getBool(k_e_enabled);
        p.heads[0]={pct(k_e_h1_level),pct(k_e_h1_pan),pct(k_e_h1_pos),pct(k_e_h1_fb),getBool(k_e_h1_on),getBool(k_e_h1_pol)};
        p.heads[1]={pct(k_e_h2_level),pct(k_e_h2_pan),pct(k_e_h2_pos),pct(k_e_h2_fb),getBool(k_e_h2_on),getBool(k_e_h2_pol)};
        p.heads[2]={pct(k_e_h3_level),pct(k_e_h3_pan),pct(k_e_h3_pos),pct(k_e_h3_fb),getBool(k_e_h3_on),getBool(k_e_h3_pol)};
        p.heads[3]={pct(k_e_h4_level),pct(k_e_h4_pan),pct(k_e_h4_pos),pct(k_e_h4_fb),getBool(k_e_h4_on),getBool(k_e_h4_pol)};
        const float* l=ctx.inputs && ctx.numInputs>0?ctx.inputs[0]:nullptr;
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
