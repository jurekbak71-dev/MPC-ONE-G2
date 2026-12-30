#include <fstream>
#include "../launcher/Panel.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace jerzy;
static void samples(){
 // Small deterministic test impulses, never shipped as sample content.
 for(int bits:{16,24,32})for(int ch:{1,2})for(int fmt:{1,3}){
  if(fmt==3&&bits!=32)continue;
  std::ofstream f("fixture.wav",std::ios::binary);
  auto put=[&](uint32_t x,int n){for(int i=0;i<n;++i)f.put(char(x>>(8*i)));};
  int stride=ch*bits/8;
  f<<"RIFF";put(36+stride*4,4);f<<"WAVEfmt ";put(16,4);put(fmt,2);put(ch,2);
  put(44100,4);put(44100*stride,4);put(stride,2);put(bits,2);f<<"data";put(4*stride,4);
  for(int i=0;i<4*ch;++i)put(fmt==3?0x3f000000u:(1u<<(bits-2)),bits/8);
  f.close();
  Wav w;assert(w.load("fixture.wav")&&w.rate==44100&&w.data.size()==4&&w.data[1]==.5f);
  std::ofstream("fixture.wav")<<"RIFF";
  assert(!w.load("fixture.wav")&&w.data.size()==4);
 }
 std::remove("fixture.wav");
 Engine e;e.prepare(44100);
 float pcm[]={1,1,1,1};
 for(unsigned i:{8u,9u}){
  assert(e.bindSample(i-8,pcm,4,44100));
  e.channel[i].tune=12;e.trigger(i,1);
  assert(e.process().left>0);assert(e.process().left>0);assert(e.process().left==0);
  e.channel[i].attack=.1f;e.trigger(i,1);assert(e.process().left==0);e.stop();
 }
}
int main(){
 samples();
 for(int sr:{44100,48000,96000}){
  Engine e;e.prepare(sr);
  for(int mode=0;mode<3;++mode)for(int algo=0;algo<(mode==1?7:1);++algo){
   e.stop();e.multi.mode=mode;e.multi.algo=algo;e.multi.peak=1;
   e.multi.user.data={0,1,0,-1};e.trigger(10,1);
   double energy=0;
   for(int i=0;i<sr/10;i++){
    auto x=e.process().left;assert(std::isfinite(x));energy+=x*x;
   }
   assert(energy>.001);
  }
  for(int wave=1;wave<=9;wave++){
   e.stop();e.multi.shape=wave;e.multi.filter=wave%3;e.multi.lfo=wave%7;
   e.multi.pitchLFO=.5f;e.multi.cutEG=.75f;e.multi.resonance=1;e.trigger(10,1,60);
   double energy=0;
   for(int i=0;i<sr/10;i++){
    auto x=e.process().left;assert(std::isfinite(x));energy+=x*x;
   }
   assert(energy>.001);
  }
  e.multi.eg=2;e.trigger(10,1,60);e.process();e.multi.off(60);
  e.stop();e.trigger(10,1,60);e.process();e.multi.off(60);assert(e.process().left==0);
  for(int kind=0;kind<3;++kind){
   Effects f;f.prepare(sr);f.delay=kind==0;f.reverb=kind==1;f.drive=kind==2;
   float l=.25,r=0;f.process(l,r);assert((l>.25)==(kind==2));
   double sum=0;
   for(int i=0;i<sr/2;++i){l=r=0;f.process(l,r);sum+=l*l+r*r;}
   assert(kind==2?sum==0:sum>0);f.reset();l=r=0;f.process(l,r);assert(l==0&&r==0);
  }
  e.prepare(sr);e.motion.record=true;e.channel[0].tune=-12;e.sequencer.start();e.process();
  e.channel[0].tune=12;for(int i=0;i<sr/8+2;++i)e.process();
  e.stop();e.motion.record=false;e.channel[0].tune=0;
  e.sequencer.start();e.process();assert(e.automated[0].tune==-12);
  for(int i=0;i<sr/8+2;++i)e.process();
  assert(e.automated[0].tune==12);
  e.motion.clear(0,0);e.sequencer.start();e.process();assert(e.automated[0].tune==0);
  e.stop();
  for(unsigned k=0;k<jerzy::Motion::count;k++){
   unsigned t=k==5?8:k>=jerzy::Motion::multi&&k<jerzy::Motion::master?10:0;
   float& base=e.control(t,k);float initial=base;
   e.motion.lane=k;e.motion.target=t;e.motion.record=true;e.motion.liveValue=true;e.motion.live=.8f;
   e.advance(t,63);assert(e.motion.get(t,k,63)==204);
   e.motion.record=false;e.advance(t,63);e.mods[t].apply();
   assert(base==jerzy::Motion::scale(t,k,203.f/254));
   e.mods[t].restore();assert(base==initial);e.motion.clear(t,k);
  }
  e.stop();e.motion.liveValue=false;e.motion.lane=0;
  bool running=true,playing=false;unsigned bank=0,part=0;
  Panel panel(e,part,bank,playing);
  for(unsigned page=0;page<6;++page){
   e.multi.mode=2;e.multi.shape=9;
   panel.page=page;panel.draw();assert(panel.count<=32);
   for(int k=0;k<panel.count;k++){
    auto a=panel.controls[k];panel.down(a.x,a.y,running);assert(panel.drag==k);
    panel.move(-2000);panel.draw();panel.move(2000);panel.draw();
   }
   panel.drag=-1;
  }
 }
 std::cout<<"WAV, sampler, Multi, FX, Motion and panel tests passed\n";
}
