#pragma once
#include "Sequencer.hpp"
#include "Motion.hpp"
#include <cstdio>
#include <string>
namespace jerzy {
struct Patterns {
 // Compact, endian-independent program image. Slot 16 holds the live editor.
 static constexpr size_t legacySize=2+11*(4+64*11),v2Size=legacySize+11*64*(Motion::count-4),size=v2Size+11*Groove::Count;
 using Image=std::array<uint8_t,size>;
 std::vector<Image> slots=std::vector<Image>(17);
 unsigned slot=0;
 int undoTarget=-1;
 Image beforeClear{},afterClear{};
 bool clearOrUndo(Sequencer& seq,Motion& motion,unsigned part){
  auto current=capture(seq,motion);
  if(undoTarget==int(part)&&current==afterClear){
   undoTarget=-1;
   return apply(beforeClear,seq,motion);
  }
  beforeClear=current;
  clear(seq,motion,part);
  afterClear=capture(seq,motion);
  undoTarget=int(part);
  return false;
 }
 static Image capture(const Sequencer& seq,const Motion& motion){
  Image out{};size_t p=0;out[p++]=1;out[p++]=seq.swing;
  for(unsigned t=0;t<11;t++){
   const auto& tr=seq.track[t];
   out[p++]=tr.length;out[p++]=tr.rate;out[p++]=tr.triplet;out[p++]=tr.poly;
   for(unsigned s=0;s<64;s++){
    const auto& h=tr.pattern[s];
    out[p++]=h.on;out[p++]=std::lround(100*h.velocity);out[p++]=std::lround(100*h.probability);
    out[p++]=h.ratchet;out[p++]=50+h.offset;out[p++]=h.alternate;out[p++]=100+h.ramp;
    for(unsigned k=0;k<4;k++)out[p++]=motion.data[(t*Motion::count+k)*64+s].load();
   }
  }
  for(unsigned t=0;t<11;t++)for(unsigned i=256;i<Motion::stride;i++)
   out[p++]=motion.data[t*Motion::stride+i].load();
  for(auto& row:seq.track)for(int value:row.groove.v)out[p++]=value;
  return out;
 }
 static bool apply(const Image& in,Sequencer& seq,Motion& motion){
  if(in[0]!=1)return false;
  size_t p=1;seq.swing=std::min(49,int(in[p++]));
  for(unsigned t=0;t<11;t++){
   auto& tr=seq.track[t];tr={};
   tr.length=std::clamp(int(in[p++]),1,64);tr.rate=std::min(2,int(in[p++]));
   tr.triplet=in[p++]!=0;tr.poly=in[p++]!=0;
   for(unsigned s=0;s<64;s++){
    auto& h=tr.pattern[s];
    h.on=in[p++]!=0;h.velocity=std::min(100,int(in[p++]))/100.f;h.probability=std::min(100,int(in[p++]))/100.f;
    h.ratchet=std::clamp(int(in[p++]),1,4);h.offset=std::min(99,int(in[p++]))-50;
    h.alternate=std::min(22,int(in[p++]));h.ramp=std::min(200,int(in[p++]))-100;
    for(unsigned k=0;k<4;k++)motion.data[(t*Motion::count+k)*64+s]=in[p++];
   }
  }
  for(unsigned t=0;t<11;t++)for(unsigned i=256;i<Motion::stride;i++)
   motion.data[t*Motion::stride+i]=in[p++];
  for(auto& row:seq.track)for(int i=0;i<Groove::Count;i++)row.groove.v[i]=std::min(int(in[p++]),Groove::limit[i]);
  seq.rewind();return true;
 }
 void save(const Sequencer& seq,const Motion& motion){slots[slot]=capture(seq,motion);}
 void recall(Sequencer& seq,Motion& motion){
  undoTarget=-1;
  if(!apply(slots[slot],seq,motion)){seq.track={};seq.swing=0;for(auto& x:motion.data)x=0;seq.rewind();}
 }
 static void clear(Sequencer& seq,Motion& motion,unsigned part){
  for(unsigned t=0;t<11;t++)if(t==part||part==11){
   for(auto& h:seq.track[t].pattern)h={};
   for(unsigned k=0;k<(part==11?Motion::count:Motion::master);k++)motion.clear(t,k);
   seq.sync(t);
  }
 }
 bool writeFile(const std::string& path)const{
  std::string tmp=path+".tmp";
  auto* f=std::fopen(tmp.c_str(),"wb");if(!f)return false;
  bool ok=std::fwrite("JDP3",1,4,f)==4&&std::fputc(int(slot),f)!=EOF;
  for(unsigned i=0;i<16;i++)ok=ok&&std::fwrite(slots[i].data(),1,size,f)==size;
  if(std::fclose(f)||!ok||std::rename(tmp.c_str(),path.c_str())){std::remove(tmp.c_str());return false;}
  return true;
 }
 static void upgrade(Image& image){
  size_t n=v2Size;Groove defaults;
  for(unsigned t=0;t<11;t++)for(int x:defaults.v)image[n++]=x;
 }
 bool readFile(const std::string& path){
  auto* f=std::fopen(path.c_str(),"rb");if(!f)return false;
  char header[5]={};bool ok=std::fread(header,1,4,f)==4&&(std::string(header)=="JDP1"||std::string(header)=="JDP2"||std::string(header)=="JDP3");
  size_t bytes=header[3]=='1'?legacySize:header[3]=='2'?v2Size:size;
  int n=std::fgetc(f);Patterns copy;
  for(unsigned i=0;i<16;i++)ok=ok&&std::fread(copy.slots[i].data(),1,bytes,f)==bytes;
  if(bytes<size)for(auto& image:copy.slots)upgrade(image);
  std::fclose(f);if(!ok||n<0||n>15)return false;
  copy.slot=n;*this=copy;return true;
 }
};
}
