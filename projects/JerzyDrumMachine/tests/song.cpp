#include "../plugin/Drumlog.cpp"
#include <cassert>
#include <cstdio>
int main(){
 Drumlog d;d.prepare(8000,256);
 mpc::ProcessContext c;c.transport.valid=c.transport.tempoValid=true;c.transport.bpm=120;
 float l[256],r[256];float* out[]={l,r};c.outputs=out;c.numOutputs=2;
 auto go=[&](int n){while(n>0){c.numFrames=std::min(n,256);d.process(c);n-=c.numFrames;}};
 go(1);d.set(326,32);go(1);d.set(318,1);go(1);
 d.set(291,2);d.set(326,14);go(1);d.set(318,1);go(1);
 d.set(291,1);d.set(319,1);go(1);
 d.set(1,1);c.transport.playing=true;go(20);
 d.set(672,1);d.set(679,1);go(15980);assert(d.getInt(676)==2&&d.getInt(675)==1);
 go(1);assert(d.getInt(675)==2&&d.getInt(294)==14);
 d.set(672,2);d.set(678,1);go(13999);assert(d.getInt(675)==2);
 go(1);assert(d.getInt(675)==1);
 d.set(672,0);d.set(679,1);go(1);assert(d.getInt(675)==2);
 d.set(670,1);d.set(673,2);d.set(662,2);go(32001);assert(d.getInt(677)==2);
 go(32000);assert(d.getInt(674)==2);go(14000);assert(d.getInt(674)==0);
 c.transport.playing=false;go(1);d.set(671,1);c.transport.playing=true;go(78001);
 assert(d.getInt(674)==1&&d.getInt(677)==1);
 puts("PASS OFF BAR END 7/8 repeats stop loop");
}
