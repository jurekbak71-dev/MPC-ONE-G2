#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
namespace jerzy {
class Voice {
 double rate=48000, phase=0, env=0, decay=0.2, hz=60;
 uint32_t rng=1234567;
 int kind=0,model=0;double age=0,prev=0;
 double character=0,phase2=0;
public:
 void prepare(double sr) { rate=std::max(8000.0,sr); env=0; phase=0; }
 void trigger(int type, double velocity, double frequency, double seconds,double color=0,int variant=0) {
  character=std::isfinite(color)?std::clamp(color,-1.,1.):0.;
  phase2=0;model=variant;age=0;prev=0;
  kind=type; env=std::clamp(velocity,0.0,1.0); hz=std::clamp(frequency,20.0,rate*(type==0?.16:.45));
  decay=std::exp(-1.0/(rate*std::clamp(seconds,0.005,10.0))); phase=0;
 }
 float process() {
  if(env<1e-6) return 0;
  rng^=rng<<13; rng^=rng>>17; rng^=rng<<5;
  double noise=double(rng)/4294967295.0*2-1;
  double f=hz*(kind==0?1+(model==1?.8:model==2?4.:2.)*env:1);
  phase=std::fmod(phase+6.283185307179586*f/rate,6.283185307179586);
  double tone=std::sin(phase);
  double x=kind==0?tone:kind==1?0.35*tone+0.65*noise:kind==2?tone:0.8*noise+0.2*tone;

  if(kind==1&&character!=0){
   const double mix=.65+character*(character>0?.35:.65);
   x=(1-mix)*tone+mix*noise;
  }
  if(kind==2&&character!=0){
   phase2=std::fmod(phase2+6.283185307179586*f*(1+.06*character)/rate,6.283185307179586);
   x=.5*(tone+std::sin(phase2));
  }
  if(model){
   double bright=noise-prev;prev=noise;
   if(kind==0)x=model==1?.8*tone+.2*std::sin(phase*2):.7*tone+.3*bright*std::exp(-140*age);
   if(kind==1)x=model==1?.6*x+.4*std::sin(phase*2):.55*x+.4*bright;
   if(kind==2)x=model==1?.65*x+.35*std::sin(phase*2):.55*x+.45*std::sin(phase*3)*env;
   if(kind==3)x=model==1?.55*bright+.2*tone:.6*noise+.4*(tone>0?1:-1);
  }
  if(kind==0&&character>0)x+=character*(.76*std::tanh(x*(2+12*character))-x);
  age+=1/rate;
  float out=float(x*env); env*=decay; return out;
 }
};
}
