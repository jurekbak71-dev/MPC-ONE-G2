// Original drum grooves. Compile with launcher/rgb.cpp and the SDK headers.
#define DRUMLOG_STANDALONE
#include "../plugin/Drumlog.cpp"
#include <fstream>
#include <cassert>
#include <cstring>
using namespace jerzy;
int main(int argc,char**argv){
 assert(argc>=2);
 const int k=std::atoi(argv[1]);assert(k>=0&&k<4);
 const int tempos[]={108,148,86,120};
 float bpm=tempos[k];
 static Drumlog d;d.prepare(44100,256);
 auto&e=d.engine;auto&q=e.sequencer;
 mpc::ProcessContext c;float l[256],r[256];float* outs[]={l,r};
 c.outputs=outs;c.numOutputs=2;c.numFrames=256;c.transport.valid=c.transport.tempoValid=true;c.transport.bpm=bpm;
 d.process(c);

 d.set(695,1);d.set(1,1);d.set(71,0);d.set(267,0);d.set(623,1);d.set(670,0);d.set(672,2);
 float gains[]={.98,.91,.77,.71,.47,.40,.48,.21,.23,.47,0};
 for(int i=0;i<11;i++){d.set(2+i*2,gains[i]);d.set(420+i*9,i==0?2:i==1?1:i%3);}
 d.set(7,.29);d.set(9,-.27);d.set(11,-.22);d.set(13,.3);
 d.set(24,-1);d.set(25,114);d.set(27,123);d.set(42,.065);d.set(43,.04);d.set(422,.12);
 d.set(68,.095);d.set(69,.30);d.set(353,.14);d.set(359,.15);d.set(365,.14);d.set(35,145);d.set(0,.84);
 if(argc==2){
 for(int t=0;t<4;t++){
 q.track={};q.swing=t==2?31:t==0?6:0;
 for(auto&v:e.motion.data)v=0;
 int len=t==3?14:16;
 for(auto&tr:q.track)tr.length=len*4;
 for(int b=0;b<4;b++)for(int s=0;s<len;s++){
 auto hit=[&](int i,float v,int offset=0){auto& h=q.track[i].pattern[b*len+s];h.on=true;h.velocity=v;h.offset=offset;};
 auto at=[&](const char* mask){return strchr(mask,"0123456789abcdef"[s])!=nullptr;};
 bool fill=b==3&&s>=len-(t==2?6:4);
 if(!b&&!s){hit(5,1);hit(9,.93);}
 if(fill){
 int a=len-1-s;
 hit(a>=3?1:a>=1?3:2,a%2?.92:.78);
 if(t==1||t==3)hit(0,.82);
 if(t==2&&a==4)q.track[1].pattern[b*len+s].ratchet=2;
 continue;}
 if(t==0){
 if(at(b%2?"0368a":"078a"))hit(0,s==7?.57:.96);
 if(at("4c"))hit(1,.98,3);
 if(s==11&&b%2)hit(1,.24,7);
 if(!(s%2))hit(s==14&&b==1?5:4,s%4?.45:.76);
 }else if(t==1){
 if(at(b%2?"023678abef":"012689ae"))hit(0,s%2?.66:.95);
 if(at("4c")){hit(1,1);hit(7,.45);}
 if(s%4==0)hit(5,.76);else if(s%2==0)hit(4,.59);
 if(b==2&&s==15)hit(1,.47);
 }else if(t==2){
 if(at(b%2?"05ad":"037a"))hit(0,s==3?.64:1);
 if(s==8){hit(1,1,6);hit(7,.62);}
 if(at("36b"))hit(1,.23,4);
 if(at("0234678abcef"))hit(4,s%4==0?.79:s%2?.31:.51);
 if(s==13)hit(5,.48);
 }else{
 if(at("046a")||(b%2&&s==9))hit(0,s==4?.7:1);
 if(at("38c"))hit(1,s==12?.64:.97);
 if(at("06a")){hit(5,.68);hit(9,.55);}
 if(at("24589c"))hit(4,.51);
 if(s==13)hit(b%2?2:3,.74);
 }
 }
 e.patterns.slots[t]=Patterns::capture(q,e.motion);d.publish(t);
 }
 d.current=k;d.recall(k);d.edit(true);d.process(c);auto v=d.internalSaveState();
 std::ofstream out("drums/beat"+std::to_string(k),std::ios::binary);
 out.write((char*)v.data(),v.size());
 }else{
 std::ifstream in(argv[2],std::ios::binary);std::vector<uint8_t> v((std::istreambuf_iterator<char>(in)),{});
 assert(d.internalLoadState(v.data(),v.size()));d.reset();d.process(c);
 assert(e.acoustic.ready&&e.acoustic.enabled&&!d.getBool(670)&&!d.getBool(71)&&d.get(22)==0&&d.getInt(291)==k+1);
 for(int i=0;i<4;i++){assert(Patterns::apply(e.patterns.slots[i],q,e.motion));for(auto&h:q.track[10].pattern)assert(!h.on);for(auto&v:e.motion.data)assert(!v.load());assert(q.track[0].length==(i==3?56u:64u));}
 d.current=k;d.recall(k);d.edit(true);c.transport.playing=true;
 int n=round(44100.*15*(k==3?56:64)/bpm);
 for(int left=3*n;left>0;left-=256){c.numFrames=std::min(256,left);d.process(c);for(int j=0;j<c.numFrames;j++){fwrite(l+j,4,1,stdout);fwrite(r+j,4,1,stdout);}}
 }
}
