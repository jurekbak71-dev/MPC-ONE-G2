#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

// Original implementation. No host dependency. All allocation is in prepare().
// A single stereo record loop is read by four independently placed heads.
// This milestone models transport through smoothed variable read delay and wet fade;
// it is not a physical capstan/hysteresis solver.
namespace magnetic {
constexpr float pi = 3.14159265358979323846f;
inline float clean(float x, float fallback=0.f) noexcept {return std::isfinite(x)?x:fallback;}
inline float bounded(float x,float lo,float hi,float fallback=0.f) noexcept {return std::clamp(clean(x,fallback),lo,hi);}
inline float dbGain(float db) noexcept {return std::pow(10.f, bounded(db,-60.f,24.f)/20.f);}
inline float onePole(float hz,float sr) noexcept {return 1.f-std::exp(-2.f*pi*std::clamp(hz,1.f,.45f*sr)/sr);}
inline float smoothCoeff(float seconds,float sr) noexcept {return 1.f-std::exp(-1.f/(seconds*sr));}
inline float softLimit(float x) noexcept {return x/(1.f+0.3f*std::abs(x));}
struct Stereo {float l=0.f,r=0.f;};
struct Head {
    float level=.75f, pan=0.f, position=1.f, send=.25f;
    bool enabled=true, invert=false;
};
struct EchoParameters {
    float timeMs=320, feedback=.4f, mechanics=.35f, mix=.33f;
    float speed=1, inertia=.4f, wow=.14f, flutter=.08f;
    float age=.2f, splice=.05f, slip=.03f, hfLoss=.35f, noise=0, outputDb=0;
    bool sync=false, stop=false, freeze=false, oscillate=false, enabled=true;
    int division=3;
    std::array<Head,4> heads{{
        {.75f,-.6f,1.f,.25f,true,false},
        {.75f,.6f,2.f,.25f,false,false},
        {.75f,-.3f,3.f,.25f,true,false},
        {.75f,.3f,4.f,.25f,false,false}
    }};
};
struct EchoTelemetry {
    float inputPeak=0,outputPeak=0,wetPeak=0,motor=0;
    float phase=0;
};
class Echo {
public:
    static constexpr float maxSeconds=20.f;
    void prepare(double sampleRate) {
        sr_=bounded(float(sampleRate),8000.f,192000.f,48000.f);
        const auto size=std::size_t(std::ceil(sr_*maxSeconds))+4u;
        l_.assign(size,0.f);r_.assign(size,0.f);
        smooth_=smoothCoeff(.016f,sr_); reset();
    }
    void reset() noexcept {
        std::fill(l_.begin(),l_.end(),0.f); std::fill(r_.begin(),r_.end(),0.f);
        write_=0; lp_={}; dc_={}; phaseWow_=phaseFlutter_=phaseLoop_=0; random_=0x4a4d5431u;
        flutterY_=0; slipState_=0; initialized_=false; telemetry_={};
        freezeLength_=0; oscActive_=false; oscDc_={}; burst_=0; motor_=1; control_={}; headState_={};
    }
    EchoTelemetry telemetry() const noexcept {return telemetry_;} // audio-thread-only; snapshot externally
    float sampleRate() const noexcept {return sr_;}
    void process(const float* inL,const float* inR,float* outL,float* outR,
                 std::size_t n,const EchoParameters& raw,double tempo=120) noexcept {
        if(l_.empty()||!outL) return;
        auto p=sanitize(raw);
        const float tempoSafe=bounded(float(tempo),30.f,300.f,120.f);
        constexpr std::array<float,6> beats{.25f,.5f,.75f,1.f,1.5f,2.f};
        const float base=p.sync?60000.f/tempoSafe*beats[std::size_t(p.division)]:p.timeMs;
        const float desiredMotor=p.stop?0.f:p.speed;
        const float motorCoeff=smoothCoeff(.025f+1.6f*p.inertia,sr_);
        const float timeCoeff=smoothCoeff(.025f+.23f*p.inertia,sr_);
        const float lpCoeff=onePole(18000.f-15000.f*p.hfLoss-2000.f*p.age,sr_);
        const float dcCoeff=onePole(32.f,sr_);
        const float wetOut=dbGain(p.outputDb);
        const float desiredMix=p.enabled?p.mix:0.f;
        const float sendInput=p.enabled&&!p.freeze?1.f:0.f;
        const bool hold=p.enabled && p.freeze;
        // Copy one integer transport period, without re-filtering or gain loss.
        if(!hold)freezeLength_=0;
        else if(!freezeLength_)freezeLength_=std::size_t(std::clamp(
            std::round(base*.001f*sr_/p.speed),1.f,float(l_.size()-3)));
        const bool osc=p.enabled && p.oscillate && !hold && !p.stop;
        if(osc && !oscActive_){burst_=int(.035f*sr_);oscDc_={};}
        oscActive_=osc;
        const float feedbackTarget=p.feedback;
        std::array<float,4> targetDelay{}, targetAmplitude{}, targetPan{}, targetSend{};
        for(std::size_t h=0;h<4;++h) {
            targetDelay[h]=base*.001f*sr_*p.heads[h].position;
            targetAmplitude[h]=(p.heads[h].enabled?1.f:0.f)*p.heads[h].level*(p.heads[h].invert?-1.f:1.f);
            targetPan[h]=p.heads[h].pan;
            targetSend[h]=(p.heads[h].enabled?1.f:0.f)*p.heads[h].send;
        }
        if(!initialized_) {
            motor_=desiredMotor;control_={desiredMix,feedbackTarget,sendInput,wetOut};
            for(std::size_t h=0;h<4;++h)headState_[h]={targetDelay[h],targetAmplitude[h],targetPan[h],targetSend[h]};
            initialized_=true;
        }
        telemetry_.inputPeak=telemetry_.outputPeak=telemetry_.wetPeak=0;
        const float slipChance=p.slip*p.mechanics*.3f/sr_, phaseInc=.27f/sr_;
        const float flutterInc=6.7f/sr_;
        for(std::size_t i=0;i<n;++i) {
            const float a=bounded(inL?inL[i]:0.f,-16.f,16.f);
            const float b=bounded(inR?inR[i]:a,-16.f,16.f);
            motor_+=(desiredMotor-motor_)*motorCoeff;
            control_[0]+=(desiredMix-control_[0])*smooth_;
            control_[1]+=(feedbackTarget-control_[1])*smooth_;
            control_[2]+=(sendInput-control_[2])*smooth_;
            control_[3]+=(wetOut-control_[3])*smooth_;
            // Triangle phase components: slow wow and fast flutter. No per-sample transcendental.
            phaseWow_+=phaseInc*std::max(.03f,motor_); if(phaseWow_>=1)phaseWow_-=1;
            phaseFlutter_+=flutterInc*std::max(.03f,motor_); if(phaseFlutter_>=1)phaseFlutter_-=1;
            phaseLoop_+=std::max(0.f,motor_)/(2.9f*sr_); if(phaseLoop_>=1)phaseLoop_-=1;
            const float rnd=randomBipolar(); flutterY_+=.006f*(rnd-flutterY_);
            if(randomUnit()<slipChance)slipState_=.018f*randomBipolar();
            slipState_*=.9996f;
            const float mod=p.mechanics*(.006f*p.wow*triangle(phaseWow_)
              +.0012f*p.flutter*(triangle(phaseFlutter_)+flutterY_)+slipState_);
            const float moving=std::clamp(motor_/.22f,0.f,1.f);
            const float motorDiv=std::max(.08f,motor_);
            // Short attenuation at the splice position once per nominal transport revolution.
            const float spliceGain=1.f-.55f*p.splice*p.mechanics*std::max(0.f,1.f-phaseLoop_/.009f);
            Stereo wet{},feedback{};float sumAmp=0, sumSend=0;
            for(std::size_t h=0;h<4;++h) {
                auto& s=headState_[h];
                s[0]+=(targetDelay[h]-s[0])*timeCoeff;
                s[1]+=(targetAmplitude[h]-s[1])*smooth_;
                s[2]+=(targetPan[h]-s[2])*smooth_;
                s[3]+=(targetSend[h]-s[3])*smooth_;
                const auto tap=read(s[0]/motorDiv*(1.f+mod));
                const float panL=1.f-std::max(0.f,s[2]), panR=1.f+std::min(0.f,s[2]);
                const float gain=s[1]*spliceGain;
                wet.l+=tap.l*gain*panL;wet.r+=tap.r*gain*panR;
                const float fg=gain*s[3];
                feedback.l+=tap.l*fg*panL;feedback.r+=tap.r*fg*panR;
                sumAmp+=std::abs(gain); sumSend+=std::abs(fg);
            }
            // Peak-safe summation across heads. Send 0 removes the head from feedback,
            // not the audible output. Nonzero send drives the recording loop.
            const float wetNorm=1.f/std::max(1.f,sumAmp);
            const float sendNorm=1.f/std::max(1.f,sumSend);
            wet.l*=wetNorm*moving;wet.r*=wetNorm*moving;
            float fL=feedback.l*sendNorm, fR=feedback.r*sendNorm;
            lp_.l+=lpCoeff*(fL-lp_.l);lp_.r+=lpCoeff*(fR-lp_.r);
            dc_.l+=dcCoeff*(lp_.l-dc_.l);dc_.r+=dcCoeff*(lp_.r-dc_.r);
            // Degradation is applied on each new recording pass; DC blocker is in feedback only.
            fL=lp_.l-dc_.l;fR=lp_.r-dc_.r;
            const float noiseAmp=.008f*p.noise*(.1f+.9f*p.age)*moving*control_[2];
            float recL=a*control_[2]*moving+softLimit(fL*(1.f+.25f*p.age))*control_[1]*moving+noiseAmp*rnd;
            float recR=b*control_[2]*moving+softLimit(fR*(1.f+.25f*p.age))*control_[1]*moving+noiseAmp*randomBipolar();
            if(hold){
                const auto loop=read(float(freezeLength_));
                recL=loop.l; recR=loop.r;
            }else if(osc){
                // Positive feedback from the transport, independent of attenuated head sends.
                // A short, tapered excitation starts the loop even from silence.
                float seed=0.f;
                if(burst_>0){
                    const float t=float(--burst_)/sr_;
                    seed=.08f*std::sin(2*pi*440*t)*std::sin(pi*t/.035f);
                }
                const auto loop=read(base*.001f*sr_/motorDiv*(1.f+mod));
                auto sustain=[&](float v,float& dc){
                    dc+=dcCoeff*(v-dc);
                    float z=1.48f*(v-dc)+seed;
                    return moving*z/(1.f+1.6f*std::abs(z));
                };
                recL=a*control_[2]*moving+sustain(loop.l,oscDc_.l);
                recR=b*control_[2]*moving+sustain(loop.r,oscDc_.r);
            }
            l_[write_]=std::clamp(recL,-4.f,4.f);r_[write_]=std::clamp(recR,-4.f,4.f);
            if(++write_==l_.size())write_=0;
            const float ml=control_[0]; const float ol=a*(1.f-ml)+wet.l*ml*control_[3];
            const float orr=b*(1.f-ml)+wet.r*ml*control_[3];
            outL[i]=clean(ol);if(outR)outR[i]=clean(orr);
            telemetry_.inputPeak=std::max({telemetry_.inputPeak,std::abs(a),std::abs(b)});
            telemetry_.wetPeak=std::max({telemetry_.wetPeak,std::abs(wet.l),std::abs(wet.r)});
            telemetry_.outputPeak=std::max({telemetry_.outputPeak,std::abs(ol),std::abs(orr)});
        }
        telemetry_.motor=motor_;telemetry_.phase=phaseLoop_;
    }
private:
    float sr_=48000,smooth_=.001f,motor_=1,phaseWow_=0,phaseFlutter_=0,phaseLoop_=0,flutterY_=0,slipState_=0;
    std::uint32_t random_=0x4a4d5431u;
    std::vector<float> l_,r_;
    std::size_t write_=0;
    std::size_t freezeLength_=0;
    int burst_=0;
    bool oscActive_=false;
    bool initialized_=false;
    std::array<float,4> control_{};
    std::array<std::array<float,4>,4> headState_{};
    Stereo oscDc_{},lp_{},dc_{};EchoTelemetry telemetry_{};
    static float triangle(float phase) noexcept {return 1.f-4.f*std::abs(phase-.5f);}
    float randomUnit() noexcept {random_^=random_<<13;random_^=random_>>17;random_^=random_<<5;return float(random_>>8)*(1.f/16777216.f);}
    float randomBipolar() noexcept {return 2.f*randomUnit()-1.f;}
    Stereo read(float delay) const noexcept {
        delay=bounded(delay,1.f,float(l_.size()-3),1.f);
        auto k=std::size_t(delay);const float frac=delay-float(k);
        const auto i0=write_>=k?write_-k:l_.size()-(k-write_);
        const auto i1=i0?i0-1:l_.size()-1;
        return {l_[i0]+frac*(l_[i1]-l_[i0]),r_[i0]+frac*(r_[i1]-r_[i0])};
    }
    static EchoParameters sanitize(EchoParameters p) noexcept {
        p.timeMs=bounded(p.timeMs,20,1200,320);p.feedback=bounded(p.feedback,0,1.2f,.4f);
        p.speed=bounded(p.speed,.25f,2,1);p.mix=bounded(p.mix,0,1,.33f);
        p.mechanics=bounded(p.mechanics,0,1);p.inertia=bounded(p.inertia,0,1);
        p.wow=bounded(p.wow,0,1);p.flutter=bounded(p.flutter,0,1);p.age=bounded(p.age,0,1);
        p.splice=bounded(p.splice,0,1);p.slip=bounded(p.slip,0,1);p.hfLoss=bounded(p.hfLoss,0,1);
        p.noise=bounded(p.noise,0,1);p.outputDb=bounded(p.outputDb,-24,12);p.division=std::clamp(p.division,0,5);
        for(auto& h:p.heads){h.level=bounded(h.level,0,1);h.pan=bounded(h.pan,-1,1);h.position=bounded(h.position,.05f,4,1);h.send=bounded(h.send,0,1);}
        return p;
    }
};
}
