#include "../launcher/Surface.hpp"
#include <cassert>
#include <cstdio>
int main(){
 Surface p;float b[512];bool run=true;assert(p.loaded);p.render(b);
 auto& d=p.instrument;
 auto tap=[&](int x,int y){p.down(x,y,run);p.release();p.render(b);};
 tap(1200,490);assert(d.armed==0&&d.getBool(528));
 for(int j=0;j<6;j++){
  tap(j*142+25,20);
  assert(d.armed==j&&d.getBool(607+j));
  if(j==3){
   tap(600,485);
   d.set(641,3);d.set(642,2);d.set(643,65);d.set(644,35);d.set(645,55);d.set(646,1);d.set(647,30);p.render(b);
  }
  for(int index=0;index<8;index++){
   auto id=d.gridMap[j][index];
   auto pad=d.rightPads[index];
   auto& f=d.rgb.control;
   auto old=d.getInt(id);
   if(id==528||id==529||id==533||id==320||id==321||id==325)continue;
   int key=d.getInt(530)==1?jerzy::PadMap::g2[pad]:36+pad;p.midi(key,110);p.render(b);
   if(d.param(id).kind==mpc::Param::Kind::Bool){
    if(d.pulse[index])assert(f[pad]==d.led(id,true));
    else{assert(old!=d.getInt(id));assert(f[pad]==d.led(id,d.getBool(id)));}
   }else assert(d.getInt(id)!=old);
   p.midi(key,0);p.render(b);
  }
 }
 puts("PASS all launcher tabs, right pad actions, RGB frames and command pulses");
}
