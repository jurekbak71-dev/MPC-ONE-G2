#pragma once
#include "echo_core.h"

// Stage 2: original float real-time implementations. Tape compression, biased
// saturation and tape-motion concept adapted from Jerzy's TapeDrive DSP
// (3ee7f10f69b9488f5cc10087be1a54df097ef789). No external DSP copied.
// All delay storage allocated in prepare; no per-sample transcendental.
namespace magnetic {
inline float norm(float x) {return bounded(x,0,1);}
inline float lerp(float a,float b,float t) {return t<=0.f?a:t>=1.f?b:a+(b-a)*t;}
inline float sat(float x) {
    // Smooth rational tanh approximation, bounded outside +/-3.
    x=std::clamp(x,-3.f,3.f); const float x2=x*x;
    return x*(27.f+x2)/(27.f+9.f*x2);
}
inline float tri(float p) {return 1.f-4.f*std::abs(p-.5f);}
inline void advance(float& p,float step) {p+=step;if(p>=1)p-=1;}
inline Stereo width(Stereo v,float w) {float m=(v.l+v.r)*.5f,s=(v.l-v.r)*.5f*w;return {m+s,m-s};}
inline Stereo safeStereo(float l,float r) {return {bounded(l,-16,16),bounded(r,-16,16)};}
struct RNG {
    uint32_t state=0x5a731eb9u;
    float unit(){state^=state<<13;state^=state>>17;state^=state<<5;return float(state>>8)*(1.f/16777216.f);}
    float bipolar(){return 2.f*unit()-1.f;}
};
class Delay {
    std::vector<Stereo> data_;
    size_t pos_=0;
public:
    void prepare(float sr,float ms){data_.assign(size_t(std::ceil(sr*ms*.001f))+4,{});pos_=0;}
    void reset(){std::fill(data_.begin(),data_.end(),Stereo{});pos_=0;}
    Stereo read(float samples) const {
        if(data_.empty())return {};
        samples=bounded(samples,0,float(data_.size()-3));
        size_t k=size_t(samples);float t=samples-float(k);
        size_t a=pos_>=k?pos_-k:data_.size()-(k-pos_);size_t b=a?a-1:data_.size()-1;
        return {lerp(data_[a].l,data_[b].l,t),lerp(data_[a].r,data_[b].r,t)};
    }
    void write(Stereo s){data_[pos_]=s;}
    void next(){if(++pos_==data_.size())pos_=0;}
};
struct Ramp {
    float v=0; bool ready=false;
    float next(float target,float a){if(!ready){v=target;ready=true;}else v+=a*(target-v);return v;}
};
struct TapeParameters {
    int model=0,formula=0,speed=2;
    float drive=8,bias=0,mix=1,hyst=.5f,comp=.5f,bump=.5f,hf=.12f,wow=.12f,flutter=.08f,age=.1f,drop=0,inputDb=0,outputDb=0,noise=0,cross=.04f;
    bool enabled=false;
};
// Profiles are intentional musical starting points, not measurements of branded machines.
// Drive sensitivity, nominal HF, bump frequency/amount, transport and asymmetry.
struct TapeProfile{float drive,hf,bumpHz,bump,mechanics,bias;};
inline constexpr TapeProfile machines[]={
    {1.00f,19500,65,.09f,.7f,.015f},{.83f,20500,45,.05f,.35f,0},
    {1.23f,14200,105,.17f,1.35f,.04f},{1.08f,17100,78,.13f,.8f,.025f},
    {1.4f,11800,135,.20f,1.7f,.045f},{1.65f,9000,155,.24f,2.f,.055f},
    {1.2f,15000,90,.18f,1.1f,.12f},{1.f,20000,85,.12f,1.f,0}
};
struct Formula {float drive,hf,noise,comp;};
inline constexpr Formula formulas[]={{1,1,1,1},{.93f,1.08f,.65f,.92f},{.79f,1.12f,.8f,.83f},{1.12f,1.15f,.7f,1.02f},{.72f,1.22f,.55f,.76f},{1.25f,.72f,1.7f,1.25f}};
class Tape {
    float sr_=48000,a_=.001f,atk_=.001f,rel_=.001f,dcA_=.001f;
    Stereo env_{},memory_{},dc_{},lp_{},lp2_{},low_{};
    Delay transport_; RNG rng_; Ramp wet_,drive_,bias_,comp_,hyst_,hf_,bump_,bumpA_,cross_,ig_,og_,motion_;
    float phase_=0,flutterPhase_=0,drift_=0,dropEnv_=0; int dropLeft_=0;
public:
    void prepare(float sr){sr_=bounded(sr,8000,192000,48000);a_=smoothCoeff(.016f,sr_);atk_=smoothCoeff(.006f,sr_);rel_=smoothCoeff(.09f,sr_);dcA_=onePole(18,sr_);transport_.prepare(sr_,14);reset();}
    void reset(){env_=memory_=dc_=lp_=lp2_=low_={};transport_.reset();rng_={};wet_=drive_=bias_=comp_=hyst_=hf_=bump_=bumpA_=cross_=ig_=og_=motion_={};phase_=flutterPhase_=drift_=dropEnv_=0;dropLeft_=0;}
    void process(float* l,float* r,size_t n,const TapeParameters& p){
        if(!p.enabled && (!wet_.ready || wet_.v<.0001f)){if(wet_.ready)reset();return;}
        const auto m=machines[std::clamp(p.model,0,7)];const auto f=formulas[std::clamp(p.formula,0,5)];
        const float speed=std::array<float,4>{.50f,.73f,1.f,1.19f}[std::clamp(p.speed,0,3)];
        const float age=norm(p.age),wow=norm(p.wow),flutter=norm(p.flutter);
        const float hfTarget=onePole(m.hf*f.hf*speed*(1-.79f*norm(p.hf))*(1-.48f*age),sr_);
        const float driveTarget=m.drive*f.drive*dbGain(p.drive);
        const float biasTarget=bounded(p.bias,-1,1)*.38f+m.bias;
        const float compTarget=norm(p.comp)*f.comp, hystTarget=norm(p.hyst);
        const float bumpTarget=m.bump*norm(p.bump)/speed, bumpCoeff=onePole(m.bumpHz*speed,sr_);
        const float inputTarget=dbGain(p.inputDb), outputTarget=dbGain(p.outputDb);
        const float dropChance=norm(p.drop)*norm(p.drop)*12.f/sr_;
        const float dropRelease=smoothCoeff(.035f,sr_);
        const float noiseAmp=.013f*norm(p.noise)*f.noise*(.3f+.7f*age);
        const float motionTarget=std::min(1.f,m.mechanics*(wow+flutter+age*.10f));
        for(size_t i=0;i<n;++i){
            const auto dry=safeStereo(l[i],r[i]);float mix=wet_.next(p.enabled?norm(p.mix):0,a_);
            float drive=drive_.next(driveTarget,a_), bias=bias_.next(biasTarget,a_), cm=comp_.next(compTarget,a_),hy=hyst_.next(hystTarget,a_);
            float hg=hf_.next(hfTarget,a_), bg=bump_.next(bumpTarget,a_), ba=bumpA_.next(bumpCoeff,a_);
            float cross=cross_.next(norm(p.cross)*.18f,a_), in=ig_.next(inputTarget,a_), out=og_.next(outputTarget,a_);
            auto channel=[&](float x,float& en,float& mem,float& dc,float& lp,float& lp2,float& low){
                x*=in;float absx=std::abs(x);en+=(absx-en)*(absx>en?atk_:rel_);
                // TapeDrive's program-dependent compression + biased saturation,
                // now separate compression, drive, bias and magnetic-memory controls.
                const float z=x*drive/(1.f+en*cm*3.5f);
                const float ideal=sat(z+bias+hy*.22f*mem)-sat(bias);
                mem+=std::clamp(.015f+.26f*(1.f-hy)+.13f*std::abs(z),.015f,.8f)*(ideal-mem);
                float y=ideal+.065f*hy*sat(z*std::abs(z));
                y/=std::max(1.f,.67f*drive); dc+=dcA_*(y-dc);y-=dc;
                lp+=hg*(y-lp);lp2+=hg*(lp-lp2);
                y=lerp(lp,lp2,.4f*norm(p.hf)+.35f*age);
                low+=ba*(y-low);return y+bg*low;
            };
            Stereo wet{channel(dry.l,env_.l,memory_.l,dc_.l,lp_.l,lp2_.l,low_.l),
                       channel(dry.r,env_.r,memory_.r,dc_.r,lp_.r,lp2_.r,low_.r)};
            wet={lerp(wet.l,wet.r,cross),lerp(wet.r,wet.l,cross)};
            advance(phase_,(.26f+.17f*speed)/sr_);advance(flutterPhase_,(5.2f+1.9f*speed)/sr_);
            float rnd=rng_.bipolar();drift_+=.0006f*(rnd-drift_);
            float motion=motion_.next(motionTarget,a_);
            float delayMs=motion*(3.3f+wow*m.mechanics*(.62f*tri(phase_)+1.2f*drift_)+flutter*m.mechanics*.14f*tri(flutterPhase_));
            transport_.write(wet);wet=transport_.read(delayMs*.001f*sr_);transport_.next();
            if(dropLeft_>0)--dropLeft_;else if(rng_.unit()<dropChance)dropLeft_=int((.012f+.1f*rng_.unit())*sr_);
            dropEnv_+=(float(dropLeft_>0)-dropEnv_)*(dropLeft_>0?atk_:dropRelease);
            float atten=1.f-.86f*norm(p.drop)*dropEnv_;
            wet.l=(wet.l*atten+noiseAmp*rnd)*out;wet.r=(wet.r*atten+noiseAmp*rng_.bipolar())*out;
            l[i]=lerp(dry.l,wet.l,mix);r[i]=lerp(dry.r,wet.r,mix);
        }
    }
};
struct DoubleParameters {
    int mode=0,phase=0;float lag=18,wob=.2f,width=1.1f,blend=.5f,drift=.15f,rate=.4f,depth=.25f,feedback=0,aDb=0,bDb=0,outDb=0,flange=.5f,sweep=2,cross=0;
    bool zero=true,autoFlange=false,enabled=false;
};
class Doubletrack {
    float sr_=48000,a_=.001f,phase_=0,driftPhase_=0,sweepPhase_=0,randomMotion_=0;
    Delay delay_;RNG rng_;Stereo fb_{};Ramp lag_,blend_,width_,feedback_,aGain_,bGain_,out_,enabled_,cross_;
public:
    void prepare(float sr){sr_=bounded(sr,8000,192000,48000);a_=smoothCoeff(.018f,sr_);delay_.prepare(sr_,360);reset();}
    void reset(){phase_=driftPhase_=sweepPhase_=randomMotion_=0;delay_.reset();rng_={};fb_={};lag_=blend_=width_=feedback_=aGain_=bGain_=out_=enabled_=cross_={};}
    void process(float* l,float* r,size_t n,const DoubleParameters& p){
        if(!p.enabled && (!enabled_.ready || enabled_.v<.0001f)){if(enabled_.ready)reset();return;}
        const int mode=std::clamp(p.mode,0,6), phaseMode=std::clamp(p.phase,0,2);
        float rate=bounded(p.rate,.05f,10,.4f),depth=norm(p.depth),wob=norm(p.wob),drift=norm(p.drift);
        float sweep=bounded(p.sweep,.1f,10,2),flange=norm(p.flange);
        float lagTarget=bounded(p.lag,-40,300,18),aTarget=dbGain(p.aDb),bTarget=dbGain(p.bDb),outputTarget=dbGain(p.outDb);
        for(size_t i=0;i<n;++i){
            Stereo dry=safeStereo(l[i],r[i]);
            float enabled=enabled_.next(p.enabled?1.f:0.f,a_), blend=blend_.next(norm(p.blend),a_), w=width_.next(bounded(p.width,0,2),a_);
            float lag=lag_.next(lagTarget,a_),fb=feedback_.next(bounded(p.feedback,-.95f,.95f),a_);
            float ga=aGain_.next(aTarget,a_),gb=bGain_.next(bTarget,a_),go=out_.next(outputTarget,a_),cross=cross_.next(norm(p.cross),a_);
            advance(phase_,rate/sr_);advance(driftPhase_,.17f/sr_);advance(sweepPhase_,1.f/(sweep*sr_));
            randomMotion_+=.0005f*(rng_.bipolar()-randomMotion_);
            float mod=3.0f*wob*tri(phase_)+2.f*drift*(tri(driftPhase_)+randomMotion_);
            float relative=lag+mod;
            switch(mode){
                case 1:relative=(p.autoFlange?tri(sweepPhase_):2.f*flange-1.f)*10.f+mod*.25f+std::clamp(lag,-10.f,10.f)*.15f;if(!p.zero)relative=std::abs(relative)+.5f;break;
                case 2:relative=std::max(8.f,std::abs(lag))+(2.f+10.f*depth)*tri(phase_)+mod;break;
                case 3:relative=std::max(2.f,std::abs(lag))*.66f+mod*.4f;break;
                case 4:relative=std::max(45.f,std::abs(lag))+mod;break;
                case 5:relative=std::max(12.f,std::abs(lag))+mod;break;
                case 6:relative=lag+mod*(1.f+2.f*depth)+depth*4.f*tri(driftPhase_);break;
                default:relative+=depth*2.f*tri(phase_);break;
            }
            // Relative lag may change sign: delay the leading deck, never read future samples.
            float da=std::max(0.f,-relative)*.001f*sr_, db=std::max(0.f,relative)*.001f*sr_;
            Stereo rec{bounded(dry.l+fb*fb_.l,-8,8),bounded(dry.r+fb*fb_.r,-8,8)};
            delay_.write(rec);Stereo A=delay_.read(da),B=delay_.read(db);delay_.next();fb_={sat(B.l),sat(B.r)};
            B={lerp(B.l,B.r,cross),lerp(B.r,B.l,cross)};
            if(mode==3){A.r*=.3f;B.l*=.3f;}
            if(mode==5||phaseMode==2){A.r*=.65f;B=Stereo{B.r*.65f,B.l};}
            float sign=phaseMode==1?-1.f:1.f;
            Stereo y{(1-blend)*ga*A.l+blend*gb*sign*B.l,(1-blend)*ga*A.r+blend*gb*sign*B.r};
            y=width(y,w);l[i]=lerp(dry.l,y.l*go,enabled);r[i]=lerp(dry.r,y.r*go,enabled);
        }
    }
};
struct LofiParameters{
    int device=8,cab=1,amp=0;bool mono=false,enabled=false;
    float age=.27f,dist=.15f,band=.66f,mix=1,size=.5f,res=.25f,drive=.15f,width=1,noise=.05f,crack=.1f,hum=0,rumble=.05f,low=80,high=12000,wow=0,outDb=0;
};
struct DeviceProfile{float low,high,drive,body,mono,noise;};
inline constexpr DeviceProfile devices[]={
    {320,2800,2.4f,.45f,1,1.7f},{175,4200,1.9f,.38f,1,1.2f},{45,12500,1.25f,.12f,.12f,1.4f},
    {275,5600,1.8f,.28f,1,.95f},{110,8800,1.5f,.30f,.3f,.6f},{95,5200,2.8f,.38f,.65f,.45f},
    {42,18500,1.02f,.06f,0,.2f},{25,20500,1,.02f,0,.08f},{20,22000,1,0,0,0}
};
class Lofi {
    float sr_=48000,a_=.001f,phase_=0,humPhase_=0,crackle_=0;RNG rng_;Delay drift_;
    Stereo hp_{},lp_{},lp2_{},body_{},rumble_{};
    Ramp wet_,lowA_,highA_,bodyA_,bodyGain_,drive_,width_,out_,mono_;
public:
    void prepare(float sr){sr_=bounded(sr,8000,192000,48000);a_=smoothCoeff(.018f,sr_);drift_.prepare(sr_,12);reset();}
    void reset(){hp_=lp_=lp2_=body_=rumble_={};phase_=humPhase_=crackle_=0;rng_={};drift_.reset();wet_=lowA_=highA_=bodyA_=bodyGain_=drive_=width_=out_=mono_={};}
    void process(float* l,float* r,size_t n,const LofiParameters& p){
        if(!p.enabled && (!wet_.ready || wet_.v<.0001f)){if(wet_.ready)reset();return;}
        int dev=std::clamp(p.device,0,8),cab=std::clamp(p.cab,0,3);auto m=devices[dev];
        float age=norm(p.age),band=norm(p.band),size=norm(p.size),dist=norm(p.dist);
        float low=std::max(bounded(p.low,20,2000),m.low*(1.3f-.6f*size)*(1.2f-.4f*band));
        float high=std::min(bounded(p.high,1000,20000),m.high*(.3f+.7f*band)*(1-.30f*age));
        if(dev==5){high*=std::array<float,4>{.80f,1.f,.95f,.83f}[cab];low*=std::array<float,4>{1.3f,1.f,.86f,.72f}[cab];}
        high=std::max(low*1.25f,high);
        float hl=onePole(low,sr_),hh=onePole(high,sr_),ba=onePole(130.f+260.f*(1-size),sr_);
        float bodyGain=m.body*(.3f+1.4f*norm(p.res));float gain=m.drive*(1.f+4.f*norm(p.drive)+2.f*dist);
        float noise=.009f*norm(p.noise)*m.noise*(.25f+.75f*age);
        float clickChance=norm(p.crack)*norm(p.crack)*(dev==2?40.f:15.f)/sr_;
        float decay=1.f-smoothCoeff(.002f,sr_),rumbleA=onePole(38,sr_);
        float humAmplitude=.017f*norm(p.hum);float rumbleAmount=.09f*norm(p.rumble);
        float speedDrift=norm(p.wow),outputTarget=dbGain(p.outDb);
        for(size_t i=0;i<n;++i){
            Stereo dry=safeStereo(l[i],r[i]);float mix=wet_.next(p.enabled?norm(p.mix):0,a_);
            float hpa=lowA_.next(hl,a_),lpa=highA_.next(hh,a_),bda=bodyA_.next(ba,a_),bg=bodyGain_.next(bodyGain,a_);
            float g=drive_.next(gain,a_),w=width_.next(bounded(p.width,0,2),a_),out=out_.next(outputTarget,a_);
            // Device profile, nonlinear amplification, speaker body and bandwidth.
            auto chan=[&](float x,float& hp,float& lp,float& lp2,float& body,float& rumble,float rnd){
                hp+=hpa*(x-hp);float v=x-hp;
                float z=v*g;float y=p.amp==0?sat(z+.14f)-sat(.14f):(.65f*sat(z)+.35f*std::clamp(z,-1.f,1.f));
                y/=std::max(1.f,.74f*g);lp+=lpa*(y-lp);lp2+=lpa*(lp-lp2);body+=bda*(lp2-body);
                rumble+=rumbleA*(rnd-rumble);return lp2+bg*body+noise*rnd+rumbleAmount*rumble;
            };
            Stereo y{chan(dry.l,hp_.l,lp_.l,lp2_.l,body_.l,rumble_.l,rng_.bipolar()),chan(dry.r,hp_.r,lp_.r,lp2_.r,body_.r,rumble_.r,rng_.bipolar())};
            advance(phase_,.41f/sr_);advance(humPhase_,50.f/sr_);
            if(rng_.unit()<clickChance)crackle_+=rng_.bipolar()*.17f*norm(p.crack);
            crackle_*=decay;float hum=humAmplitude*tri(humPhase_);
            y.l+=hum+crackle_;y.r+=hum+crackle_;
            drift_.write(y);y=drift_.read(speedDrift*(3.f+1.7f*tri(phase_))*.001f*sr_);drift_.next();
            float mono=mono_.next(p.mono?1.f:m.mono,a_);y=width(y,w*(1-mono));
            l[i]=lerp(dry.l,y.l*out,mix);r[i]=lerp(dry.r,y.r*out,mix);
        }
    }
};
}
