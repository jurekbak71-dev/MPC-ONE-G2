#pragma once
#include "Voice.hpp"
#include "Acoustic.hpp"
#include "Multi.hpp"
#include "Effects.hpp"
#include "Motion.hpp"
#include "Patterns.hpp"
#include <array>
#include <cstddef>
namespace jerzy {
class Engine {
public:
 Bus bus;
 Acoustic acoustic;
 std::array<int,11> playhead{};
 struct Shape {float model=0,tone=0,punch=0,send=1,lp=0,transient=0;};
 std::array<Shape,11> shapes{};
 float transientDecay=0,toneSpeed=0;
 struct Channel { float gain=.65f, pan=0; bool mute=false, solo=false; float tune=0, decayPercent=100, character=0,attack=0; };
 struct Frame { float left=0,right=0; };
 inline static constexpr std::array<unsigned,9> synthParts{0,1,2,3,4,5,6,7,10};
 Multi multi;
 Effects fx;
 std::array<Effects,11> inserts;
 Patterns patterns;
 bool copied=false;
 Sequencer::Track clipboard;
 std::array<unsigned char,Motion::master*64> copiedMotion{};
 void copyPart(unsigned from){
  if(from>=11)return;
  clipboard=sequencer.track[from];
  for(int i=0;i<int(Motion::master*64);i++)copiedMotion[i]=motion.data[from*Motion::stride+i].load();
  copied=true;
 }
 void pastePart(unsigned to){
  if(!copied||to>=11)return;
  sequencer.track[to]=clipboard;
  for(int i=0;i<int(Motion::master*64);i++)motion.data[to*Motion::stride+i]=copiedMotion[i];
  sequencer.sync(to);
 }
 void randomPart(unsigned t){
  for(auto& h:sequencer.track[t].pattern){
   randomSeed^=randomSeed<<13;randomSeed^=randomSeed>>17;randomSeed^=randomSeed<<5;
   h.on=randomSeed%100<30;
  }
 }
 uint32_t randomSeed=917513;
 Motion motion;
 Sequencer sequencer;
 std::array<Wav,2> files;
 std::array<Channel,11> automated{};
 bool active=false;
 void loadContent(const std::string& folder){
  for(unsigned i=0;i<2;++i){
   auto& w=files[i];
   if(w.load(folder+(i?"/SP2.wav":"/SP1.wav")))bindSample(i,w.data.data(),w.data.size(),w.rate);
  }
  acoustic.load(folder);
  multi.user.load(folder+"/USER.wav");
 }
 bool ready(unsigned i)const{return i<2&&samples[i].count>0;}
 std::array<Channel,11> channel{};
private:
 struct Sample { const float* data=nullptr; size_t count=0; double rate=48000,pos=0; float velocity=0; bool playing=false; double increment=1,env=1,fall=1,rise=1; };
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
  acoustic.reset();bus.prepare(unsigned(rate));playhead.fill(-1);for(auto& m:mods)m.n=0;
  transientDecay=std::exp(-1./(.019*rate));toneSpeed=1-std::exp(-9000./rate);
  sequencer.prepare(rate);multi.sr=rate;multi.reset();fx.prepare(unsigned(rate));active=false;
  for(auto& v:voices) v.prepare(rate);
  for(auto& effect:inserts)effect.prepare(unsigned(rate));
  for(auto& s:samples) s.playing=false;
 }
 // Caller owns immutable mono PCM; bind only with audio processing stopped.
 bool bindSample(unsigned slot,const float* data,size_t count,double sr) {
  if(slot>=samples.size()||!std::isfinite(sr)||sr<8000||sr>384000||(!data&&count)) return false;
  samples[slot]={data,count,sr,0,0,false}; return true;
 }
 void trigger(unsigned part,float velocity,int key=-1,bool pattern=false) {
  if(part>=11) return;
  shapes[part].transient=1;
  velocity=bounded(velocity,0,1);
  const auto& c=pattern?automated[part]:channel[part];
  const double pitch=std::exp2(bounded(c.tune,-12,12)/12.);
  const double duration=std::isfinite(c.decayPercent)?std::clamp(c.decayPercent,25.f,400.f)*.01:1.;
  if(part==8||part==9) {
   auto& s=samples[part-8];s.pos=0;s.velocity=velocity;s.playing=s.data&&s.count;
   s.increment=s.rate/rate*pitch;
   s.env=c.attack>0?0:1;s.rise=1./std::max(1.,rate*c.attack);
   s.fall=std::exp(-1./(rate*duration*.5));return;
  }
  if(part==10){multi.hit(velocity,pitch,duration,key);return;}
  if(acoustic.enabled&&acoustic.ready){
   acoustic.trigger(part,rate,pitch,duration,velocity,int(shapes[part].model),c.character);return;
  }
  voices[part].trigger(kinds[part],velocity,freq[part]*pitch,decay[part]*duration,part<4?channel[part].character:0,int(shapes[part].model));
 }
 void stop() {acoustic.reset();bus.prepare(unsigned(rate));playhead.fill(-1);for(auto& m:mods)m.n=0;for(auto& s:shapes)s.lp=s.transient=0;active=false;multi.reset();fx.reset();for(auto& effect:inserts)effect.reset();sequencer.stop(); for(auto& v:voices)v.prepare(rate); for(auto& s:samples)s.playing=false;}
 float& control(unsigned t,unsigned k){
  switch(k){
   case 0:return channel[t].tune;
   case 1:return channel[t].decayPercent;
   case 2:return channel[t].gain;
   case 3:return channel[t].pan;
   case 4:return channel[t].character;
   case 5:return channel[t].attack;
   case 6:return shapes[t].tone;
   case 7:return shapes[t].punch;
   case 8:return shapes[t].send;
   case 9:return shapes[t].model;
   case 10:return inserts[t].drive;
   case 11:return inserts[t].cut;
   case 12:return inserts[t].res;
   case 13:return inserts[t].filterKind;
   case 14:return inserts[t].delay;
   case 15:return inserts[t].time;
   case 16:return inserts[t].feedback;
   case 17:return inserts[t].sync;
   case 18:return inserts[t].division;
   case 19:return inserts[t].delayKind;
   case 20:return inserts[t].reverb;
   case 21:return inserts[t].room;
   case 22:return inserts[t].space;
   case 23:return multi.note;
   case 24:return multi.index;
   case 25:return multi.ratio;
   case 26:return multi.noise;
   case 27:return multi.mod;
   case 28:return multi.attack;
   case 29:return multi.release;
   case 30:return multi.color;
   case 31:return multi.peak;
   case 32:return multi.morph;
   case 33:return multi.detune;
   case 34:return multi.balance;
   case 35:return multi.cutoff;
   case 36:return multi.resonance;
   case 37:return multi.keytrack;
   case 38:return multi.pitchEG;
   case 39:return multi.cutEG;
   case 40:return multi.speed;
   case 41:return multi.pitchLFO;
   case 42:return multi.cutLFO;
   case 43:return multi.envTime;
   case 44:return bus.dj;
   case 45:return bus.threshold;
   case 46:return bus.ratio;
   case 47:return bus.attack;
   case 48:return bus.release;
   case 49:return bus.low;
   case 50:return bus.mid;
   case 51:return bus.high;
   default:return channel[t].gain;
  }
 }
 float position(unsigned t,unsigned k,unsigned s){
  unsigned v=motion.get(t,k,s);
  return v?(v-1)/254.f:Motion::norm(t,k,control(t,k));
 }
 struct Lock {float* ptr;float base,value;};
 struct Overrides {
  Lock locks[Motion::count];unsigned n=0;
  void apply(){for(unsigned i=0;i<n;i++){auto& l=locks[i];l.base=*l.ptr;*l.ptr=l.value;}}
  void restore(){for(unsigned i=0;i<n;i++){auto& l=locks[i];*l.ptr=l.base;}}
 };
 std::array<Overrides,11> mods{};
 void advance(unsigned t,unsigned s){
  playhead[t]=int(s);active=true;
  auto& m=mods[t];m.n=0;
  for(unsigned k=0;k<Motion::count;k++){
   if(!Motion::valid(t,k)||Motion::owner(t,k)!=t)continue;
   if(motion.record&&motion.touchOnly&&motion.touched[k]&&t==Motion::owner(motion.target,k)){
    motion.write(t,k,s,motion.values[k]);
    motion.touched[k]=false;
   }
   if(motion.record&&!motion.touchOnly&&k==motion.lane&&t==Motion::owner(motion.target,k))
    motion.write(t,k,s,motion.liveValue?motion.live:Motion::norm(t,k,control(t,k)));
   unsigned v=motion.get(t,k,s);
   if(v&&motion.enabled)m.locks[m.n++]={&control(t,k),0,Motion::scale(t,k,(v-1)/254.f)};
  }
  m.apply();automated[t]=channel[t];m.restore();
 }
 Frame process() {
  sequencer.process([this](unsigned t,unsigned,float v){
    mods[t].apply();trigger(t,v,-1,true);mods[t].restore();
   },[this](unsigned t,unsigned s){advance(t,s);});
  if(active&&motion.enabled)for(auto& m:mods)m.apply();
  Frame out,wet; bool solo=false;
  for(const auto& c:channel) solo|=c.solo;
  for(unsigned i=0;i<11;++i) {
   float x=0;
   if(i==8||i==9) {
    auto& s=samples[i-8];
    if(s.playing && s.pos<double(s.count)) {
     size_t p=static_cast<size_t>(s.pos);
     float a=bounded(s.data[p],-1,1),b=bounded(s.data[std::min(p+1,s.count-1)],-1,1);
     x=(a+(b-a)*float(s.pos-p))*s.velocity*float(s.env);
     s.pos+=s.increment;
     if(s.rise>0){
      s.env=std::min(1.,s.env+s.rise);
      if(s.env>=1)s.rise=0;
     }else s.env*=s.fall;
     if(s.pos>=double(s.count))s.playing=false;
    }
   } else if(i<8&&acoustic.enabled&&acoustic.ready){
    x=acoustic.process(i);
    if(!i&&channel[0].character>0)x+=channel[0].character*(.76f*std::tanh(x*(2+12*channel[0].character))-x);
   } else x=i==10?multi.process():voices[i].process();
   auto& sh=shapes[i];
   sh.lp=flushTail(sh.lp+toneSpeed*(x-sh.lp));
   float tone=sh.tone;
   if(i>=8&&sh.model)tone=std::clamp(tone+(sh.model==1?-.7f:.8f),-1.f,1.f);
   x+=tone*(x-sh.lp);
   x*=1+sh.punch*sh.transient*1.8f;sh.transient=flushTail(sh.transient*transientDecay);
   const auto& c=channel[i];
   bool silenced=c.mute||(solo&&!c.solo);
   const auto& mix=c;
   float pan=bounded(mix.pan,-1,1),g=bounded(mix.gain,0,1);
   float l=x*g*std::sqrt((1-pan)*.5f),r=x*g*std::sqrt((1+pan)*.5f);
   auto& effect=inserts[i];
   if(effect.delay||effect.reverb||effect.drive||effect.filterKind){effect.process(l,r);effect.used=true;}
   else if(effect.used)effect.reset();
   if(!silenced){
    wet.left+=l*sh.send;wet.right+=r*sh.send;
    out.left+=l*(1-sh.send);out.right+=r*(1-sh.send);
   }
  }
  bus.process(wet.left,wet.right);out.left+=wet.left;out.right+=wet.right;
  if(active&&motion.enabled)for(auto& m:mods)m.restore();
  fx.process(out.left,out.right);
  out.left=flushTail(std::tanh(out.left));out.right=flushTail(std::tanh(out.right));return out;
 }
};
}
