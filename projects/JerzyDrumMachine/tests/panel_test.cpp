#include "../launcher/Panel.hpp"
#include <cassert>
int main(int argc,char**){
 jerzy::Engine e;e.prepare(44100);jerzy::factoryPattern(e);
 bool run=true,play=false;unsigned bank=0,part=0;
 Panel p{e,part,bank,play};p.draw();
 if(argc>1){
  std::printf("P6\n1280 800\n255\n");
  for(auto c:p.pixels)for(int shift:{16,8,0})std::putchar((c>>shift)&255);
 }
 p.down(109,443,run);p.move(323);p.draw();assert(e.channel[0].character==.5f);
 p.down(377,46,run);p.draw();assert(part==3);
 p.down(405,324,run);p.move(204);assert(e.channel[3].tune==12&&e.channel[2].tune==0);
 p.down(341,578,run);p.down(1202,730,run);assert(bank==3&&e.sequencer.track[3].pattern[63].on);
 p.down(985,480,run);assert(e.channel[3].mute);
 p.down(850,480,run);assert(play);
 p.down(1120,480,run);assert(p.grid);
 for(int i=0;i<4;++i){
  jerzy::Engine ref,mod;ref.prepare(48000);mod.prepare(48000);
  mod.channel[i].character=1;ref.trigger(i,1);mod.trigger(i,1);
  double diff=0;
  for(int j=0;j<4800;++j)diff+=std::abs(ref.process().left-mod.process().left);
  assert(diff>1);
 }
}
