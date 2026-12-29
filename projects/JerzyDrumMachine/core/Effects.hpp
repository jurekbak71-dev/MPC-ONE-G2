#pragma once
#include <vector>
#include "Bus.hpp"
#include <cmath>
#include <algorithm>
namespace jerzy {
struct Effects {
 float delay=0,time=.25f,feedback=.35f,reverb=0,room=.55f,drive=0;
 bool used=false;
 float sync=0,division=5;
 double bpm=120;
 inline static constexpr const char* labels[]={"1/32","1/16T","1/16","1/16D","1/8T","1/8","1/8D","1/4T","1/4","1/4D","1/2T","1/2"};
 inline static constexpr double beats[]={.125,1./6,.25,.375,1./3,.5,.75,2./3,1.,1.5,4./3,2.};
 unsigned tap=0,oldTap=0,fade=0;
 void tempo(double speed){if(std::isfinite(speed)&&speed>0)bpm=std::clamp(speed,20.,300.);}
 unsigned samples()const{
  double sec=sync?60.*beats[std::clamp(int(division),0,11)]/bpm:double(time);
  return std::clamp(unsigned(sec*rate+.5),1u,6*rate);
 }
 float delayKind=0,space=0,filterKind=0,cut=8000,res=.15f;
 StereoFilter filter;
 float damping[4]{},darkL=0,darkR=0,flutter=0,dispersion=0;
 struct Ring{
  std::vector<float> buf;
  unsigned pos=0,valid=0;
  void init(unsigned n){buf.assign(n,0);pos=valid=0;}
  float read(unsigned n)const{return n>valid?0:buf[(pos+buf.size()-n)%buf.size()];}
  void write(float x){buf[pos]=flushTail(x);if(++pos==buf.size())pos=0;if(valid<buf.size())++valid;}
 } dl,dr,tails[4];
 unsigned rate=0;
 void prepare(unsigned sr){
  reset();rate=sr;dl.init(6*sr+1);dr.init(6*sr+1);
  const double times[]={.0297,.0371,.0411,.0437};
  for(int i=0;i<4;i++)tails[i].init(unsigned(sr*times[i]*2.1));
 }
 void reset(){used=false;tap=oldTap=fade=0;filter=StereoFilter();for(auto& x:damping)x=0;darkL=darkR=flutter=dispersion=0;dl.valid=dr.valid=0;for(auto& t:tails)t.valid=0;}
 void process(float& l,float& r){
  if(!rate)return;
  filter.process(l,r,int(filterKind),cut,res,rate);
  if(drive>0){
   auto saturate=[&](float x){
    // Soft clip with level compensation, blended with the dry signal.
    return x+drive*(.44f*std::tanh(x*(2+10*drive))-x);
   };
   l=saturate(l);r=saturate(r);
  }
  if(delay>0){
   unsigned n=samples();
   if(n!=tap&&!fade){oldTap=tap;tap=n;if(oldTap)fade=rate/200;}
   n=tap;
   int kind=int(delayKind);
   if(kind==3){
    flutter+=4.4f/rate;if(flutter>6.283185f)flutter-=6.283185f;
    n=std::clamp(unsigned(n*(1+.004f*std::sin(flutter))),1u,6*rate);
   }
   float a=dl.read(n),b=dr.read(kind==1?std::max(1u,n*3/4):n);
   if(fade){
    float blend=float(fade--)/(rate/200);
    a+=blend*(dl.read(oldTap)-a);
    b+=blend*(dr.read(kind==1?std::max(1u,oldTap*3/4):oldTap)-b);
   }
   if(kind>=2){
    float mix=kind==2?.21f:.42f;
    darkL+=mix*(a-darkL);darkR+=mix*(b-darkR);
    darkL=flushTail(darkL);darkR=flushTail(darkR);
    a=std::tanh(darkL*1.6f)/1.6f;b=std::tanh(darkR*1.6f)/1.6f;
   }
   if(kind==0)a=b=.5f*(a+b);
   dl.write(l+(kind==1?b:a)*feedback);dr.write(r+(kind==1?a:b)*feedback);
   l+=a*delay;r+=b*delay;
  }else tap=fade=dl.valid=dr.valid=0;
  if(reverb>0){
   static constexpr float sec[][4]={{.0297f,.0371f,.0411f,.0437f},{.057f,.069f,.079f,.088f},
    {.0137f,.0179f,.0241f,.0283f},{.018f,.035f,.052f,.071f}};
   const int id=std::clamp(int(space),0,3);
   const float damp[]={.55f,.29f,.92f,.65f},gain[]={.28f,.49f,.43f,.36f};
   float x[4],sum=0;
   for(int i=0;i<4;i++){
    float y=tails[i].read(unsigned(sec[id][i]*rate));
    damping[i]+=damp[id]*(y-damping[i]);damping[i]=flushTail(damping[i]);x[i]=damping[i];sum+=x[i];
   }
   float input=.5f*(l+r);
   if(id==3){float v=dispersion-.72f*input;dispersion=flushTail(input+.72f*v);input=v;}
   for(int i=0;i<4;i++){
    float feed=id==3?(i?0:input):id==2?(i%2?-input:input):i%2?r:l;
    float back=id==3?x[(i+3)%4]:.5f*sum-x[i];
    tails[i].write(.28f*feed+(gain[id]+(.97f-gain[id])*room)*back);
   }
   l+=reverb*(x[0]+x[2]);r+=reverb*(x[1]+x[3]);
  }else for(auto& t:tails)t.valid=0;
 }
};
}
