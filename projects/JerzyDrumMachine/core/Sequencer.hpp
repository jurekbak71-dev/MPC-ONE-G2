#pragma once
#include <array>
#include "Groove.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace jerzy {
class Sequencer {
public:
 static constexpr unsigned tracks=11,steps=64;
 struct Step {
  bool on=false;float velocity=.8f,probability=1.f;
  int ratchet=1,offset=0,alternate=0,ramp=0;
 };
 struct Track {
  Groove groove;
  std::array<Step,steps> pattern{};
  unsigned length=16,ticksPerStep=1;
  int rate=1;bool triplet=false,poly=true;
  double span()const{
   return (rate==0?2.:rate==2?.5:1.)*(triplet?2./3.:1.)*std::clamp(ticksPerStep,1u,16u);
  }
 };
 std::array<Track,tracks> track{};
 int swing=0;
private:
 // Time in sixteenth notes. A lane can have overlapping ratchets from adjacent steps.
 struct Repeat {double due=0,spacing=0;unsigned step=0;int left=0;float level=0,delta=0;};
 struct Clock {double origin=0;unsigned step=0,cycle=0;std::array<Repeat,3> repeats{};};
 std::array<Clock,tracks> clocks{};
 double sampleRate=48000,bpm=120,now=0,wake=0,restart=0;
 uint32_t rng=1234567;
 bool running=false;
 float random(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)/16777216.f;}
 static bool allowed(int a,unsigned cycle){
  if(!a)return true;
  unsigned period=a<=2?2:a<=8?3:4;
  unsigned mask=unsigned(a-(period==2?0:period==3?2:8));
  return (mask&(1u<<(cycle%period)))!=0;
 }
 double longest()const{
  double result=0;
  for(auto& t:track)result=std::max(result,t.span()*std::clamp(t.length,1u,steps));
  return result;
 }
 double due(const Track& t,const Clock& c)const{
  auto& s=t.pattern[c.step];
  return c.origin+t.span()*t.groove.feel(c.step,t.span(),s.offset,swing,s.velocity).offset;
 }
public:
 void prepare(double sr){sampleRate=std::clamp(sr,8000.,384000.);stop();}
 double elapsed()const{return now;}
 double duration()const{return longest();}
 void carry(double extra){now=extra;wake=0;}
 void tempo(double bpmIn){if(std::isfinite(bpmIn))bpm=std::clamp(bpmIn,20.,300.);}
 void start(){now=wake=0;restart=longest();clocks={};rng=1234567;running=true;}
 // Continue a project restored during transport from the displayed step.
 void resume(unsigned part,unsigned step){
  start();
  double elapsed=step*track[part].span();
  for(unsigned i=0;i<tracks;i++){
   unsigned ticks=unsigned(elapsed/track[i].span());
   clocks[i].step=ticks%std::max(1u,track[i].length);
   clocks[i].cycle=ticks/std::max(1u,track[i].length);
   clocks[i].origin=ticks*track[i].span()-elapsed;
  }
  restart-=std::fmod(elapsed,restart);
 }
 void stop(){running=false;}
 void sync(unsigned part){if(part<tracks){clocks[part]={};clocks[part].origin=now;wake=now;}}
 void changed(){wake=now;}
 void rewind(){if(running)start();}
 template<class Trigger> void process(Trigger&& trigger){process(trigger,[](unsigned,unsigned){});}
 template<class Trigger,class Advance> void process(Trigger&& trigger,Advance&& advance){
  if(!running)return;
  const double pos=now+1e-8;
  now+=bpm/(15.*sampleRate);
  if(pos<wake)return;
  if(pos>=restart){
   for(unsigned i=0;i<tracks;i++)if(!track[i].poly){clocks[i]={};clocks[i].origin=restart;}
   restart+=longest();
  }
  wake=restart;
  for(unsigned i=0;i<tracks;i++){
   auto& c=clocks[i];auto& t=track[i];
   const unsigned length=std::clamp(t.length,1u,steps);
   if(c.step>=length)c.step=0;
   // A negative offset on the first step is clipped to the start of playback.
   if(pos>=due(t,c)&&(t.poly||c.origin<restart-1e-8)){
    unsigned s=c.step;auto& hit=t.pattern[s];
    advance(i,s);
    if(hit.on&&allowed(hit.alternate,c.cycle)&&random()<std::clamp(hit.probability,0.f,1.f)){
     int n=std::clamp(hit.ratchet,1,4);
     for(auto& r:c.repeats)if(!r.left){
      float slope=n>1?hit.ramp*.01f:0.f;
      auto feel=t.groove.feel(s,t.span(),hit.offset,swing,hit.velocity);
      float vel=float(feel.level);
      double interval=t.span();
      if(t.groove.v[Groove::Style]||t.groove.v[Groove::Grid]){
       unsigned next=(s+1)%length;
       auto& h=t.pattern[next];
       double shift=t.groove.feel(next,t.span(),h.offset,swing,h.velocity).offset;
       interval*=1+shift-feel.offset;
      }
      r={std::max(0.,due(t,c)),interval/n,s,n,vel*(1-std::max(0.f,slope)),vel*slope/std::max(1,n-1)};
      break;
     }
    }
    c.origin+=t.span();
    if(++c.step>=length){c.step=0;++c.cycle;}
   }
   if(t.poly||c.origin<restart-1e-8)wake=std::min(wake,due(t,c));
   for(auto& r:c.repeats)if(r.left){
    if(pos>=r.due){trigger(i,r.step,std::clamp(r.level,0.f,1.f));--r.left;r.level+=r.delta;r.due+=r.spacing;}
    if(r.left)wake=std::min(wake,r.due);
   }
  }
 }
};
}
