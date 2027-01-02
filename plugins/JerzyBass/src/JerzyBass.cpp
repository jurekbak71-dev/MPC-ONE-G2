#include "mpc_plugin.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

class JerzyBass final : public mpc::Plugin {
    enum P { Volume, Model, Art, Position, Pickup, Tone, Sustain, Release, Noise,
             Slide, Bend, Drive, Comp, Cab, Low, High, AmpOn, CompOn, CabOn, Legato, Morph, PeakL, PeakR, Count };
    static constexpr int V=8;
    static constexpr float pi=3.14159265358979323846f;
    struct Sample { int art=0,root=0,layer=0,rr=0; float tune=0; std::vector<int16_t> pcm; };
    struct Voice {
        int note=-1,ch=0,age=0,art=0;
        bool held=false,pedal=false;
        const Sample* sample=nullptr; const Sample* noise=nullptr;
        double pos=0,noisePos=0;
        float pitch=0,base=0,env=1,amp=0,attack=0,step=0,lp=0,bright=0,noiseGain=0,damp=1;
    };
    std::vector<Sample> bank;
    std::array<Voice,V> voices{};
    std::array<float,16> bend{},lastPitch{};
    std::array<bool,16> sustainPedal{},hasPitch{};
    float sr=44100,toneLP=0,cabLP=0,bassLP=0,highLP=0,dc=0,master=0,compEnv=0;
    uint32_t seed=1234567;
    int clock=0,meterClock=0; float meter=0;
    std::array<float,Count> p{};
    static mpc::PluginInfo info() {
        mpc::PluginInfo i;
        i.name="Jerzy Bass 0.2.0"; i.vendor="Jerzy Audio";
        i.uniqueId=MPC_FOURCC('J','B','a','1');
        i.version=200; i.isInstrument=true; i.numInputs=0; i.numOutputs=2; return i;
    }
    static float pole(float hz,float rate) { return 1-std::exp(-2*pi*hz/rate); }
    bool loadBank() {
        std::vector<uint8_t> data;
        bank.clear();
        if(!mpc::readFile(mpc::contentPath("BassBank.bin"),data)||data.size()<8||data.size()>100000000||std::memcmp(data.data(),"JBB2",4))return false;
        size_t pos=4;
        auto get32=[&](){uint32_t x=0;for(int k=0;k<4;++k)x|=uint32_t(data[pos++])<<(8*k);return x;};
        auto n=get32(); if(n<25||n>500)return false;
        std::vector<Sample> tmp;tmp.reserve(n);
        for(unsigned j=0;j<n;++j){
            if(pos+24>data.size())return false;
            Sample s;s.art=get32();s.root=get32();s.layer=get32();s.rr=get32();
            uint32_t bits=get32();std::memcpy(&s.tune,&bits,4);uint32_t frames=get32();
            if(s.art>8||s.root>127||s.layer>2||s.rr>8||!std::isfinite(s.tune)||std::abs(s.tune-s.root)>2||!frames||frames>44100*8||pos+2ull*frames>data.size())return false;
            s.pcm.resize(frames);
            for(auto& x:s.pcm){uint16_t u=uint16_t(data[pos])|(uint16_t(data[pos+1])<<8);pos+=2;x=static_cast<int16_t>(u);}
            tmp.push_back(std::move(s));
        }
        if(pos!=data.size())return false;
        bank=std::move(tmp); return true;
    }
    const Sample* select(int art,int note,int layer,int rr) const {
        const Sample* best=nullptr;int cost=100000;
        for(auto& s:bank)if(s.art==art){
            int d=std::abs(note-s.root)*16+std::abs(layer-s.layer)*100+std::abs(rr-s.rr);
            if(d<cost){best=&s;cost=d;}
        }
        return best;
    }
    static float read(const Sample* s,double pos) {
        if(!s||pos<0||pos>=s->pcm.size())return 0;
        int i=int(pos), n=int(s->pcm.size());float t=float(pos-i);
        auto at=[&](int k){return k>=0&&k<n?s->pcm[k]/32768.f:0.f;};
        float a=at(i-1),b=at(i),c=at(i+1),d=at(i+2);
        return b+.5f*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*(b-c)+d-a)));
    }
    void start(int note,int ch,int velocity) {
        Voice* target=&voices[0];
        for(auto& v:voices) {if(v.note<0){target=&v;break;}if((!v.held&&target->held)||(v.held==target->held&&v.age>target->age))target=&v;}
        Voice& v=*target;v=Voice{};v.note=note;v.ch=ch;v.held=true;v.base=float(note);
        bool overlap=false;for(const auto& o:voices)if(&o!=&v&&o.note>=0&&o.ch==ch&&o.held)overlap=true;
        v.pitch=hasPitch[ch]&&p[Slide]>0&&(!p[Legato]||overlap)?lastPitch[ch]:v.base+bend[ch]*p[Bend];
        lastPitch[ch]=v.base;hasPitch[ch]=true;
        v.art=int(p[Art]);float vel=velocity/127.f;int layer=velocity<=50?0:velocity<=110?1:2;
        int rr=int(seed++&1);
        int model=int(p[Model]);int art=v.art==0||v.art==4?(model==1?0:5):1;
        v.sample=select(art,note,art==5?layer:1,rr);
        if(!v.sample){v.note=-1;return;}
        v.noise=select(v.art==2||v.art==3?6:v.art==4?7:8,36,1,rr);
        v.amp=.48f*std::pow(vel,1.5f);
        v.noiseGain=p[Noise]*std::pow(vel,1.7f)*(v.art==2?.27f:v.art==3?.22f:v.art==4?.10f:.025f);
        float hz=(650+9500*vel*vel)*(.75f+.45f*p[Position]+.45f*p[Pickup])*(model==2?.70f:model==1?1.12f:1.f);
        v.bright=pole(std::min(hz,sr*.4f),sr);
        float life=v.art==4?.060f+.09f*p[Sustain]:.34f+4.f*p[Sustain];
        v.damp=std::exp(-1/(sr*life));
        v.step=44100.f/sr*std::exp2((v.pitch-v.sample->tune)/12);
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
        addParam(floatParam("comp","Compressor",0,1,.12f));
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
        addProgram("Round Finger",{.75f,0,0,.52f,.2f,.65f,.65f,95,.3f,0,2,.1f,.12f,1,0,0,1,1,1,0,0,0,0});
        addProgram("Rock Pick",{.75f,1,1,.28f,.42f,.83f,.65f,80,.5f,0,2,.27f,.15f,2,1,2,1,1,1,0,0,0,0});
        addProgram("Funk Slap",{.72f,1,2,.3f,.33f,.92f,.65f,75,.7f,0,2,.05f,.12f,0,2,2,1,1,1,0,0,0,0});
        addProgram("Popping",{.72f,1,3,.44f,.42f,.84f,.65f,80,.6f,0,2,.08f,.3f,2,0,2,1,1,1,0,0,0,0});
        addProgram("Palm Mute",{.8f,0,4,.28f,.2f,.48f,.25f,45,.4f,0,2,.12f,.25f,1,1,-1,1,1,1,0,0,0,0});
        addProgram("Fretless Glide",{.75f,2,0,.55f,.13f,.64f,.8f,140,.22f,65,2,.05f,.2f,0,0,0,1,1,1,0,0,0,0});
    }
    void prepare(double rate,int) override {sr=(float)std::clamp(rate,8000.,192000.);reset();if(!loadBank())std::fprintf(stderr,"Jerzy Bass: missing or invalid BassBank.bin\n");}
    void reset() override {voices={};seed=1234567;bend={};lastPitch={};sustainPedal={};hasPitch={};clock=meterClock=0;meter=0;toneLP=cabLP=bassLP=highLP=dc=compEnv=0;master=get(Volume);}
    void process(mpc::ProcessContext& ctx) override {
        for(int k=0;k<Count;++k)p[k]=get(k);
        float brightness=std::min(1.f,p[Tone]+.35f*p[Morph]);
        float toneA=pole(450+10000*brightness*brightness,sr);
        float cabA=pole(p[Cab]==1?2200:4800,sr),lowA=pole(160,sr),highA=pole(1700,sr),dcA=pole(10,sr);
        float rel=std::exp(-3.f/(sr*p[Release]*.001f));
        float slideA=p[Slide]<=0?1:1-std::exp(-16/(sr*p[Slide]*.001f));
        float low=std::pow(10.f,p[Low]/20),high=std::pow(10.f,p[High]/20);
        float gainA=pole(20,sr);
        int ev=0;
        for(int i=0;i<ctx.numFrames;++i) {
            while(ev<ctx.numMidiEvents&&ctx.midi[ev].sampleOffset<=i)handle(ctx.midi[ev++]);
            float x=0;
            for(auto& v:voices) {
                if(v.note<0)continue;
                if((clock&15)==0){v.pitch+=(v.base+bend[v.ch]*p[Bend]-v.pitch)*slideA;v.step=44100.f/sr*std::exp2((v.pitch-v.sample->tune)/12);}
                float z=read(v.sample,v.pos);v.pos+=v.step;
                v.lp+=v.bright*(z-v.lp);
                z=v.lp;
                if(v.art==3)z=.74f*z+.26f*(read(v.sample,v.pos)-v.lp);
                float transient=read(v.noise,v.noisePos)*v.noiseGain;v.noisePos+=44100.f/sr;
                v.attack=std::min(1.f,v.attack+1/(sr*.0005f));
                x+=(z*v.amp+transient)*v.env*v.attack;
                v.env*=v.damp;if(!v.held&&!v.pedal)v.env*=rel;
                ++v.age;
                if(v.env<.00015f||v.pos>=v.sample->pcm.size()||v.age>(int)(sr*30))v.note=-1;
            }
            clock=(clock+1)&15;
            toneLP+=toneA*(x-toneLP);x=toneLP;
            bassLP+=lowA*(x-bassLP);highLP+=highA*(x-highLP);x+=(low-1)*bassLP+(high-1)*(x-highLP);
            float absx=std::abs(x); compEnv+=(absx-compEnv)*(absx>compEnv?.025f:.001f);
            if(p[CompOn])x/=1+p[Comp]*2.3f*std::max(0.f,compEnv-.012f);
            float drive=std::min(1.f,p[Drive]+.28f*p[Morph]);
            if(p[AmpOn]){float d=1+drive*3;x=std::tanh(d*x)/(1+.85f*drive);}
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
