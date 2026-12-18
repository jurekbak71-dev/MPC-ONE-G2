#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace magnetic {
struct Assignment { int target=0; float depth=0; };
using Assignments=std::array<std::array<Assignment,4>,2>;
class Performance {
    using Targets=std::array<float,10>;
    std::array<Targets,2> manual_{},momentary_{};
    Targets offsets_{};
    static void smooth(Targets& state,const Targets& target,float ms,int frames,float sr) noexcept {
        const float k=ms<=0?1.f:1.f-std::exp(-float(frames)/(std::max(sr,1.f)*ms*.001f));
        for(size_t i=1;i<state.size();++i){
            state[i]+=k*(std::clamp(target[i],-1.f,1.f)-state[i]);
            if(std::abs(state[i])<1e-6f)state[i]=0.f;
        }
    }
public:
    void reset() noexcept {manual_={};momentary_={};offsets_={};}
    void advanceMulti(bool enabled,float x,float y,float px,float py,float amount,float ms,float returnMs,
                      const Assignments& assign,int frames,float sr) noexcept {
        const std::array<float,2> legacy{{x*.02f-1.f,y*.02f-1.f}}, pad{{px*.01f,py*.01f}};
        const float gain=std::clamp(amount*.01f,0.f,1.f);
        for(int axis=0;axis<2;++axis){
            Targets m{},p{};
            if(enabled)for(const auto& a:assign[axis])if(a.target>0&&a.target<10){
                const float depth=std::clamp(a.depth*.01f,-1.f,1.f)*gain;
                m[a.target]+=std::clamp(legacy[axis],-1.f,1.f)*depth;
                p[a.target]+=std::clamp(pad[axis],0.f,1.f)*depth;
            }
            smooth(manual_[axis],m,ms,frames,sr);
            smooth(momentary_[axis],p,pad[axis]<=0.f||!enabled?returnMs:ms,frames,sr);
        }
        for(size_t i=1;i<offsets_.size();++i)
            offsets_[i]=std::clamp(manual_[0][i]+manual_[1][i]+momentary_[0][i]+momentary_[1][i],-1.f,1.f);
    }
    void advance(bool enabled,float x,float y,float amount,float ms,int xt,int yt,int frames,float sr) noexcept {
        Assignments a{};a[0][0]={xt,100};a[1][0]={yt,100};
        advanceMulti(enabled,x,y,0,0,amount,ms,ms,a,frames,sr);
    }
    float apply(int i,float base,float lo,float hi,float depth) const noexcept {
        if(offsets_[i]==0.f)return base;
        return std::clamp(base+depth*offsets_[i],lo,hi);
    }
    float feedback(float base) const noexcept {
        if(offsets_[3]==0.f)return base*.01f;
        const float cap=std::max(base,98.f);
        return std::clamp(base+35.f*offsets_[3],0.f,cap)*.01f;
    }
};
// Permutations match Python itertools.permutations in the parameter declaration.
inline std::array<int,4> routeOrder(int choice) noexcept {
    std::array<int,4> a{{0,1,2,3}};
    for(int i=0;i<std::clamp(choice,0,23);++i)std::next_permutation(a.begin(),a.end());
    return a;
}
// At order changes, ramp the whole FX chain to its dry input, change the
// processing order at zero wet contribution, then ramp up. A single set of
// per-module state is retained; no allocation, lock or duplicate DSP.
class RouteTransition {
    int active_=0,target_=0,steps_=480,level_=480;
public:
    void reset(int order,float sr) noexcept {active_=target_=std::clamp(order,0,23);steps_=std::max(1,int(sr*.012f));level_=steps_;}
    void request(int order) noexcept {target_=std::clamp(order,0,23);}
    int active() const noexcept {return active_;}
    int span(int maxFrames) noexcept {
        if(target_!=active_&&level_==0)active_=target_;
        return target_==active_?maxFrames:std::max(1,std::min(maxFrames,level_));
    }
    float tick() noexcept {
        if(target_!=active_)level_=std::max(0,level_-1);
        else level_=std::min(steps_,level_+1);
        return float(level_)/steps_;
    }
};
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
        if(frames_<sr/20.f)return false;
        const float decay=.4f*frames_/sr;
        heldIn_=std::max(normalized(in_),heldIn_-decay);
        heldOut_=std::max(normalized(out_),heldOut_-decay);
        frames_=0;in_=out_=0;return true;
    }
    float inValue() const noexcept {return heldIn_;}
    float outValue() const noexcept {return heldOut_;}
};
}
