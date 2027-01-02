#include "../src/JerzyBass.cpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numeric>
namespace fs=std::filesystem;
constexpr int SR=44100;
static double rms(const std::vector<float>& x,int a,int b){double s=0;for(int i=a;i<b;++i)s+=x[i]*x[i];return std::sqrt(s/(b-a));}
static void valid(const jb::Pattern& p){
 int end=0;
 for(int k=0;k<p.count;++k){const auto& n=p.notes[k];assert(n.tick>=end);assert(n.length>=12&&n.note>=28&&n.note<=64&&n.vel>0&&n.vel<=127);end=n.tick+n.length;assert(end<=p.ticks);}
}
static bool same(const jb::Pattern&a,const jb::Pattern&b){
 if(a.count!=b.count||a.ticks!=b.ticks)return false;
 for(int k=0;k<a.count;++k){auto n=a.notes[k],m=b.notes[k];if(n.tick!=m.tick||n.length!=m.length||n.note!=m.note||n.vel!=m.vel)return false;}return true;
}
static void block(JerzyBass& b,int frames,mpc::Transport t,std::vector<float>* dst=nullptr, const mpc::MidiEvent* ev=nullptr,int ne=0){
 float l[512],r[512];float* chans[]={l,r};mpc::ProcessContext c;c.outputs=chans;c.numOutputs=2;c.numFrames=frames;c.sampleRate=SR;c.transport=t;c.midi=ev;c.numMidiEvents=ne;b.process(c);
 for(int i=0;i<frames;++i){assert(std::isfinite(l[i])&&std::abs(l[i])<1&&l[i]==r[i]);if(dst)dst->push_back(l[i]);}
}
static std::vector<float> run(JerzyBass& b,int frames,mpc::Transport t={},int blockSize=128,double start=0){
 std::vector<float>x;
 for(int pos=0;pos<frames;){int n=std::min(blockSize,frames-pos);if(t.ppqValid)t.ppqPos=start+double(pos)*t.bpm/(60*SR);block(b,n,t,&x);pos+=n;}
 return x;
}
int main(){
 jb::Config c;auto a=jb::generate(c);assert(a.count&&same(a,jb::generate(c)));valid(a);
 for(int bar=0;bar<4;++bar){auto it=std::find_if(a.notes.begin(),a.notes.begin()+a.count,[&](auto n){return n.tick==bar*jb::BAR;});assert(it!=a.notes.begin()+a.count);assert(it->note==jb::rootNote(c.chords[bar],0));}
 for(int st=0;st<7;++st)for(int sec=0;sec<5;++sec)for(int bars=1;bars<=16;++bars)for(int seed=1;seed<=7;++seed){
   c.style=st;c.section=sec;c.bars=bars;c.variation=seed;c.human=1;c.swing=1;c.density=1;c.complexity=1;c.passing=1;auto p=jb::generate(c);valid(p);assert(p.count>=bars&&p.ticks==bars*jb::BAR);
 }
 for(int ch=1;ch<=84;++ch){c.chords.fill(0);c.chords[0]=ch;c.bars=1;auto p=jb::generate(c);assert(p.notes[0].note%12==jb::root(ch));valid(p);}
 c=jb::Config{};c.chords.fill(0);assert(jb::generate(c).count==0);
 c=jb::Config{};c.variation=2;assert(!same(a,jb::generate(c)));
 c=jb::Config{};c.density=0;auto low=jb::generate(c);c.density=1;assert(jb::generate(c).count>low.count);
 c=jb::Config{};c.style=1;assert(!same(a,jb::generate(c)));
 puts("PASS: 3920 pattern configurations, 84 chord types/roots, deterministic variation, density, style, note boundaries.");
 // transport, preview, export, parameter update, non-overlap, state.
 JerzyBass b;b.prepare(SR,128);
 assert(rms(run(b,SR),0,SR)==0);
 b.set(44,1);b.set(45,0);b.set(33,1);
 auto x=run(b,SR*3);assert(rms(x,0,SR)>.001);assert(rms(x,SR*29/10,SR*3)<.001);
 b.set(44,0);run(b,128);b.set(45,1);b.set(44,1);auto y=run(b,SR*5);assert(rms(y,SR*4,SR*5)>.001);
 b.set(44,0);auto z=run(b,SR);assert(rms(z,SR*9/10,SR)<.001);
 b.set(44,2);mpc::Transport t;t.valid=true;t.playing=false;t.tempoValid=true;t.ppqValid=true;t.bpm=100;
 assert(rms(run(b,SR,t),0,SR)<.001);
 t.playing=true;auto synced=run(b,SR,t,127);assert(rms(synced,0,SR)>.001);
 t.playing=false;auto quiet=run(b,SR,t);assert(rms(quiet,SR*9/10,SR)<.001);
 // Same time grid across block sizes (first 4 seconds incl. loop).
 auto renderSync=[](int bs){JerzyBass x;x.prepare(SR,bs);x.set(44,2);x.set(33,1);mpc::Transport t;t.valid=t.playing=t.tempoValid=t.ppqValid=true;t.bpm=120;return run(x,SR*4,t,bs);};
 auto s1=renderSync(32),s2=renderSync(257);double err=0;for(size_t i=0;i<s1.size();++i)err=std::max(err,double(std::abs(s1[i]-s2[i])));assert(err<.12);printf("Sync block-size peak difference %.6f\n",err);
 b.set(44,0);b.set(33,4);b.set(46,1);run(b,128);assert(b.getInt(41)==2);
 // Export to test isolated content directory; compare all bytes with independently generated pattern.
 b.set(47,1);run(b,128);
 for(int i=0;i<200&&b.getInt(48)!=2;++i){std::this_thread::sleep_for(std::chrono::milliseconds(10));run(b,128);}
 assert(b.getInt(48)==2);c=jb::Config{};c.variation=2;auto expected=jb::midi(jb::generate(c),120);
 bool found=false;for(auto& file:fs::directory_iterator(mpc::contentFolder()))if(file.path().extension()==".mid"){
   std::vector<uint8_t> bytes;assert(mpc::readFile(file.path().string(),bytes));if(bytes==expected)found=true;
 }
 assert(found);puts("PASS: preview, one-shot, loop, stop, host sync, tempo, export worker and MIDI exact bytes.");
 // demo uses real generator preview inside DSP; MIDI from exact matching config.
 for(int i=0;i<3;++i){
   const char* names[]={"intro","verse","chorus"};
   JerzyBass b;b.prepare(SR,128);b.setProgram(i==2?1:0);b.set(31,i);b.set(32,i==0?3:i==1?1:0);b.set(42,i==2?1:0);b.set(44,1);b.set(45,0);b.set(43,112);b.set(33,4);
   auto audio=run(b,int(SR*(16*60./112+.7)));assert(rms(audio,0,SR)>.001);
   std::ofstream f(std::string("riff-")+names[i]+".raw",std::ios::binary);f.write(reinterpret_cast<char*>(audio.data()),audio.size()*sizeof(float));
   jb::Config demo;demo.section=i;demo.style=i==0?3:i==1?1:0;auto mid=jb::midi(jb::generate(demo),112);std::ofstream m(std::string("riff-")+names[i]+".mid",std::ios::binary);m.write(reinterpret_cast<char*>(mid.data()),mid.size());
 }
}
