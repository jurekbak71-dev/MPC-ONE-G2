// Original Drumlog rock arrangements. Compile with launcher/rgb.cpp and the SDK headers.
#define DRUMLOG_STANDALONE
#include "../plugin/Drumlog.cpp"
#include <fstream>
#include <cassert>
#include <cstring>
using namespace jerzy;
int main(int argc,char**argv){
 assert(argc>=2);
 const int k=std::atoi(argv[1]);assert(k>=0&&k<4);
 const int tempos[]={112,142,105,92},beats=k==2?14:16,N=4*beats;
 float bpm=tempos[k];
 static Drumlog d;d.prepare(44100,256);
 auto&e=d.engine;auto&q=e.sequencer;
 mpc::ProcessContext c;float l[256],r[256];float* outs[]={l,r};
 c.outputs=outs;c.numOutputs=2;c.numFrames=256;c.transport.valid=c.transport.tempoValid=true;c.transport.bpm=bpm;
 d.process(c);
 const int chain[]={1,2,3,4,2,5,4,6};
 if(argc==2){
 d.set(1,1);d.set(71,1);d.set(267,0);d.set(72,0);d.set(623,1);
 d.set(670,1);d.set(671,0);d.set(672,2);d.set(673,8);
 for(int j=0;j<8;j++){d.set(654+j,chain[j]);d.set(662+j,j==1||j==6?2:1);}
 const float gain[]={.95,.80,.56,.58,.29,.45,.28,.31,.29,.34,.82};
 const float pan[]={0,-.05,0,.32,-.34,.34,-.45,.14,.42,-.50,.08};
 for(int i=0;i<11;i++){d.set(2+i*2,gain[i]);d.set(3+i*2,pan[i]);d.set(420+9*i,(k+i)%3);}
 d.set(24,k==1?3:k==3?-3:0);d.set(25,k==1?60:k==3?124:87);
 d.set(26,k==0?1:k==1?4:k==2?2:-3);d.set(27,k==3?158:105);
 d.set(42,.32);d.set(43,.18);d.set(422,.36);d.set(431,.25);
 d.set(29,134);d.set(35,184);d.set(349,.16);d.set(353,k==3?.29:.16);
 d.set(361,.19);d.set(371,.1);d.set(377,.21);
 d.set(52,2);d.set(252,k==0?5:k==1?4:k==2?6:1);
 d.set(253,7.02);d.set(254,.38);d.set(256,.53);d.set(257,.19);d.set(262,.21);
 d.set(59,.001);d.set(260,.058);d.set(409,k==3?.67:k==2?.21:.44);
 d.set(404,k==2?.23:.07);d.set(405,45/bpm);d.set(406,.26);d.set(407,k==3?.32:.12);d.set(514,3);
 d.set(0,.84);
 int roots[]={45,40,47,38};
 int prog[][4]={{0,0,5,7},{0,3,0,10},{0,-2,-5,3},{0,0,3,5}};
 int chorus[][4]={{5,7,0,-2},{3,10,5,0},{-5,3,0,-2},{8,5,3,0}};
 const char* riffs[]={"0..735.0..5.3.75","000.0.3.00.5.31.","0.7.3.0.5.3.72","0...3.5...0..6.5"};
 const char* kicks[]={"038a","02368ab","0369b","06a"};
 for(int section=0;section<6;section++){
  q.track={};q.swing=k==3?21:k==0?8:0;
  for(auto&t:q.track)t.length=N;
  for(auto&x:e.motion.data)x=0;
  for(int j=0;j<N;j++){
   int s=j%beats,b=j/beats;bool hook=section==3,bridge=section==4,intro=section==0,outro=section==5;
   int root=roots[k]+(hook?chorus[k][b]:bridge?5-b*2:prog[k][b]);
   bool fill=(b==3&&s>=beats-(section==2?8:4))||(bridge&&b==1&&s>=8);
   bool last=outro&&b==3;
   auto hit=[&](int i,float v,int offset=0){auto& h=q.track[i].pattern[j];h.on=true;h.velocity=v;h.offset=offset;};
   auto lock=[&](int t,int lane,float v){e.motion.write(t,lane,j,Motion::norm(t,lane,v));};
   if(last&&s>0)continue;
   if(last)root=roots[k];
   if(last||(!s&&(!b||hook||section==2||b==2))){hit(5,.96);hit(9,.88);lock(5,1,260);}
   if(!(intro&&b<2)&&!last){
    bool sn=k==2?(s==4||s==10):bridge?(s==8):(s==4||s==12);
    if(fill){
     int drum=s<beats-4?1:s<beats-2?3:2;
     hit(drum,s%2?.61:.95);if(drum==2)lock(2,0,s%2?3:6);
     if(section==2&&s==beats-2)q.track[drum].pattern[j].ratchet=2;
    }else{
     if(sn){hit(1,.93,k==1?-2:4);if(hook||k==1)hit(7,.63);}
     else if((s==3||s==beats-3)&&b%2)hit(1,.25,6);
     if(s%2==0&&(!bridge||s%4==0)){hit(4,s%4?.44:.75,(b+s)%5-2);}
     if(s==beats-2&&b%2==0){hit(5,.6);lock(5,1,67);}
     if(k==2&&(s==0||s==6||s==10))hit(8,.59);
     if(k==1&&hook&&s%2)hit(4,.33);
    }
   }else if(!last&&k==0&&s%4==0)hit(6,.56);
   if(last||(!fill&&(!(intro&&b<2)||k==1)&&
     (strchr(kicks[k],"0123456789abcdef"[s])||(hook&&s==beats-2)||(b%2&&s==beats-1))))hit(0,s==0?1:.84);
   if(fill&&!last)continue;
   char digit=riffs[k][s];
   if(hook||bridge)digit=(s==0||s==8||(!bridge&&(s==6||s==beats-2)))?'0':'.';
   if(intro&&b==0&&s>7&&k!=1)digit='.';
   if(outro&&b==2)digit=s%4==0?'0':'.';
   if(digit=='.')continue;
   int pitch=root+digit-'0';
   bool longNote=hook||bridge||last||s==0;
   hit(10,s%2?.65:.94);
   lock(10,23,pitch);lock(10,29,last?.78:longNote?(k==3?.32:.19):k==1?.036:.085);
   lock(10,35,(hook?.64:bridge?.35:.47)+.035*b+(s%4==0?.04:0));
   lock(10,33,k==2&&b==3?12.03:7.02);
   if((!intro||b>=2)&&s%2==0){
    int bass=pitch-12;while(bass<32)bass+=12;
    hit(2,.76);lock(2,0,bass-43.35);lock(2,1,last?380:longNote?156:71);
   }
  }
  e.patterns.slots[section]=Patterns::capture(q,e.motion);d.publish(section);
 }
 d.recall(0);d.edit(true);d.process(c);auto v=d.internalSaveState();
 std::ofstream out("Rock"+std::to_string(k+1)+".jds",std::ios::binary);
 out.write((char*)&bpm,4);out.write((char*)v.data(),v.size());
 }else{
 std::ifstream in(argv[2],std::ios::binary);std::vector<uint8_t> v((std::istreambuf_iterator<char>(in)),{});
 assert(d.internalLoadState(v.data(),v.size()));d.reset();d.process(c);
 assert(d.getBool(670)&&d.getBool(71)&&d.getBool(1));
 c.transport.playing=true;int seen=0,prev=-1,passes=0;
 long total=0,end=std::lround(44100.*15*N*10/bpm);
 while(total<end+44100*3){
  d.process(c);
  if(d.pos>=0){
   if(prev!=d.pos){assert(d.pos==seen);prev=d.pos;seen++;passes=0;}
   assert(d.current==chain[d.pos]-1);assert(q.track[0].length==unsigned(N));
   if(d.pass!=passes){assert(d.pass==passes+1);passes++;}
  }else assert(std::abs(total-end)<257||total>end);
  for(int i=0;i<256;i++){assert(std::isfinite(l[i]+r[i]));fwrite(l+i,4,1,stdout);fwrite(r+i,4,1,stdout);}
  total+=256;
 }
 assert(d.finished&&seen==8);fprintf(stderr,"song %d OK 8 positions %ld samples\n",k+1,total);
 }
}
