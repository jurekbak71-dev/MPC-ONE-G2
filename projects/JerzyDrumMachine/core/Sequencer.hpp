#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace jerzy {
class Sequencer {
public:
 static constexpr unsigned tracks=11, steps=64;
 struct Step { bool on=false; float velocity=0.8f; float probability=1.f; };
 struct Track { std::array<Step,steps> pattern{}; unsigned length=16; unsigned ticksPerStep=1; };
 std::array<Track,tracks> track{};
private:
 double rate=48000, bpm=120, phase=0;
 uint64_t tick=0;
 uint32_t rng=1234567;
 bool running=false, first=false;
 float random() { rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return float(rng>>8)/16777216.f; }
public:
 void prepare(double sr) { rate=std::isfinite(sr)?std::clamp(sr,8000.,384000.):48000.; stop(); }
 void tempo(double value) { if(std::isfinite(value)) bpm=std::clamp(value,20.,300.); }
 void start() { tick=0; phase=0; rng=1234567; running=true; first=true; }
 void stop() { running=false; first=false; }
 template<class Trigger> void process(Trigger&& trigger) {
  process(trigger,[](unsigned,unsigned){});
 }
 template<class Trigger,class Advance> void process(Trigger&& trigger,Advance&& advance) {
  if(!running) return;
  if(!first) { phase+=bpm*4/(60*rate); if(phase<1) return; phase-=1; }
  first=false;
  for(unsigned i=0;i<tracks;++i) {
   auto& t=track[i];
   unsigned div=std::clamp(t.ticksPerStep,1u,16u);
   if(tick%div) continue;
   unsigned s=(tick/div)%std::clamp(t.length,1u,steps);
   advance(i,s);
   const auto& e=t.pattern[s];
   if(e.on && random()<std::clamp(e.probability,0.f,1.f))
    trigger(i,s,std::clamp(e.velocity,0.f,1.f));
  }
  ++tick;
 }
};
}
