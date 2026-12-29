#pragma once
#include <cmath>
#include <algorithm>
namespace jerzy {
// Stop silent feedback tails before they reach subnormal float values.
template<class T> inline T flushTail(T x){return std::abs(x)<T(1e-24)?T(0):x;}
struct StereoFilter {
 struct State {double a=0,b=0;};
 State state[2]{};
 double g=0,k=0;float freq=-1,res=-1;
 void process(float& l,float& r,int type,float hz,float q,unsigned sr){
  if(!type){state[0]=state[1]={};return;}
  if(freq!=hz||q!=res){
   freq=hz;res=q;g=std::tan(3.14159265*std::clamp(double(hz)/sr,.0001,.44));k=1.6-1.42*q;
  }
  auto tick=[&](State& s,float x){
   double band=(s.a+g*(x-s.b))/(1+g*(g+k)),low=s.b+g*band;
   s.a=flushTail(2*band-s.a);s.b=flushTail(2*low-s.b);
   return float(type==1?low:type==2?x-k*band-low:band);
  };
  l=tick(state[0],l);r=tick(state[1],r);
 }
};
struct Bus {
 float dj=0,threshold=0,ratio=4,attack=10,release=120,low=0,mid=0,high=0;
 StereoFilter filter;
 float bass[2]{},treble[2]{},env=0,ga=1,gb=1,gc=1,la=0,ha=0,atk=0,rel=0,limit=1,hz=0;
 unsigned rate=48000,frames=0;
 void prepare(unsigned sr){
  rate=sr;filter=StereoFilter();frames=0;env=0;bass[0]=bass[1]=treble[0]=treble[1]=0;
  la=1-std::exp(-6.283185f*200/sr);ha=1-std::exp(-6.283185f*3500/sr);
 }
 void process(float& l,float& r){
  if(!(frames++%32)){
   ga=std::exp2(low/6.0206f);gb=std::exp2(mid/6.0206f);gc=std::exp2(high/6.0206f);
   atk=1-std::exp(-1000.f/(rate*attack));rel=1-std::exp(-1000.f/(rate*release));
   limit=std::exp2(threshold/6.0206f);hz=std::exp2((dj<0?14.25f:4.32f)+9.5f*dj);
  }
  filter.process(l,r,dj<-.001?1:dj>.001?2:0,hz,.2f,rate);
  auto eq=[&](int i,float x){
   bass[i]+=la*(x-bass[i]);treble[i]+=ha*(x-treble[i]);
   bass[i]=flushTail(bass[i]);treble[i]=flushTail(treble[i]);
   return x*gb+(ga-gb)*bass[i]+(gc-gb)*(x-treble[i]);
  };
  l=eq(0,l);r=eq(1,r);
  float peak=std::max(std::abs(l),std::abs(r));env+=(peak-env)*(peak>env?atk:rel);
  env=flushTail(env);
  if(threshold<0&&env>limit&&ratio>1){
   float gain=std::pow(limit/env,1.f-1.f/ratio);l*=gain;r*=gain;
  }
 }
};
}
