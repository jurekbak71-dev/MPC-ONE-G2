#include "../src/JerzyBass.cpp"
#include <cassert>
#include <vector>
#include <cmath>
#include <cstdio>
static constexpr int SR=44100;
struct E{int frame;mpc::MidiEvent ev;};
static std::vector<float> play(float slide,bool legato,int mode, bool pedal=false){
 JerzyBass b;b.setProgram(0);b.set(9,slide);b.set(19,legato);b.prepare(SR,128);
 mpc::MidiEvent bend{};bend.size=3;bend.data[0]=0xe0;bend.data[1]=127;bend.data[2]=127;
 std::vector<E> events{{0,mpc::MidiEvent::noteOn(0,40,100)}};
 if(mode==0)events.push_back({SR/4,bend});
 if(mode==1){events.push_back({SR/8,mpc::MidiEvent::noteOff(0,40)});events.push_back({SR/4,mpc::MidiEvent::noteOn(0,47,105)});}
 if(mode==2){events.push_back({SR/4,mpc::MidiEvent::noteOn(0,47,105)});events.push_back({SR/3,mpc::MidiEvent::noteOff(0,40)});}
 if(pedal){events.push_back({SR/10,mpc::MidiEvent::cc(0,64,127)});events.push_back({SR/5,mpc::MidiEvent::noteOff(0,40)});}
 if(mode==3)events.push_back({SR/5,mpc::MidiEvent::noteOff(0,40)});
 std::stable_sort(events.begin(),events.end(),[](auto a,auto b){return a.frame<b.frame;});
 std::vector<float> out(SR);float l[128],r[128];float* ch[]={l,r};int e=0;
 for(int pos=0;pos<SR;pos+=128){int n=std::min(128,SR-pos);mpc::MidiEvent midi[8];int ne=0;
  while(e<(int)events.size()&&events[e].frame<pos+n){midi[ne]=events[e].ev;midi[ne++].sampleOffset=events[e++].frame-pos;}
  mpc::ProcessContext c;c.outputs=ch;c.numOutputs=2;c.numFrames=n;c.midi=midi;c.numMidiEvents=ne;c.sampleRate=SR;b.process(c);
  if(pos>SR/8&&pos<SR/6)assert(b.get(21)>0&&b.get(21)==b.get(22));
  for(int i=0;i<n;++i){assert(std::isfinite(l[i]));out[pos+i]=l[i];}
 }
 return out;
}
static float energy(const std::vector<float>&v,float hz,int a,int end){double x=0,y=0;for(int i=a;i<end;++i){double phi=2*3.141592653589793*hz*i/SR;x+=v[i]*cos(phi);y+=v[i]*sin(phi);}return std::sqrt(x*x+y*y);}
static float diff(const std::vector<float>&a,const std::vector<float>&b,int begin,int end){double s=0;for(int i=begin;i<end;++i){float d=a[i]-b[i];s+=d*d;}return std::sqrt(s/(end-begin));}
static float rms(const std::vector<float>&a,int begin,int end){double s=0;for(int i=begin;i<end;++i)s+=a[i]*a[i];return std::sqrt(s/(end-begin));}
int main(){
 auto bend=play(0,false,0);
 assert(energy(bend,82.407,3000,10000)>energy(bend,92.499,3000,10000)*2);
 assert(energy(bend,92.499,16000,25000)>energy(bend,82.407,16000,25000)*2);
 auto a=play(0,false,1),b=play(150,false,1),c=play(150,true,1);
 assert(diff(a,b,SR/4,SR/2)>.001);assert(diff(a,c,SR/4,SR/2)<.00001);
 auto d=play(0,true,2),e=play(150,true,2);assert(diff(d,e,SR/4,SR/2)>.001);
 auto dry=play(0,false,3),s=play(0,false,3,true);assert(rms(s,SR*3/4,SR) > 5*rms(dry,SR*3/4,SR));
 puts("PASS: E2 fundamental, +2 semitone pitch bend, slide, overlap-only legato, sustain pedal, real L/R output meters.");
}
