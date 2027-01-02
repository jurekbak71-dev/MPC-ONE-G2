#include "mpc_plugin.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>

class JerzyBass final : public mpc::Plugin {
    enum P { Volume, Model, Art, Position, Pickup, Tone, Sustain, Release, Noise,
             Slide, Bend, Drive, Comp, Cab, Low, High, AmpOn, CompOn, CabOn, Legato, Morph, PeakL, PeakR, Count };
    static constexpr int V=8, H=24;
    static constexpr float pi=3.14159265358979323846f;
    struct Mode { float x=0,y=0,c=1,s=0,loss=0; };
    struct Voice {
        std::array<Mode,H> m{};
        int note=-1,ch=0, age=0, art=0;
        bool held=false, pedal=false;
        float pitch=0, base=0, env=0, amp=0, release=0, noise=0, noiseFilter=0;
        float attack=0, attackStep=0, transient=0;
        uint32_t rng=1;
    };
    std::array<Voice,V> voices{};
    std::array<float,16> bend{},lastPitch{};
    std::array<bool,16> sustainPedal{},hasPitch{};
    float sr=44100, toneLP=0, cabLP=0, bassLP=0, highLP=0, dc=0, master=0, compEnv=0;
    uint32_t seed=1234567;
    int clock=0, meterClock=0; float meter=0;
    std::array<float,Count> p{};
    static mpc::PluginInfo info() {
        mpc::PluginInfo i;
        i.name="Jerzy Bass 0.1.0"; i.vendor="Jerzy Audio";
        i.uniqueId=MPC_FOURCC('J','B','a','1');
        i.version=100; i.isInstrument=true; i.numInputs=0; i.numOutputs=2; return i;
    }
    static float pole(float hz,float rate) { return 1-std::exp(-2*pi*hz/rate); }
    static float rn(uint32_t& r) { r^=r<<13; r^=r>>17; r^=r<<5; return (float)(r>>8)/8388608.0f-1; }
    void coefficients(Voice& v) {
        float f=mpc::noteToHz(v.pitch);
        float stiff=(int)p[Model]==2?0.000018f:0.000035f;
        for(int k=0;k<H;++k) {
            float n=k+1, hz=f*n*std::sqrt(1+stiff*(n*n-1));
            auto& m=v.m[k];
            if(hz>=sr*.46f) {m.x=m.y=0;m.c=1;m.s=0;continue;}
            float w=2*pi*hz/sr;
            m.c=std::cos(w)*m.loss; m.s=std::sin(w)*m.loss;
        }
    }
    void start(int note,int ch,int velocity) {
        Voice* target=&voices[0];
        for(auto& v:voices) {
            if(v.note<0){target=&v;break;}
            if((!v.held && target->held) || (v.held==target->held && v.age>target->age))target=&v;
        }
        Voice& v=*target; v=Voice{};
        v.rng=(seed+=0x9e3779b9u)|1; v.note=note;v.ch=ch;v.held=true; v.base=(float)note;
        bool overlapping=false; for(const auto& other:voices) if(&other!=&v && other.note>=0 && other.ch==ch && other.held) overlapping=true;
        v.pitch=hasPitch[ch] && p[Slide]>0 && (!p[Legato]||overlapping) ? lastPitch[ch] : v.base+bend[ch]*p[Bend];
        lastPitch[ch]=v.base;hasPitch[ch]=true;
        v.env=1; v.art=(int)p[Art]; v.amp=.26f*std::pow(velocity/127.f,.76f);
        v.attackStep=1/(sr*(v.art==2?.0008f:.0025f));
        float pluck=.06f+.40f*p[Position]+rn(v.rng)*.010f;
        float bright=std::array<float,5>{.85f,1.30f,1.65f,1.50f,.65f}[v.art]*(.78f+.37f*velocity/127.f);
        float life=std::array<float,5>{1,1,.65f,.85f,.12f}[v.art]*(.18f+2.6f*p[Sustain]);
        float norm=0;
        for(int i=0;i<H;++i) {
            float n=i+1;
            float excitation=std::sin(pi*n*pluck)/std::pow(n,1.35f/bright);
            float neck=std::sin(pi*n*.23f), bridge=std::sin(pi*n*.075f);
            float model=(int)p[Model]==0? .75f*neck+.25f*bridge : (int)p[Model]==1? .40f*neck+.60f*bridge : .85f*neck+.15f*bridge;
            float pickup= model*(1-p[Pickup]) + bridge*p[Pickup];
            float a=excitation*pickup;
            if(v.art==2 || v.art==3) a*=1+.04f*n;
            if(v.art==4) a*=std::exp(-.10f*n);
            auto& m=v.m[i];
            m.x=a; m.y=0; norm+=std::abs(a);
            float decay=life/(1+.08f*n*n/(.5f+p[Tone]));
            m.loss=std::exp(-1/(sr*decay));
        }
        float scale=1/std::max(.45f,norm*.62f);
        for(auto& m:v.m)m.x*=scale;
        v.noise=p[Noise]*std::array<float,5>{.20f,.30f,.65f,.50f,.22f}[v.art]*(velocity/127.f);
        v.transient=v.art==2?.25f:v.art==3?.17f:v.art==1?.09f:.026f;
        coefficients(v);
    }
    void handle(const mpc::MidiEvent& e) {
        int ch=e.channel();
        if(e.isNoteOn()) start(e.note(),ch,e.velocity());
        else if(e.isNoteOff()) { for(auto& v:voices) if(v.note==e.note()&&v.ch==ch&&v.held){v.held=false;v.pedal=sustainPedal[ch];} }
        else if(e.isPitchBend()) bend[ch]=e.pitchBend()/8192.f;
        else if(e.isController()) {
            if(e.controller()==64){sustainPedal[ch]=e.controllerValue()>=64;if(!sustainPedal[ch])for(auto&v:voices)if(v.ch==ch)v.pedal=false;}
            if(e.controller()==120 || e.controller()==123){for(auto&v:voices)if(v.ch==ch){v.held=v.pedal=false;if(e.controller()==120)v.note=-1;}sustainPedal[ch]=false;hasPitch[ch]=false;}
        }
    }
public:
    JerzyBass():mpc::Plugin(info()) {
        using namespace mpc;
        addParam(floatParam("volume","Volume",0,1,.75f));
        addParam(choiceParam("model","Bass Model",{"P-style","J-style","Fretless"},0));
        addParam(choiceParam("art","Technique",{"Finger","Pick","Slap","Pop","Mute"},0));
        addParam(floatParam("position","Pluck Pos",0,1,.52f));
        addParam(floatParam("pickup","Pickup",0,1,.20f));
        addParam(floatParam("tone","Tone",0,1,.65f));
        addParam(floatParam("sustain","Sustain",0,1,.65f));
        addParam(floatParam("release","Release",10,650,95,"ms"));
        addParam(floatParam("noise","String Noise",0,1,.30f));
        addParam(floatParam("slide","Slide",0,250,0,"ms"));
        addParam(intParam("bend","Bend Range",1,12,2,"st"));
        addParam(floatParam("drive","Amp Drive",0,1,.10f));
        addParam(floatParam("comp","Compressor",0,1,.25f));
        addParam(choiceParam("cab","Cabinet",{"DI","Warm","Bright"},1));
        addParam(floatParam("low","Bass EQ",-12,12,0,"dB"));
        addParam(floatParam("high","Treble EQ",-12,12,0,"dB"));
        addParam(boolParam("amp_on","Amp On",true));
        addParam(boolParam("comp_on","Comp On",true));
        addParam(boolParam("cab_on","Cab On",true));
        addParam(boolParam("legato","Legato Only",false));
        addParam(floatParam("morph","Touch Morph",0,1,0));
        auto ml=floatParam("peak_l","Output L",0,1,0);ml.automatable=false;addParam(ml);
        auto mr=floatParam("peak_r","Output R",0,1,0);mr.automatable=false;addParam(mr);
        addProgram("Round Finger",{.75f,0,0,.52f,.2f,.65f,.65f,95,.3f,0,2,.1f,.25f,1,0,0,1,1,1,0,0,0,0});
        addProgram("Rock Pick",{.75f,1,1,.28f,.42f,.83f,.65f,80,.5f,0,2,.38f,.4f,2,1,2,1,1,1,0,0,0,0});
        addProgram("Funk Slap",{.72f,1,2,.3f,.33f,.92f,.65f,75,.7f,0,2,.05f,.45f,0,2,2,1,1,1,0,0,0,0});
        addProgram("Popping",{.72f,1,3,.44f,.42f,.84f,.65f,80,.6f,0,2,.08f,.3f,2,0,2,1,1,1,0,0,0,0});
        addProgram("Palm Mute",{.8f,0,4,.28f,.2f,.48f,.25f,45,.4f,0,2,.12f,.25f,1,1,-1,1,1,1,0,0,0,0});
        addProgram("Fretless Glide",{.75f,2,0,.55f,.13f,.64f,.8f,140,.22f,65,2,.05f,.2f,0,0,0,1,1,1,0,0,0,0});
    }
    void prepare(double rate,int) override {sr=(float)std::clamp(rate,8000.,192000.);reset();}
    void reset() override {voices={};bend={};lastPitch={};sustainPedal={};hasPitch={};clock=meterClock=0;meter=0;toneLP=cabLP=bassLP=highLP=dc=compEnv=0;master=get(Volume);}
    void process(mpc::ProcessContext& ctx) override {
        for(int k=0;k<Count;++k)p[k]=get(k);
        float brightness=std::min(1.f,p[Tone]+.35f*p[Morph]);
        float toneA=pole(450+10000*brightness*brightness,sr);
        float cabA=pole(p[Cab]==1?2200:4800,sr),lowA=pole(160,sr),highA=pole(1700,sr),dcA=pole(10,sr);
        float rel=std::exp(-1/(sr*p[Release]*.001f));
        float slideA=p[Slide]<=0?1:1-std::exp(-16/(sr*p[Slide]*.001f));
        float low=std::pow(10.f,p[Low]/20),high=std::pow(10.f,p[High]/20);
        float gainA=pole(20,sr),noiseDecay=std::exp(-1/(sr*.017f));
        int ev=0;
        for(int i=0;i<ctx.numFrames;++i) {
            while(ev<ctx.numMidiEvents&&ctx.midi[ev].sampleOffset<=i)handle(ctx.midi[ev++]);
            float x=0;
            for(auto& v:voices) {
                if(v.note<0)continue;
                if((clock&15)==0){v.pitch+=(v.base+bend[v.ch]*p[Bend]-v.pitch)*slideA;coefficients(v);}
                float z=0; for(auto& m:v.m){z+=m.x;float a=m.c*m.x-m.s*m.y; m.y=m.s*m.x+m.c*m.y;m.x=a;}
                float n=rn(v.rng);v.noiseFilter+=(n-v.noiseFilter)*.18f;
                z+=(n-v.noiseFilter)*v.noise + v.transient*(n*.25f+v.noiseFilter*.75f);v.noise*=noiseDecay;v.transient*=.996f;
                v.attack=std::min(1.f,v.attack+v.attackStep);
                x+=z*v.env*v.amp*v.attack;
                if(!v.held&&!v.pedal)v.env*=rel;
                if(v.age<2000000000)++v.age;
                if(v.env<.00015f||v.age>(int)(sr*30))v.note=-1;
            }
            clock=(clock+1)&15;
            toneLP+=toneA*(x-toneLP);x=toneLP;
            bassLP+=lowA*(x-bassLP);highLP+=highA*(x-highLP);x+=(low-1)*bassLP+(high-1)*(x-highLP);
            float absx=std::abs(x); compEnv+=(absx-compEnv)*(absx>compEnv?.025f:.001f);
            if(p[CompOn])x/=1+p[Comp]*5*std::max(0.f,compEnv-.045f);
            float drive=std::min(1.f,p[Drive]+.28f*p[Morph]);
            if(p[AmpOn]){float d=1+drive*7;x=std::tanh(d*x)/(1+.65f*drive);}
            cabLP+=cabA*(x-cabLP);if(p[CabOn] && p[Cab]!=0)x=cabLP;
            dc+=dcA*(x-dc);x-=dc;
            master+=gainA*(p[Volume]-master);
            x=std::clamp(x*master,-.98f,.98f);
            meter=std::max(std::abs(x),meter*.9997f);
            for(int c=0;c<ctx.numOutputs;++c)ctx.outputs[c][i]=x;
        }
        meterClock+=ctx.numFrames;
        if(meterClock>=sr*.075f){meterClock=0;set(PeakL,meter);set(PeakR,meter);}
    }
};
MPC_PLUGIN_ENTRY(JerzyBass)
