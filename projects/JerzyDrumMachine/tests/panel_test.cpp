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
 p.down(94,404,run);p.move(284);p.draw();assert(e.channel[0].character==.5f);
 p.down(410,605,run);p.draw();assert(part==3);
 p.down(94,136,run);p.move(16);assert(e.channel[3].tune==12&&e.channel[2].tune==0);
 p.down(300,530,run);p.down(1202,730,run);assert(bank==3&&e.sequencer.track[3].pattern[63].on);
 p.down(402,530,run);assert(e.channel[3].mute);
 p.down(965,40,run);assert(play);
 p.down(1090,40,run);assert(p.grid);
 p.grid=false;
 for(unsigned page=0;page<6;page++){
  p.down(85+151*page,40,run);assert(p.page==page);
  for(unsigned t=0;t<11;t++){
   p.down(68+114*t,606,run);assert(part==t);
   for(unsigned step=0;step<64;step++){
    p.down(53+84*(step/16),531,run);
    auto& hit=e.sequencer.track[t].pattern[step].on;bool before=hit;
    p.down(52+78*(step%16),730,run);if(page==5){assert(hit==before&&p.cursor==step%16);}else assert(hit!=before);
    p.down(52+78*(step%16),730,run);assert(hit==before);
   }
  }
 }
 p.midi(36,100);assert(part==0);
 p.down(688,526,run);p.midi(42,120);assert(part==0);
 p.down(688,526,run);p.midi(45,99);assert(part==9);
 p.down(560,525,run);assert(e.channel[9].solo);
 p.down(839,40,run);p.down(250,300,run);p.midi(39,112);
 assert(e.motion.record&&part==9&&e.motion.target==9);
 p.down(250,300,run);assert(!e.motion.record);
 p.down(400,290,run);p.midi(40,100);assert(p.cursor==4&&part==9);
 p.draw();p.down(874,270,run);p.move(150);assert(e.motion.get(9,0,52));
 p.down(998,300,run);assert(!e.motion.get(9,0,52));p.down(400,290,run);
 p.down(848,530,run);p.midi(37,111);assert(e.channel[1].mute);
 p.down(848,530,run);p.midi(37,111);assert(e.channel[1].solo);
 p.down(848,530,run);p.midi(37,111);assert(part==1);
 p.down(848,530,run);bool was=e.sequencer.track[1].pattern[63].on;
 p.midi(51,111);assert(was!=e.sequencer.track[1].pattern[63].on);
 p.down(540,44,run);p.down(406,136,run);p.move(-400);assert(e.sequencer.track[1].length==64);
 p.down(862,136,run);assert(!e.sequencer.track[1].poly);
 for(int i=0;i<4;++i){
  jerzy::Engine ref,mod;ref.prepare(48000);mod.prepare(48000);
  mod.channel[i].character=1;ref.trigger(i,1);mod.trigger(i,1);
  double diff=0;
  for(int j=0;j<4800;++j)diff+=std::abs(ref.process().left-mod.process().left);
  assert(diff>1);
 }
}
