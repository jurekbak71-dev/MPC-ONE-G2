#pragma once
#include "Engine.hpp"
#include <atomic>
#include <cstdio>
#include <string>
namespace jerzy {
struct PadLights {
 using Frame=std::array<unsigned,16>;
 static Frame colors(const Engine& e,unsigned mode,unsigned part,unsigned bank,bool playing){
  Frame a{};
  for(int i=0;i<16;++i){
   const auto& c=e.channel[i<11?i:0];
   bool selected=unsigned(i)==part;
   if(mode==4){
    int step=bank*16+i;
    a[i]=playing&&e.playhead[part]==step?0x007f00:e.sequencer.track[part].pattern[step].on?0x7f0000:0;
   }else if(mode==5)a[i]=unsigned(i)==e.patterns.slot?0x007f00:e.patterns.slots[i][0]?0x38007f:0;
   else if(i<11){
    if(mode==1)a[i]=c.mute?0x7f0000:0x001d00;
    else if(mode==2)a[i]=c.solo?0x7f5500:0x040416;
    else if(mode==3)a[i]=selected?0x007f7f:0x00001e;
    else a[i]=c.mute?0:selected?0x007f00:i<4?0x530e00:i<8?0x003040:0x38005a;
   }
  }
  return a;
 }
 static std::array<unsigned char,12> message(unsigned char product,unsigned char pad,unsigned rgb){
  return {0xf0,0x47,0x7f,product,0x65,0,4,pad,(unsigned char)((rgb>>16)&127),
    (unsigned char)((rgb>>8)&127),(unsigned char)(rgb&127),0xf7};
 }
 std::array<std::atomic<unsigned>,16> pending{};
 std::atomic<bool> closing{false};
 bool enabled=false;
 unsigned client=0,port=0,product=0;
 void update(const Engine& e,unsigned mode,unsigned part,unsigned bank,bool playing){
  if(!enabled)return;
  auto frame=colors(e,mode,part,bank,playing);
  for(unsigned i=0;i<16;i++)pending[i].store(frame[i],std::memory_order_relaxed);
 }
 PadLights(){for(auto& a:pending)a=0;}
 void start(const std::string& folder);
 ~PadLights();
 unsigned long threadId=0;
};
}
