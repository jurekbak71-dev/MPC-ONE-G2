#include "../core/PadLights.hpp"
#include <cassert>
#include <cstdio>
using namespace jerzy;
int main(){
 PadMap m;
 assert(m.index(36)==0&&m.index(51)==15&&m.index(52)==-1);
 m.layout=1;assert(m.index(72)==0&&m.index(98)==15&&m.index(73)==-1);
 m.begin();assert(!m.learn(32)&&!m.learn(32)&&m.next==1);m.cancel();assert(m.index(72)==0);
 m.begin();for(int i=0;i<16;++i)assert(m.learn(120-i)==(i==15));
 assert(m.layout==2&&m.index(105)==15&&m.next==-1);
 assert(m.save());PadMap restored;restored.load();assert(restored.saved==m.saved&&restored.layout==2);
 std::remove("PadMap.bin");
 auto msg=PadLights::message(0,15,0x007f00);
 assert(msg[3]==0&&msg[4]==0x65&&msg[7]==15&&msg[9]==127);
 Engine e;auto& row=e.sequencer.track[0];
 for(int i=0;i<64;i++){
  row.pattern[i].on=true;e.playhead[0]=i;
  auto on=PadLights::colors(e,4,0,i/16,true),off=PadLights::colors(e,4,0,i/16,false);
  assert(on[i%16]==0x007f00&&off[i%16]==0x7f0000);
 }
 Effects f;f.prepare(48000);f.time=.25f;f.tempo(90);assert(f.samples()==12000);
 f.sync=1;f.delay=1;f.feedback=0;
 Effects::Ring ring;ring.init(8);ring.write(1e-34f);assert(ring.read(1)==0);
 ring.write(.002f);assert(ring.read(1)==.002f);
 int count=0;
 for(int kind=0;kind<4;kind++)for(int bpm:{60,90,120,150})for(int d=0;d<12;d++){
  f.reset();f.tempo(bpm);f.delayKind=kind;f.division=d;
  const double divs[]={.125,1./6,.25,.375,1./3,.5,.75,2./3,1,1.5,4./3,2};
  int target=std::lround(48000.*60*divs[d]/bpm);
  assert(int(f.samples())==target);
  int found=-1;
  for(int j=0;j<=target+target/100+3;j++){
   float l=j==0?.5f:0.f,r=0;f.process(l,r);
   if(j&&l!=0){found=j;break;}
  }
  assert(std::abs(found-target)<=(kind==3?target/200+1:0));++count;
 }
 f.tempo(20);f.division=11;assert(f.samples()==288000);
 f.tempo(120);f.division=5;assert(f.samples()==12000);
 f.tempo(60);assert(f.samples()==24000);f.sync=0;assert(f.samples()==12000);
 std::printf("%d delay impulse tests, RGB and mapping passed\n",count);
}
