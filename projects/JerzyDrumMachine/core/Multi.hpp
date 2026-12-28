#pragma once
#include "Wav.hpp"
#include <array>
namespace jerzy {
struct Multi {
 // Parameters shared by the standalone panel and MPC automation.
 float mode=0,note=64,index=.4f,ratio=4,noise=0,mod=.3f,eg=0,attack=0,release=.3f;
 float algo=0,color=.5f,peak=.25f,morph=.5f;
 Wav user;
 float shape=0,detune=.08f,balance=.5f,filter=0,cutoff=.6f,keytrack=0,resonance=.25f;
 float pitchEG=0,cutEG=0,lfo=0,speed=2,pitchLFO=0,cutLFO=0,envTime=.2f,envShape=0;
 struct Filter {
  double s1=0,s2=0;
  double tick(double x,double g,double k,int type){
   double band=(s1+g*(x-s2))/(1+g*(g+k)),low=s2+g*band;
   s1=2*band-s1;s2=2*low-s2;
   return type==0?low:type==1?band:x-k*band-low;
  }
 };
 struct Note {
  double phase=0,modPhase=0,delta=0,md=0,level=0,velocity=0,fall=0,rise=0;
  double g=0,k=1,held=0;
  unsigned gate=0,period=1,wait=0;
  int key=-1,mode=0,algo=0,eg=0;
  bool releasing=false;
  Filter a,b;
  double second=0,cycle=0,random=0,previous=0,elapsed=0,inc=0,inc2=0,coeff=0;
  unsigned control=0;
 };
 std::array<Note,4> voices{};
 unsigned next=0;
 uint32_t rng=32179;
 double sr=48000;
 void reset(){voices={};next=0;}
 void off(int key){for(auto& v:voices)if(v.key==key)v.releasing=true;}
 void hit(double velocity,double pitch,double duration,int key=-1){
  auto& v=voices[next++%voices.size()];v=Note{};
  v.key=key;v.velocity=velocity;v.mode=int(std::round(mode));v.algo=int(std::round(algo));v.eg=int(std::round(eg));
  v.delta=std::min(.45,440.*std::exp2(((key<0?note:key)-69)/12.)*pitch/sr);
  int r=int(std::round(ratio));
  v.md=std::min(.48,v.delta*(r<3?(r+1)*.25:r-2));
  v.g=std::tan(3.14159265*std::clamp(35.*std::exp2(9*color)*pitch/sr,.0001,.44));
  v.k=2.-1.88*peak;v.period=1+unsigned(100*(1-color)*(1-color));
  v.rise=1./std::max(1.,sr*attack);v.fall=std::exp(-1./(sr*std::max(.002,release*duration)));
  v.gate=unsigned(.12*sr);
 }
 static double oscillator(int wave,double p,double dt){
  if(wave==2)return 1-4*std::abs(p-.5);
  auto edge=[dt](double t){
   if(t<dt){double x=t/dt;return 2*x-x*x-1;}
   if(t>1-dt){double x=(t-1)/dt;return x*x+2*x+1;}
   return 0.;
  };
  if(wave==0)return 2*p-1-edge(p);
  return (p<.5?1.:-1.)+edge(p)-edge(p<.5?p+.5:p-.5);
 }
 double dual(Note& v,double white){
  if(!v.control){
   double t=v.cycle;
   double triangle=1-4*std::abs(t-.5);
   double modulator=triangle;
   switch(int(lfo)){
    case 1:modulator=2*t-1;break;
    case 2:modulator=t<.5?1:-1;break;
    case 3:modulator=std::clamp(2*triangle,-1.,1.);break;
    case 4:modulator=2*std::pow((triangle+1)*.5,4)-1;break;
    case 5:modulator=v.random;break;
    case 6:modulator=v.previous+(v.random-v.previous)*t;break;
   }
   v.cycle+=16*speed/sr;
   if(v.cycle>=1){v.cycle-=1;v.previous=v.random;v.random=white;}
   double tEnv=v.elapsed/std::max(.002f,envTime);
   double rise=envShape==0?0:envShape==1?.1:.5;
   double egValue=tEnv<rise?tEnv/rise:std::exp(rise-tEnv);
   v.elapsed+=16/sr;
   v.inc=std::min(.45,v.delta*std::exp2(2*pitchEG*egValue+pitchLFO*modulator));
   v.inc2=std::min(.45,v.inc*std::exp2(detune/12.));
   double hz=30*std::exp2(9*cutoff+5*(cutEG*egValue+cutLFO*modulator))*
             std::pow(v.delta*sr/440.,keytrack);
   v.coeff=std::tan(3.14159265*std::clamp(hz/sr,.0001,.44));
  }
  v.control=(v.control+1)%16;
  static constexpr int pairs[][2]={{0,0},{1,1},{2,2},{0,1},{0,2},{1,2},{0,1},{0,2},{1,2}};
  int id=std::clamp(int(shape)-1,0,8);
  double a=oscillator(pairs[id][0],v.phase,v.inc);
  double b=oscillator(pairs[id][1],v.second,v.inc2);
  v.phase+=v.inc;v.phase-=std::floor(v.phase);
  v.second+=v.inc2;v.second-=std::floor(v.second);
  return std::tanh(v.b.tick(a*(1-balance)+(id>=6?a*b:b)*balance,v.coeff,2.-1.9*resonance,int(filter)));
 }
 float process(){
  double sum=0;
  for(auto& v:voices){
   if(v.velocity==0)continue;
   if(!v.releasing){
    v.level=v.eg==2?1.:std::min(1.,v.level+v.rise);
    if((v.eg==0&&v.level>=1)||(v.eg!=0&&v.key<0&&v.gate&&!--v.gate))v.releasing=true;
   }else{
    v.level*=v.eg==2?0.:v.fall;
    if(v.level<1e-6){v.velocity=0;continue;}
   }
   rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
   double white=double(rng)/2147483648.-1;
   constexpr double tau=6.283185307179586;
   double sample=0;
   if(v.mode==0){
    double amount=std::clamp(index+mod*v.level,0.,1.);
    sample=std::sin(tau*v.phase+8*amount*std::sin(tau*v.modPhase)+noise*white*3);
   }else if(v.mode==1){
    if(v.algo==6){
     if(!v.wait){v.held=white;v.wait=v.period;}
     --v.wait;sample=v.held;
    }else{
     sample=v.a.tick(white,v.g,v.k,v.algo/2);
     if(v.algo%2)sample=v.b.tick(sample,v.g,v.k,v.algo/2);
     sample=std::tanh(sample);
    }
   }else if(shape>=1){
    sum+=dual(v,white)*v.level*v.velocity;
    continue;
   }else{
    double x=v.phase*user.data.size();
    size_t i=size_t(x);
    double wave=user.data.empty()?1.-4.*std::abs(v.phase-.5):
       user.data[i]+(user.data[(i+1)%user.data.size()]-user.data[i])*(x-i);
    sample=wave*(1-morph)+std::sin(tau*v.phase)*morph;
   }
   sum+=sample*v.level*v.velocity;
   v.phase+=v.delta;v.phase-=std::floor(v.phase);
   v.modPhase+=v.md;v.modPhase-=std::floor(v.modPhase);
  }
  return float(sum);
 }
};
}
