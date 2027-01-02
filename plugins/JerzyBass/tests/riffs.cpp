#include "../src/JerzyBass.cpp"
#include <vector>
#include <algorithm>
#include <fstream>
#include <cmath>
#include <cstdio>
struct Hit {float step,duration;int note,vel,art;};
void riff(const char* out,int bpm,int preset,const std::vector<Hit>& notes,int steps){
 const int sr=44100;const float beat=60.f/bpm;const float unit=beat/4;
 struct Event{int frame;mpc::MidiEvent midi;int art;};
 std::vector<Event> ev;
 for(auto h:notes){
  int t=std::lround(h.step*unit*sr),off=std::lround((h.step+h.duration)*unit*sr);
  ev.push_back({t,mpc::MidiEvent::noteOn(0,h.note,h.vel),h.art});
  ev.push_back({off,mpc::MidiEvent::noteOff(0,h.note),-1});
 }
 std::stable_sort(ev.begin(),ev.end(),[](auto a,auto b){return a.frame<b.frame;});
 JerzyBass bass;bass.setProgram(preset);bass.prepare(sr,128);
 std::ofstream file(out,std::ios::binary);
 int length=std::lround((steps*unit+0.9f)*sr),ei=0;
 float peak=0,l[128],r[128];float* chans[]={l,r};
 for(int pos=0;pos<length;){
   mpc::MidiEvent block[16];int nEv=0;
   while(ei<(int)ev.size()&&ev[ei].frame==pos){
     if(ev[ei].art>=0)bass.set(2,ev[ei].art);
     block[nEv++]=ev[ei++].midi;
   }
   int n=std::min(128,length-pos);
   if(ei<(int)ev.size())n=std::min(n,ev[ei].frame-pos);
   mpc::ProcessContext ctx;ctx.outputs=chans;ctx.numOutputs=2;ctx.numFrames=n;ctx.midi=block;ctx.numMidiEvents=nEv;ctx.sampleRate=sr;
   bass.process(ctx);for(int i=0;i<n;++i){if(!std::isfinite(l[i]))std::abort();peak=std::max(peak,std::abs(l[i]));}
   file.write(reinterpret_cast<char*>(l),n*sizeof(float));pos+=n;
 }
 printf("%s peak %.3f, %.2f sec\n",out,peak,length/(float)sr);
}
int main(){
 std::vector<Hit> rock={
 {0,2.7,28,112,1},{4,1.3,28,93,1},{6,1.7,35,105,1},{8,2.7,31,110,1},{11,0.65,33,86,1},{12,1.5,35,108,1},{14,1.6,38,100,1},
 {16,2.5,28,114,1},{19,0.7,28,82,4},{20,1.7,35,102,1},{22,1.6,33,96,1},{24,2.8,31,109,1},{28,1.2,30,95,1},{30,1.6,28,113,1},
 {32,2.8,33,110,1},{36,1.4,33,94,1},{38,1.5,40,107,1},{40,2.8,35,110,1},{44,1.6,38,103,1},{46,1.2,40,96,1},
 {48,2.8,28,115,1},{52,1.5,31,106,1},{54,1.5,33,98,1},{56,2.6,35,111,1},{59,0.65,34,84,4},{60,3.8,28,119,1}};
 std::vector<Hit> funk={
 {0,1.25,28,118,2},{2,.55,40,103,3},{3,.35,28,62,4},{5,.75,35,100,2},{7,.38,28,65,4},{8,1.3,31,116,2},{10,.55,43,107,3},{12,.65,33,102,2},{14,.65,35,111,2},{15,.4,28,58,4},
 {16,1.1,28,119,2},{18,.45,40,106,3},{19,.33,28,64,4},{21,.65,38,105,2},{23,.6,36,95,2},{24,1.1,35,116,2},{26,.55,47,105,3},{28,.65,31,100,2},{30,1.4,33,111,2},
 {32,1.2,33,119,2},{34,.55,45,109,3},{35,.4,33,67,4},{37,.7,40,104,2},{39,.4,33,61,4},{40,1.3,31,118,2},{42,.55,43,108,3},{44,.65,30,97,2},{46,1.3,28,111,2},
 {48,1.1,28,119,2},{50,.5,40,112,3},{51,.35,28,65,4},{53,.7,35,105,2},{55,.65,38,103,2},{56,1.1,33,115,2},{58,.5,45,112,3},{60,.6,31,99,2},{62,1.7,28,120,2}};
 riff("rock.raw",112,1,rock,64);riff("funk.raw",108,2,funk,64);
 for(auto& h:rock)if(h.art!=4)h.art=0;
 riff("finger.raw",112,0,rock,64);
 std::vector<Hit> dyn;for(int i=0;i<10;++i)dyn.push_back({float(i*4),2.8f,33,25+(i%5)*25,0});
 riff("velocity.raw",100,0,dyn,40);
}
