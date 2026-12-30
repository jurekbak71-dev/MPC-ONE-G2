#pragma once
#include "Engine.hpp"
#include <atomic>
#include <chrono>
#include "PadMap.hpp"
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
   if(e.motion.stepRec){
    int step=bank*16+i;
    auto clock=Motion::owner(part,e.motion.lane);
    a[i]=playing&&e.playhead[clock]==step?0x007f00:e.motion.get(part,e.motion.lane,step)?0x7f0000:0;
   }else if(mode==4){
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
 enum State {Off,Waiting,Searching,Raw,Seq,Missing,Error};
 inline static constexpr const char* names[]={"OFF","WAIT","FIND","RAW","SEQ","NO PORT","ERROR"};
 std::atomic<bool> closing{false},wanted{false},touched{false};
 std::atomic<unsigned> seen{0},state{Off};
 inline static std::atomic<PadLights*> owner{nullptr};
 static unsigned clockMs(){return unsigned(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());}
 bool visible(unsigned now)const{return standalone||unsigned(now-seen.load())<1200;}
 void shown(){seen=clockMs();if(wanted)owner=this;}
 std::atomic<unsigned> held{0};
 void touch(int pad,bool down){
  touched=true;
  if(pad<0||pad>=16)return;
  if(down)held.fetch_or(1u<<pad);else held.fetch_and(~(1u<<pad));
 }
 Frame control{};
 bool standalone=false,manual=false;
 bool enabled=false;
 unsigned client=0,port=0,product=0;
 void update(const Engine& e,unsigned mode,unsigned part,unsigned bank,bool playing,bool on,int next){
  if(!enabled)return;
  if(!on){wanted=false;return;}
  auto frame=mode==6?control:colors(e,mode,part,bank,playing);
  if(mode==0){
   auto mask=held.load();
   for(int i=0;i<16;i++)if(mask&(1u<<i))frame[i]=0x606060;
  }
  if(next>=0&&next<16){frame.fill(0);for(int i=0;i<next;i++)frame[i]=0x001820;frame[next]=0x7f5500;}
  for(unsigned i=0;i<16;i++)pending[i].store(frame[i],std::memory_order_relaxed);
  wanted=true;if(standalone)owner=this;
 }
 PadLights(){for(auto& a:pending)a=0;}
 void start(const std::string& folder,bool app=false);
 ~PadLights();
 unsigned long threadId=0;
};
}
