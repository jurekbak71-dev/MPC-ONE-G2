#pragma once
#include <array>
#include <cmath>
#include <algorithm>
namespace jb {
// Six damped vibration modes, excited by the actual recorded string signal.
// The low-gain parallel response models additional resonance, not a second pluck.
struct ModalString {
    struct Mode { float x=0,y=0,c=1,s=0,drive=0,weight=0; };
    std::array<Mode,6> modes{};
    static constexpr float pi=3.14159265358979323846f;
    void tune(float hz,float sr,float pos,float pickup,float sustain,float velocity,bool muted) {
        pos=.11f+.27f*std::clamp(pos,0.f,1.f);
        pickup=.075f+.19f*std::clamp(pickup,0.f,1.f);
        for(int i=0;i<6;++i) {
            float n=float(i+1),f=hz*n*std::sqrt(1.f+.00012f*n*n);
            auto& m=modes[i];
            if(f>=sr*.43f){m.c=m.s=m.drive=m.weight=0;continue;}
            float life=(muted?.065f:.20f+.42f*sustain)/(1.f+.17f*n);
            float r=std::exp(-1.f/(sr*life)),a=2*pi*f/sr;
            m.c=r*std::cos(a);m.s=r*std::sin(a);m.drive=(1-r)*2;
            m.weight=std::sin(pi*n*pos)*std::sin(pi*n*pickup)*(1.f+.35f*velocity*n)/(n*n);
        }
    }
    float process(float excitation) {
        float sum=0;
        for(auto& m:modes){float x=m.c*m.x-m.s*m.y+m.drive*excitation;
            m.y=m.s*m.x+m.c*m.y;m.x=x;sum+=m.weight*x;}
        return sum;
    }
};
}
