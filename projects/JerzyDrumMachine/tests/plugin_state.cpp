#include "../plugin/Drumlog.cpp"
#include <cassert>
#include <iostream>
int main(){
 Drumlog a,b;a.prepare(44100,256);b.prepare(44100,256);
 mpc::ProcessContext c;c.numFrames=256;c.transport.valid=true;c.transport.playing=true;
 float left[256]={},right[256]={};float* out[]={left,right};c.outputs=out;c.numOutputs=2;
 assert(a.numParams()==267);
 a.set(1,1);a.set(72,1);a.set(24,12);a.process(c);a.set(72,0);
 std::vector<uint8_t> expected;a.saveExtraState(expected);assert(expected.at(1)==255);
 a.setNormalised(72,.37f);a.setNormalised(75,.2f);
 auto chunk=a.internalSaveState();
 assert(b.internalLoadState(chunk.data(),chunk.size()));b.reset();
 assert(b.internalSaveState()==chunk);
 std::vector<uint8_t> got;b.saveExtraState(got);assert(got==expected);
 b.set(75,1);b.process(c);got.clear();b.saveExtraState(got);assert(got[1]==0);
 for(int n:{44,45}){
  b.reset();b.set(1,0);mpc::MidiEvent m;m.data[0]=0x90;m.data[1]=n;m.data[2]=127;m.size=3;
  c.midi=&m;c.numMidiEvents=1;b.process(c);
  double energy=0;for(auto f:left)energy+=f*f;assert(energy>.01);
 }
 std::cout<<"Motion state restore, clear and SP1/SP2 MIDI output passed\n";
}
