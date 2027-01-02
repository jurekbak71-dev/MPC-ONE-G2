// Original material for the three factory banks. One invocation per song.
#define DRUMLOG_STANDALONE
#include "../plugin/Drumlog.cpp"
#include <iostream>
#include <cassert>
#include <fstream>
#include <cstring>
using namespace jerzy;
struct Score {const char* title;int bpm,steps;const char *bd,*sd,*hat,*metal,*extra;int key,swing;};
static const Score songs[]={
 {"Copper Steps",122,16,"048c","4c","26ae","39e","27af",38,8},
 {"Glass District",114,16,"0368b","4c","02468ace","17ad","0359b",41,16},
 {"Night Ferry",96,16,"079d","4c","02368abef","5e","07ae",36,21},
 {"Relay Race",136,16,"0258be","4ac","024679acef","36b","147ad",43,3},
 {"Tangerine",118,12,"0369","39","124578ab","258","057a",40,6},
 {"Westbound",126,16,"048c","4cf","0234678abce","5b","26aef",33,13},
 {"Loose Change",103,16,"0379a","4c","0134679bcef","28d","03a",39,28},
 {"Polar Arc",129,14,"046a","38c","02468ac","59d","267ac",35,0},
 {"Static Bloom",88,16,"05ab","8","023578abcef","46d","059c",38,12},
 {"Circuit Break",143,16,"0368ad","4c","02456789ace","257bf","02479e",36,0},
 {"Roadhouse",108,16,"078a","4c","02468ace","e","3b",0,6},
 {"Iron Pedal",148,16,"012689ae","4c","02468ace","048c","7f",0,0},
 {"Deep Pocket",86,16,"037a","8","0234678abcef","d","36b",0,31},
 {"Seven Stairs",120,14,"046a","38c","0245689ac","06a","5d",0,0},
 {"Shuffle Club",104,12,"057a","39","0235689b","5b","28",0,0},
 {"Garage Rush",174,16,"0268ae","4c","02468ace","26ae","bf",0,2},
 {"Bayou",94,16,"0369d","4bc","0135689bce","a","27e",0,18},
 {"Freeway",132,16,"048ac","4c","02468ace","e","37b",0,4},
 {"Floor Ritual",113,16,"0358bd","48c","268e","0a","237abef",0,7},
 {"After Hours",76,12,"0268a","39","0123456789ab","5b","28b",0,4},
 {"Oxide Press",138,16,"048c","4ce","26ae","0358bd","1269af",0,0},
 {"Rivet Hall",146,16,"02478ace","49c","0369cf","16bd","03569de",0,0},
 {"Cold Furnace",119,16,"067ac","38e","02578bde","47ad","03689cf",0,7},
 {"Crush Cycle",158,16,"023468ac","4bcf","269ade","157bf","0278abde",0,0},
 {"Shear Force",143,14,"0368b","4ac","124679bd","258b","01679cd",0,0},
 {"Black Conveyor",130,16,"048c","26aef","13579bdf","059d","3478acf",0,11},
 {"Impact Test",165,16,"01246789ce","48c","02468ace","37abef","2459be",0,0},
 {"Pulse Chamber",112,16,"0389b","8","2567abef","149d","0378bef",0,14},
 {"Fracture Line",151,12,"02369b","39","14578ab","257a","0168ab",0,0},
 {"Last Turbine",155,16,"03478bcf","4c","0235689bce","169ae","0134789cde",0,0}
};
int main(int argc,char**argv){
 assert(argc>=3);int id=atoi(argv[1]);assert(id>=0&&id<30);
 const auto& a=songs[id];int k=id%10,N=a.steps;
 bool B=id/10==1,C=id>=20;
 static Drumlog d;d.prepare(44100,256);
 mpc::ProcessContext c;float l[256],r[256];float* outs[]={l,r};
 c.outputs=outs;c.numOutputs=2;c.numFrames=256;c.transport.valid=c.transport.tempoValid=true;c.transport.bpm=a.bpm;
 d.process(c);auto&e=d.engine;auto&q=e.sequencer;
 d.set(1,1);d.set(71,!B);d.set(267,0);d.set(623,1);d.set(670,1);d.set(671,0);d.set(672,2);d.set(673,8);
 d.set(695,B);d.set(696,id/10);d.set(697,k);d.set(701,a.bpm);
 float gains[]={.96f,.80f,.58f,.52f,.27f,.34f,.34f,.30f,.29f,.30f,.52f};
 float pans[]={0,-.04,.26,-.32,-.32,.37,-.44,.15,.45,-.58,.04};
 for(int t=0;t<11;t++){
  d.set(2+t*2,gains[t]*(B&&t>=4?1.38f:1));d.set(3+t*2,pans[t]);
  d.set(420+9*t,(k+2*t)%3);d.set(422+9*t,t==0?.14:t==1?.09:0);
 }
 d.set(0,C?.73:.84);d.set(24,(k%5)-2);d.set(25,B?110:C?70+k*7:80+k*4);
 d.set(26,(k*3)%9-4);d.set(27,85+6*k);d.set(42,B?.065:C?.67+.03*k:.13);d.set(43,B?.1:C?.54:.04);
 d.set(34,k%5-2);d.set(35,90+9*k);d.set(68,B?.085:C?.08:.04);d.set(69,.27);
 d.set(353,B?.14:C?.23:.09);d.set(359,.13);d.set(365,.14);
 if(B)d.set(22,0);
 else{
  d.set(52,C?1:(k%3?2:0));d.set(61,k%7);d.set(62,.65);d.set(63,.77);
  d.set(252,1+k%6);d.set(253,k%2?7.04:.06);d.set(254,.31);d.set(262,.21);
  d.set(54,.08);d.set(55,3+k%3);d.set(57,.11);d.set(59,.001);d.set(60,.12);
  d.set(404,C?.29:.19);d.set(405,(k%2?45.:30.)/a.bpm);d.set(406,.25+.025*k);
  d.set(407,C?.31:.18);d.set(514,k%4);d.set(515,(k+1)%4);
  if(C){
   d.set(22,.74);d.set(70,.14);d.set(349,.43);d.set(355,.42);d.set(409,.61);
   d.set(380,.32);d.set(381,30./a.bpm);d.set(382,.39);d.set(385,.68);
   d.set(36,-8+k*2);d.set(37,175);d.set(38,k-7);d.set(39,180);
  }
 }
 for(int z=0;z<8;z++){
  d.set(654+z,z+1);d.set(662+z,z==1||z==3||z==6?2:1);
  q.track={};q.swing=a.swing;for(auto& t:q.track)t.length=2*N;
  for(auto&v:e.motion.data)v=0;
  bool intro=z==0,build=z==2,hook=z==3||z==6,breakdown=z==4,exit=z==7;
  for(int j=0;j<2*N;j++){
   int s=j%N,b=j/N;
   auto at=[&](const char* mask){return strchr(mask,"0123456789abcdef"[s])!=nullptr;};
   auto hit=[&](int t,float vel,int off=0,int rat=1){
    auto&h=q.track[t].pattern[j];h.on=true;h.velocity=std::min(1.f,vel);h.offset=off;h.ratchet=rat;
    if(rat>1)h.ramp=-36;
   };
   auto lock=[&](int t,int lane,float value){e.motion.write(t,lane,j,Motion::norm(t,lane,value));};
   bool fill=b&&s>=N-(build?6:4)&&(z==2||z==5||z==6);
   if(exit&&b){if(!s){hit(0,1);hit(7,.94);hit(5,.76);if(C)hit(10,.87);}continue;}
   if(z==5&&!b&&s<3)continue;
   if(at(a.bd)&&(!intro||b||!(s%4))&&(!breakdown||!s||s==N/2))hit(0,s%4?.78:.99);
   if((hook||z==5)&&b&&s==N-2)hit(0,.88);
   if(at(a.sd)&&(!intro||b)&&(!breakdown||b))hit(1,.96,B?3:0);
   if(at(a.hat)&&(!breakdown||s%3==0)&&!fill)hit(4,(s%4==0?.78:s%2?.34:.53)+(hook?.09:0),B?(j+k)%5-2:0);
   if(!s&&!b&&(hook||z==1||exit)){hit(5,.77);hit(7,.94);}
   if(B){
    if(at(a.metal)&&!fill)hit(5,hook?.68:.47);
    if(at(a.extra))hit(k==8||breakdown?2:1,k==8?.63:.24,6);
    if(intro&&!b&&s%4==0)hit(6,.63);
    if(z==5&&s%4==2)hit(3,.69);
    if(hook&&s%4==0)hit(9,.59);
    if(k==4&&s%3==2)hit(8,.42);
   }else if(C){
    if(at(a.metal)||((j+2*k)%5==0&&hook))hit(6,.57+.08*(s%4),0,build&&b?3:1);
    if(at(a.extra)||breakdown){
     hit(10,breakdown?.48:.76,0,z==6&&s%3==0?2:1);
     lock(10,30,.25+.68*((j*7+k*3+z)%17)/16.f);
     lock(10,31,.38+.56*((j+k)%6)/5.f);
     lock(10,29,breakdown?.26:build?.025+.012*s:.035+.015*(k%5));
     lock(10,10,.34+.6*((j+z)%7)/6.f);
     lock(10,3,.65*std::sin((j+z)*1.3));
    }
    if(!intro&&((j+k)%7==0||hook&&s%4==2))hit(8,.76);
    if(hook&&at(a.sd))hit(7,.84);
    if(s%4==0){lock(0,4,.45+.5*(s+z)/(N+7.));lock(6,0,(j*7+k)%23-11);}
    if(z==5&&s%2==1)hit(2,.66);
   }else{
    if(at(a.metal))hit(6,.51);if(hook&&at(a.sd))hit(7,.62);
    if(at(a.extra)||((j+k)%7==0&&hook)){
     int scale[]={0,3,7,10,12,7,5,3};
     hit(10,.66);lock(10,23,a.key+scale[(j+k+b+z)%8]+(breakdown?12:0));
     lock(10,35,.23+.43*(s+1)/N);lock(10,24,.04+.24*(s+1)/N);lock(10,29,breakdown?.37:.11);
    }
    if(z&&s==N-2)hit(5,.53);if((j+z+k)%7==0)hit(8,.46);
   }
   if(fill){hit(s<N-3?1:s<N-1?3:2,.62+.09*(s%4),0,(C||k==1)&&s==N-2?2:1);}
   if(C&&build&&b&&s==N-1)for(auto&t:q.track)t.pattern[j].on=false;
  }
  e.patterns.slots[z]=Patterns::capture(q,e.motion);d.publish(z);
 }
 d.recall(0);d.edit(true);d.process(c);
 auto v=d.internalSaveState();
 auto code=SongDisk::name(id);
 d.captureFile(*d.disk.data,a.bpm);assert(d.disk.data->save(std::string(argv[2])+"/"+code));
 std::ofstream out("factory/"+code+".chunk",std::ios::binary);
 out.write((char*)v.data(),v.size());
 std::cout<<id<<" "<<a.bpm<<" "<<N<<" "<<a.title<<"\n";
}
