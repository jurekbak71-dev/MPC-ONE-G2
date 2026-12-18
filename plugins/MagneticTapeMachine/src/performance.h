#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace magnetic {
// Per-target smoothing prevents jumps when changing assignments or switching XY off.
// No host parameter writes: modulation acts solely on the DSP values.
class Performance {
    std::array<float,10> offsets_{};
public:
    void reset() noexcept { offsets_.fill(0.f); }
    void advance(bool enabled,float x,float y,float amount,float ms,int xt,int yt,int frames,float sr) noexcept {
        std::array<float,10> target{};
        auto add=[&](int i,float v){if(i>0&&i<10)target[i]+=std::clamp(v*.02f-1.f,-1.f,1.f)*std::clamp(amount*.01f,0.f,1.f);};
        if(enabled){add(xt,x);add(yt,y);}
        const float k=ms<=0?1.f:1.f-std::exp(-float(frames)/(std::max(sr,1.f)*ms*.001f));
        for(size_t i=1;i<offsets_.size();++i){
            offsets_[i]+=k*(std::clamp(target[i],-1.f,1.f)-offsets_[i]);
            if(std::abs(offsets_[i])<1e-6f)offsets_[i]=0.f;
        }
    }
    float apply(int i,float base,float lo,float hi,float depth) const noexcept {
        if(offsets_[i]==0.f)return base;
        return std::clamp(base+depth*offsets_[i],lo,hi);
    }
    float feedback(float base) const noexcept {
        // XY cannot increase an already-high manual feedback setting; direct
        // manual feedback and explicit oscillator modes remain unchanged.
        if(offsets_[3]==0.f)return base*.01f;
        const float cap=std::max(base,98.f);
        return std::clamp(base+35.f*offsets_[3],0.f,cap)*.01f;
    }
};
// Peak detector across all blocks since the last GUI tick, -60..0 dBFS.
// Fast attack / 24 dB per second display release. No allocations or callbacks.
class PeakTelemetry {
    int frames_=0;
    float in_=0,out_=0,heldIn_=0,heldOut_=0;
    static float normalized(float p) noexcept {
        return std::clamp((20.f*std::log10(std::max(p,.001f))+60.f)/60.f,0.f,1.f);
    }
public:
    void reset() noexcept {frames_=0;in_=out_=heldIn_=heldOut_=0;}
    void input(float l,float r) noexcept {in_=std::max({in_,std::abs(l),std::abs(r)});}
    void output(float l,float r) noexcept {out_=std::max({out_,std::abs(l),std::abs(r)});}
    bool advance(int frames,float sr) noexcept {
        frames_+=frames;
        if(frames_<sr/30.f)return false;
        const float decay=.4f*frames_/sr;
        heldIn_=std::max(normalized(in_),heldIn_-decay);
        heldOut_=std::max(normalized(out_),heldOut_-decay);
        frames_=0;in_=out_=0;return true;
    }
    float inValue() const noexcept {return heldIn_;}
    float outValue() const noexcept {return heldOut_;}
};
}
