#pragma once
#include "Voice.hpp"
#include "Sequencer.hpp"
#include <array>
#include <cstddef>
namespace jerzy {
class Engine {
public:
 struct Channel { float gain=.65f, pan=0; bool mute=false, solo=false; float tune=0, decayPercent=100, character=0; };
 struct Frame { float left=0,right=0; };
 inline static constexpr std::array<unsigned,9> synthParts{0,1,2,3,4,5,6,7,10};
 Sequencer sequencer;
 std::array<Channel,11> channel{};
private:
 struct Sample { const float* data=nullptr; size_t count=0; double rate=48000,pos=0; float velocity=0; bool playing=false; };
 std::array<Sample,2> samples{};
 std::array<Voice,11> voices{};
 double rate=48000;
 static constexpr std::array<int,11> kinds{0,1,2,2,3,3,1,1,0,0,2};
 static constexpr std::array<double,11> freq{55,180,100,170,7000,6000,900,450,100,100,330};
 static constexpr std::array<double,11> decay{.15,.09,.13,.1,.025,.22,.025,.06,.1,.1,.3};
 static float bounded(float v,float lo,float hi) {return std::isfinite(v)?std::clamp(v,lo,hi):0.f;}
public:
 void prepare(double sr) {
  rate=std::isfinite(sr)?std::clamp(sr,8000.,384000.):48000.;
  sequencer.prepare(rate);
  for(auto& v:voices) v.prepare(rate);
  for(auto& s:samples) s.playing=false;
 }
 // Caller owns immutable mono PCM; bind only with audio processing stopped.
 bool bindSample(unsigned slot,const float* data,size_t count,double sr) {
  if(slot>=samples.size()||!std::isfinite(sr)||sr<8000||sr>384000||(!data&&count)) return false;
  samples[slot]={data,count,sr,0,0,false}; return true;
 }
 void trigger(unsigned part,float velocity) {
  if(part>=11) return;
  velocity=bounded(velocity,0,1);
  if(part==8||part==9) {
   auto& s=samples[part-8]; s.pos=0;s.velocity=velocity;s.playing=s.data&&s.count;return;
  }
  const auto& c=channel[part];
  const double pitch=std::exp2(bounded(c.tune,-12,12)/12.);
  const double duration=std::isfinite(c.decayPercent)?std::clamp(c.decayPercent,25.f,400.f)*.01:1.;
  voices[part].trigger(kinds[part],velocity,freq[part]*pitch,decay[part]*duration,part<4?channel[part].character:0);
 }
 void stop() {sequencer.stop(); for(auto& v:voices)v.prepare(rate); for(auto& s:samples)s.playing=false;}
 Frame process() {
  sequencer.process([this](unsigned t,unsigned,float v){trigger(t,v);});
  Frame out; bool solo=false;
  for(const auto& c:channel) solo|=c.solo;
  for(unsigned i=0;i<11;++i) {
   float x=0;
   if(i==8||i==9) {
    auto& s=samples[i-8];
    if(s.playing && s.pos<double(s.count)) {
     size_t p=static_cast<size_t>(s.pos);
     float a=bounded(s.data[p],-1,1),b=bounded(s.data[std::min(p+1,s.count-1)],-1,1);
     x=(a+(b-a)*float(s.pos-p))*s.velocity;
     s.pos+=s.rate/rate;
     if(s.pos>=double(s.count))s.playing=false;
    }
   } else x=voices[i].process();
   const auto& c=channel[i];
   if(c.mute||(solo&&!c.solo))continue;
   float pan=bounded(c.pan,-1,1),g=bounded(c.gain,0,1);
   out.left+=x*g*std::sqrt((1-pan)*.5f);
   out.right+=x*g*std::sqrt((1+pan)*.5f);
  }
  out.left=std::tanh(out.left);out.right=std::tanh(out.right);return out;
 }
};
}
