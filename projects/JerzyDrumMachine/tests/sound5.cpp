#include "../core/PadLights.hpp"
#include <cassert>
#include <cstdio>
using namespace jerzy;
using Wave=std::vector<float>;
double difference(const Wave& a,const Wave& b){
 double d=0;
 for(unsigned i=0;i<a.size();i++){assert(std::isfinite(a[i])&&std::isfinite(b[i]));d+=std::abs(a[i]-b[i]);}
 return d;
}
Wave impulse(int kind,int mode){
 Effects e;e.prepare(48000);
 if(kind==0){e.delay=1;e.delayKind=mode;e.time=.05f;}
 else if(kind==1){e.reverb=1;e.space=mode;}
 else e.filterKind=mode;
 Wave v;
 for(int k=0;k<20000;k++){
  float l=k?0:.8f,r=0;e.process(l,r);v.push_back(l);v.push_back(r);
 }
 return v;
}
int main(){
 for(int kind=0;kind<3;kind++)for(int a=0;a<4;a++)for(int b=0;b<a;b++)
  assert(difference(impulse(kind,a),impulse(kind,b))>.001);
 Engine e;e.prepare(48000);
 auto render=[&](int t,int model,int drive){
  e.stop();e.shapes[t].model=model;e.channel[t].character=drive;
  e.trigger(t,1);Wave result;
  for(int j=0;j<6000;j++)result.push_back(e.process().left);
  return result;
 };
 for(int t=0;t<8;t++){
  auto a=render(t,0,0),b=render(t,1,0),c=render(t,2,0);
  assert(difference(a,b)>1&&difference(a,c)>1&&difference(b,c)>1);
 }
 auto a=render(0,0,0),b=render(0,0,1);
 double dry=0,wet=0;
 for(unsigned j=0;j<a.size();j++){dry+=a[j]*a[j];wet+=b[j]*b[j];}
 std::printf("BD drive max delta %.3f dB RMS\n",10*std::log10(wet/dry));
 assert(std::abs(10*std::log10(wet/dry))<2&&difference(a,b)>1);
 e.bus.threshold=-32;e.bus.attack=1;e.bus.ratio=12;
 auto compressed=render(0,0,0);assert(difference(a,compressed)>30);
 e.shapes[0].send=0;assert(difference(a,render(0,0,0))<.001);
 e.shapes[0].send=1;e.bus.threshold=0;e.bus.dj=.7f;assert(difference(a,render(0,0,0))>30);
 e.bus.dj=0;e.bus.low=5;assert(difference(a,render(0,0,0))>30);
 e.sequencer.track[0].pattern[3].on=true;e.playhead[0]=4;
 auto lights=PadLights::colors(e,4,0,0,true);
 assert(!lights[0]&&lights[3]==0x7f0000&&lights[4]==0x7f00);
 auto msg=PadLights::message(0x3b,4,lights[4]);
 assert(msg[7]==4&&msg[8]==0&&msg[9]==127&&msg[10]==0&&msg[11]==0xf7);
 e.channel[0].mute=true;e.channel[1].solo=true;
 assert(PadLights::colors(e,1,0,0,false)[0]==0x7f0000);
 assert(PadLights::colors(e,2,0,0,false)[1]==0x7f5500);
 assert(PadLights::colors(e,3,7,0,false)[7]==0x007f7f);
 assert(PadLights::colors(e,5,0,0,false)[0]==0x7f00);
 std::puts("FX, voice models, Drive, send, master and RGB logic passed");
}
