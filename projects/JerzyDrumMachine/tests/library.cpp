#define DRUMLOG_STANDALONE
#include "../plugin/Drumlog.cpp"
#include <cassert>
#include <cstdio>
#include <thread>
int main(){
 static Drumlog d;d.prepare(44100,256);
 mpc::ProcessContext c;float l[256],r[256];float* outs[]={l,r};
 c.outputs=outs;c.numOutputs=2;c.numFrames=256;c.transport.valid=c.transport.tempoValid=true;c.transport.bpm=127;
 auto block=[&](){d.process(c);};block();
 auto press=[&](int p){d.set(p,1);block();};
 auto cmd=[&](int p,int result){
  press(p);assert(d.getInt(700)==1);press(p);
  for(int j=0;j<600&&d.getInt(700)==2;j++){std::this_thread::sleep_for(std::chrono::milliseconds(4));block();}
  assert(d.getInt(700)==result);
 };
 for(int i=0;i<30;i++){
  d.set(696,i/10);d.set(697,i%10);cmd(698,3);
  assert(d.getBool(670)&&d.getInt(673)==8&&d.getBool(695)==(i/10==1));
  assert(d.engine.patterns.slots[0]==d.engine.patterns.slots[16]);
  for(int j=0;j<8;j++){
   assert(d.engine.patterns.slots[j][0]==1);
   if(i/10==1){
    jerzy::Sequencer q;jerzy::Motion m;
    assert(jerzy::Patterns::apply(d.engine.patterns.slots[j],q,m));
    for(auto& h:q.track[10].pattern)assert(!h.on);
   }
  }
 }
 press(699);assert(d.getInt(700)==8);
 d.set(696,3);d.set(697,9);
 c.transport.playing=true;press(699);assert(d.getInt(700)==7);
 c.transport.playing=false;block();
 // Only use a fresh, empty test directory.
 assert(!std::fopen("Content/Songs/D10.jdb","rb"));
 cmd(698,5);d.set(24,-6);block();cmd(699,4);d.set(24,5);block();cmd(698,3);
 assert(d.getInt(24)==-6&&d.getInt(701)==127);
 std::remove("Content/Songs/D10.jdb");
 puts("PASS 30 songs, 240 pattern slots, no B Multi, STOP guard, D save/load");
}
