#pragma once
#include <atomic>
#include <cstdint>
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
namespace jerzy {
struct Motion {
 // Zero is unset. 1..255 encodes a normalized knob position.
 struct Spec {const char* name;float lo,hi;bool discrete;};
 inline static constexpr Spec specs[]={
  {"Tune",-12,12,0},
  {"Decay",25,400,0},
  {"Gain",0,1,0},
  {"Pan",-1,1,0},
  {"Character",-1,1,0},
  {"SP Attack",0,1,0},
  {"Tone",-1,1,0},
  {"Punch",0,1,0},
  {"Send",0,1,0},
  {"Model",0,2,1},
  {"Drive",0,1,0},
  {"Cut Hz",30,18000,0},
  {"Resonance",0,1,0},
  {"Filter",0,3,1},
  {"Delay",0,1,0},
  {"Dly Time",.01,1,0},
  {"Feedback",0,.92,0},
  {"Sync",0,1,1},
  {"Division",0,11,1},
  {"Dly Type",0,3,1},
  {"Reverb",0,1,0},
  {"Room",0,1,0},
  {"Rev Type",0,3,1},
  {"M Note",0,127,1},
  {"M Index",0,1,0},
  {"M Ratio",0,18,1},
  {"M Noise",0,1,0},
  {"M IndexEG",-1,1,0},
  {"M Attack",0,1,0},
  {"M Release",.002,3,0},
  {"M Color",0,1,0},
  {"M Peak",0,1,0},
  {"M Morph",0,1,0},
  {"M Detune",-24,24,0},
  {"M Balance",0,1,0},
  {"M Cut",0,1,0},
  {"M Res",0,1,0},
  {"M Track",0,1,0},
  {"M PitchEG",-1,1,0},
  {"M CutEG",-1,1,0},
  {"M LFO Hz",.05,30,0},
  {"M PitchLF",-1,1,0},
  {"M CutLFO",-1,1,0},
  {"M EG Time",.002,3,0},
  {"DJ Filter",-1,1,0},
  {"Comp dB",-48,0,0},
  {"Comp Ratio",1,16,0},
  {"Comp Atk",1,80,0},
  {"Comp Rel",20,800,0},
  {"Low dB",-12,12,0},
  {"Mid dB",-12,12,0},
  {"High dB",-12,12,0},
 };
 static constexpr unsigned count=sizeof(specs)/sizeof(Spec),stride=count*64,multi=23,master=44;
 std::vector<std::atomic<unsigned char>> data=std::vector<std::atomic<unsigned char>>(11*stride);
 bool enabled=true,record=false,stepRec=false,liveValue=false;
 unsigned target=0,lane=0;
 bool touchOnly=false;
 std::array<bool,count> touched{};
 std::array<float,count> values{};
 float live=0;
 Motion(){for(auto& x:data)x.store(0);}
 // The master bus follows BD. Multi-only lanes belong to part 10.
 static unsigned owner(unsigned t,unsigned k){return k>=master?0:t;}
 static bool valid(unsigned t,unsigned k){
  if(k==4)return t<4;
  if(k==5)return t==8||t==9;
  return k<multi||k>=master||t==10;
 }
 static float low(unsigned t,unsigned k){return !t&&k==4?0:specs[k].lo;}
 static float norm(unsigned t,unsigned k,float v){
  float a=low(t,k);return std::clamp((v-a)/(specs[k].hi-a),0.f,1.f);
 }
 static float scale(unsigned t,unsigned k,float n){
  float a=low(t,k),v=a+n*(specs[k].hi-a);return specs[k].discrete?std::round(v):v;
 }
 static unsigned index(unsigned t,unsigned k,unsigned s){return owner(t,k)*stride+k*64+s;}
 unsigned get(unsigned t,unsigned k,unsigned s)const{return data[index(t,k,s)].load();}
 void write(unsigned t,unsigned k,unsigned s,float n){
  if(valid(t,k))data[index(t,k,s)]=1+std::lround(254*std::clamp(n,0.f,1.f));
 }
 void clear(unsigned t,unsigned k){
  if(t>=11||k>=count)return;
  for(unsigned s=0;s<64;++s)data[index(t,k,s)]=0;
 }
 void erase(unsigned t,int step){
  for(unsigned k=0;k<master;k++){
   if(step<0)clear(t,k);else data[index(t,k,step)]=0;
  }
 }
 unsigned next(unsigned t,unsigned s)const{
  for(unsigned j=1;j<count;j++){unsigned k=(lane+j)%count;if(get(t,k,s))return k;}
  return lane;
 }
 void save(std::vector<uint8_t>& out)const{
  out.push_back(2);for(auto& x:data)out.push_back(x.load());
 }
 void load(const uint8_t* src,size_t n){
  if(n==data.size()+1&&*src==2){
   for(size_t i=0;i<data.size();++i)data[i]=src[i+1];
  }else if(n==11*256+1&&*src==1){
   for(auto& x:data)x=0;
   for(unsigned t=0;t<11;t++)for(unsigned j=0;j<256;j++)data[t*stride+j]=src[1+t*256+j];
  }
 }
};
}
