#include "../core/Voice.hpp"
#include "../core/Engine.hpp"
#include "../core/Sequencer.hpp"
#include <iostream>
#include <cmath>
int main() {
 int passed=0;
 for(int sr: {44100,48000,96000}) for(int kind=0;kind<4;++kind){
  jerzy::Voice v; v.prepare(sr); v.trigger(kind,0.8,100,0.05);
  double early=0,late=0;
  for(int i=0;i<sr;++i){
   double x=v.process();
   if(!std::isfinite(x)||std::abs(x)>0.801) return 1;
   if(i<sr/20) early+=x*x;
   if(i>=sr*9/10) late+=x*x;
  }
  if(early<0.01||late>early*1e-8) return 2;
  ++passed;
 }
 for(int sr: {44100,48000,96000}){
  jerzy::Sequencer s; s.prepare(sr); s.tempo(120);
  s.track[0].length=3; s.track[1].length=5; s.track[1].ticksPerStep=2;
  for(auto& e:s.track[0].pattern) e.on=true;
  for(auto& e:s.track[1].pattern) e.on=true;
  s.track[2].pattern[0]={true,0.8f,0.f};
  int a=0,b=0; bool bad=false;
  s.start();
  for(int i=0;i<sr;++i) s.process([&](unsigned t,unsigned step,float){
   if(t==0){ if(step!=unsigned(a%3)||std::abs(i-a*sr/8)>1) bad=true; ++a; }
   else if(t==1){ if(step!=unsigned(b%5)) bad=true; ++b; }
   else bad=true;
  });
  if(bad||a!=8||b!=4) return 3;
  s.stop(); s.process([&](unsigned,unsigned,float){bad=true;});
  if(bad) return 4;
  s.start(); int first=0;
  s.process([&](unsigned,unsigned step,float){if(step!=0) bad=true; ++first;});
  if(bad||first!=2) return 5;
 }
 for(int sr: {44100,48000,96000}){
  jerzy::Engine e; e.prepare(sr);
  const float pcm[]={.5f,.25f,-.5f,0.f};
  if(!e.bindSample(0,pcm,4,sr)||!e.bindSample(1,pcm,4,sr)) return 6;
  for(unsigned t=0;t<11;++t){
   e.stop(); e.channel[t].pan=-1; e.trigger(t,.8f);
   double energy=0;
   for(int i=0;i<sr/10;++i){
    auto f=e.process();
    if(!std::isfinite(f.left)||f.right!=0||std::abs(f.left)>1) return 7;
    energy+=f.left*f.left;
   }
   if(energy<.001) return 8;
   e.channel[t].pan=0;
  }
  e.stop(); e.channel[8].mute=true; e.trigger(8,1);
  if(e.process().left!=0) return 9;
  e.stop(); e.channel[8].mute=false; e.channel[8].solo=true;
  e.trigger(0,1); if(e.process().left!=0) return 10;
  e.stop(); e.channel[8].solo=false;
  e.sequencer.track[8].pattern[0].on=true; e.sequencer.start();
  if(e.process().left<=0) return 11;
  e.stop(); if(e.process().left!=0) return 12;
 }
 std::cout<<"3 engine cases passed\n";
 std::cout<<"3 sequencer cases passed\n";
 std::cout<<passed<<" voice cases passed\n";
}
