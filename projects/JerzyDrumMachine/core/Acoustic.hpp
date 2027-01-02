#pragma once
#include "Wav.hpp"
#include <array>
namespace jerzy {
struct Acoustic {
 struct Hit {
  double pos=0,step=0;
  float level=0,lp=0,bright=0,decay=1;
 };
 struct Part {Wav wav;Hit hits[4]{};unsigned next=0;};
 std::array<Part,8> parts{};
 bool enabled=false,ready=false;
 void reset(){for(auto& p:parts){p.next=0;for(auto& h:p.hits)h={};}}
 void load(const std::string& folder){
  reset();ready=true;
  for(unsigned i=0;i<8;i++)if(!parts[i].wav.load(folder+"/Acoustic/"+std::to_string(i)+".wav"))ready=false;
 }
 void trigger(unsigned i,double sr,double pitch,double length,float velocity,int model,float character){
  if(i==4)for(auto& h:parts[5].hits)h.decay=float(std::exp(-1./(.008*sr)));
  auto& p=parts[i];auto& h=p.hits[p.next%4];h={};
  constexpr double shift[]={1.,.992,1.005,.997,1.009,.995,1.003};
  h.step=p.wav.rate/sr*pitch*shift[p.next++%7]*(.986+.017*velocity);
  float tone=std::clamp(.17f+.66f*velocity+(model==1?-.14f:model==2?.12f:0.f)+(i==1?.18f*character:0.f),.08f,.99f);
  h.bright=float(1-std::pow(1-tone,44100./sr));
  h.level=velocity*(.75f+.25f*velocity);
  h.decay=float(std::exp(-1./(sr*length*(i==0?.33:i==1?.39:i==4?.11:i==7?1.9:.74))));
 }
 float process(unsigned i){
  auto& p=parts[i];auto& a=p.wav.data;float sum=0;
  for(auto& h:p.hits){
   if(h.level<.00002f)continue;
   size_t n=size_t(h.pos);
   if(n+1>=a.size()){h.level=0;continue;}
   float x=a[n]+float(h.pos-n)*(a[n+1]-a[n]);
   h.lp+=h.bright*(x-h.lp);sum+=h.lp*h.level;
   h.pos+=h.step;h.level*=h.decay;
  }
  return sum;
 }
};
}
