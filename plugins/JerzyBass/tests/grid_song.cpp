#include "../src/JerzyBass.cpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs=std::filesystem;
constexpr int SR=44100;
void block(JerzyBass& b,int n=128,std::ofstream* f=nullptr,double* energy=nullptr){
 float l[128],r[128];float* o[]={l,r};mpc::ProcessContext c;c.outputs=o;c.numOutputs=2;c.numFrames=n;c.sampleRate=SR;b.process(c);
 for(int i=0;i<n;++i){assert(std::isfinite(l[i])&&std::abs(l[i])<1&&l[i]==r[i]);if(energy)*energy+=l[i]*l[i];}
 if(f)f->write(reinterpret_cast<char*>(l),n*sizeof(float));
}
void exportAndCheck(JerzyBass& b,const jb::Pattern& p,int bpm){
 b.set(47,1-b.getInt(47));block(b);for(int i=0;i<200;++i){std::this_thread::sleep_for(std::chrono::milliseconds(10));block(b);if(b.getInt(48)==2)break;}
 assert(b.getInt(48)==2);auto expected=jb::midi(p,bpm);bool found=false;
 for(auto& f:fs::directory_iterator(mpc::contentFolder()))if(f.path().extension()==".mid"){std::vector<uint8_t> v;if(mpc::readFile(f.path().string(),v)&&v==expected)found=true;}
 assert(found);
}
int main(int argc,char** argv){
 jb::Config c;std::array<std::atomic<uint32_t>,jb::CELLS> edits{};for(auto& x:edits)x.store(0);
 JerzyBass b;b.prepare(SR,128);block(b);
 {std::ofstream f("grid-preview.txt");for(int i=69;i<85;++i)f<<b.getInt(i)<<" ";}
 assert(b.getInt(69)==1);b.set(69,6);block(b);assert(b.getInt(69)==6&&b.getInt(52)==53&&b.getInt(55)==5);
 b.set(51,40);b.set(52,42);b.set(53,80);b.set(54,10);block(b);
 assert(b.getInt(51)==40&&b.getInt(52)==42&&b.getInt(53)==80&&b.getInt(54)==10);
 jb::Cell manual{40,42,80,10,4,true};edits[0].store(jb::pack(manual));
 auto p=jb::apply(jb::generate(c),c,edits);
 assert(p.notes[0].note==40&&p.notes[0].vel==42&&p.notes[0].tick==10&&p.notes[0].length==96&&p.notes[0].art==4);
 exportAndCheck(b,p,120);
 std::vector<uint8_t> state;b.saveExtraState(state);assert(state.size()==5124);
 {JerzyBass restored;restored.loadExtraState(state.data(),state.size());restored.prepare(SR,128);block(restored);assert(restored.getInt(51)==40&&restored.getInt(52)==42&&restored.getInt(54)==10);}
 b.set(58,1);block(b);b.set(49,2);block(b);b.set(59,1);block(b);assert(b.getInt(51)==40&&b.getInt(52)==42);
 b.set(56,1);block(b);for(int i=69;i<85;++i)assert(b.getInt(i)==0);
 b.set(57,1);block(b);assert(b.getInt(69)==1);
 b.set(31,1);block(b);b.set(49,1);block(b);assert(b.getInt(51)!=40||b.getInt(52)!=42);
 b.set(31,0);block(b);assert(b.getInt(51)==40&&b.getInt(52)==42);
 std::array<int,8> order{1,2,3,0,0,0,0,0};
 for(int i=0;i<8;++i)b.set(61+i,order[i]);b.set(60,1);block(b);
 auto song=jb::song(order,c,edits);assert(song.ticks==12*jb::BAR);exportAndCheck(b,song,120);
 int end=0;for(int i=0;i<song.count;++i){auto n=song.notes[i];assert(n.tick>=end&&n.length>0&&n.note>=28&&n.note<=64);end=n.tick+n.length;}assert(end<=song.ticks);
 puts("PASS: live tile edit, ghost, pitch/velocity/gate/timing, persistent state, copy/paste, clear/reset, section independence, SONG exact MIDI.");
 if(argc>1&&std::string(argv[1])=="--demo"){
 const char* names[]={"Rock","Funk","Blues","Pop","Metal","Reggae","Jazz"};
 int bpms[]={124,106,98,118,144,82,132};
 for(int i=0;i<7;++i){JerzyBass d;d.prepare(SR,128);d.setProgram(i==0||i==4?1:0);d.set(32,i);d.set(43,bpms[i]);d.set(60,1);for(int j=0;j<8;++j)d.set(61+j,order[j]);d.set(45,0);d.set(44,1);
 double seconds=48.*60/bpms[i]+.7,energy=0;int samples=int(SR*seconds);std::ofstream f(std::string(names[i])+".raw",std::ios::binary);
 for(int pos=0;pos<samples;pos+=128)block(d,std::min(128,samples-pos),&f,&energy);assert(energy/samples>1e-6);
 jb::Config cfg;cfg.style=i;std::array<std::atomic<uint32_t>,jb::CELLS> empty{};for(auto& x:empty)x.store(0);auto mid=jb::midi(jb::song(order,cfg,empty),bpms[i]);std::ofstream m(std::string(names[i])+".mid",std::ios::binary);m.write(reinterpret_cast<char*>(mid.data()),mid.size());
 printf("Rendered %s %.1fs RMS %.5f\n",names[i],seconds,std::sqrt(energy/samples));}
 }
}
