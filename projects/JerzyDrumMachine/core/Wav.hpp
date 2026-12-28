#pragma once
#include <algorithm>
#include <cstdio>
#include <memory>
#include <vector>
#include <string>
#include <cstdint>
#include <cstring>
#include <cmath>
namespace jerzy {
struct Wav {
 std::vector<float> data;
 unsigned rate=0;
 bool load(const std::string& path){
  // Keep the shared library independent of C++ stream locale initialization.
  auto close=[](std::FILE* handle){std::fclose(handle);};
  std::unique_ptr<std::FILE,decltype(close)> f(std::fopen(path.c_str(),"rb"),close);
  if(!f||std::fseek(f.get(),0,SEEK_END))return false;
  long size=std::ftell(f.get());
  if(size<44||size>32*1024*1024||std::fseek(f.get(),0,SEEK_SET))return false;
  std::vector<unsigned char> b(static_cast<size_t>(size));
  if(std::fread(b.data(),1,b.size(),f.get())!=b.size())return false;
  auto u16=[&](size_t i){return unsigned(b[i])+(unsigned(b[i+1])<<8);};
  auto u32=[&](size_t i){return u16(i)+(u16(i+2)<<16);};
  auto tag=[&](size_t i,const char* s){return std::memcmp(&b[i],s,4)==0;};
  if(!tag(0,"RIFF")||!tag(8,"WAVE")||u32(4)>b.size()-8)return false;
  size_t end=u32(4)+8,p=0,n=0;
  unsigned fmt=0,ch=0,sr=0,bits=0,stride=0;
  for(size_t i=12;i+8<=end;){
   size_t len=u32(i+4),start=i+8;
   if(len>end-start)return false;
   if(tag(i,"fmt ")&&len>=16){
    fmt=u16(start);ch=u16(start+2);sr=u32(start+4);
    stride=u16(start+12);bits=u16(start+14);
   }else if(tag(i,"data")){p=start;n=len;}
   i=start+len+(len&1);
  }
  if((fmt!=1&&fmt!=3)||(fmt==3&&bits!=32)||(bits!=16&&bits!=24&&bits!=32)||
     !ch||ch>2||sr<8000||sr>384000||stride!=ch*bits/8||!n||n%stride||n/stride>sr*30u)return false;
  std::vector<float> decoded(n/stride);
  for(auto& out:decoded){
   for(unsigned k=0;k<ch;++k,p+=bits/8){
    float x;
    if(fmt==3){auto raw=u32(p);std::memcpy(&x,&raw,4);if(!std::isfinite(x))return false;}
    else {
     unsigned raw=bits==16?u16(p):bits==24?u16(p)+(unsigned(b[p+2])<<16):u32(p);
     double half=double(1u<<(bits-1));
     x=float(raw/half-(raw>=half?2.:0.));
    }
    out+=std::clamp(x,-1.f,1.f)/ch;
   }
  }
  rate=sr;data.swap(decoded);return true;
 }
};
}
