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
 std::array<std::atomic<unsigned char>,11*64*4> data{};
 bool enabled=true,record=false;
 unsigned target=0,lane=0;
 Motion(){for(auto& x:data)x.store(0);}
 void clear(unsigned t,unsigned k){
  if(t>=11||k>=4)return;
  for(unsigned s=0;s<64;++s)data[(t*4+k)*64+s]=0;
 }
 void step(unsigned t,unsigned s,float* values){
  static constexpr float lo[]={-12,25,0,-1},hi[]={12,400,1,1};
  for(unsigned k=0;k<4;++k){
   auto& cell=data[(t*4+k)*64+s];
   if(record&&t==target&&k==lane){
    cell=1+int(std::round(254*std::clamp((values[k]-lo[k])/(hi[k]-lo[k]),0.f,1.f)));
   }else if(enabled){
    int v=cell.load();
    if(v)values[k]=lo[k]+(v-1)*(hi[k]-lo[k])/254;
   }
  }
 }
 void save(std::vector<uint8_t>& out)const{
  out.push_back(1);for(auto& x:data)out.push_back(x.load());
 }
 void load(const uint8_t* src,size_t n){
  if(n==data.size()+1&&*src==1)
   for(size_t i=0;i<data.size();++i)data[i]=src[i+1];
 }
};
}
