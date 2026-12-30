#include "../core/Patterns.hpp"
#include <cassert>
#include <vector>
using namespace jerzy;
int main(){
 Sequencer s;s.prepare(48000);
 auto& t=s.track[0];t.pattern[0].on=true;
 auto run=[&](int limit){
  s.start();std::vector<int> hits;
  for(int i=0;i<=limit;i++)s.process([&](unsigned p,unsigned,float){if(!p)hits.push_back(i);});
  return hits;
 };
 t.length=3;
 assert((run(96000)==std::vector<int>{0,18000,36000,54000,72000,90000}));
 t.poly=false;assert(run(96000).back()==96000);
 t.poly=true;t.length=1;t.triplet=true;assert(run(4000).back()==4000);
 t.triplet=false;t.rate=2;assert(run(3000).back()==3000);
 t.rate=0;assert(run(12000).back()==12000);
 t.rate=1;t.pattern[0].offset=25;t.pattern[0].ratchet=3;
 assert((run(5900)==std::vector<int>{1500,3500,5500}));
 t.pattern[0].ratchet=1;t.pattern[0].offset=0;t.pattern[0].alternate=2;
 assert((run(12000)==std::vector<int>{6000}));
 t.pattern[0].alternate=0;t.length=2;t.pattern[1].on=true;s.swing=25;
 assert(run(8000).back()==7500);
 auto& v=t.groove.v;
 v={3,0,100,0,0,2,0};assert(run(9000).back()==8760);
 v={2,0,50,0,0,2,0};assert(run(9000).back()==6960);
 v={1,0,100,50,100,1,0};t.pattern[1].offset=20;t.pattern[1].velocity=.69f;
 assert(run(9000).back()==6600);
 float vel=0;s.start();for(int j=0;j<8000;j++)s.process([&](unsigned p,unsigned k,float x){if(!p&&k==1)vel=x;});
 assert(std::abs(vel-.75f)<.00001f&&t.pattern[1].velocity==.69f);
 v={3,0,100,100,100,1,100};auto feel=t.groove.feel(1,1,20,0,.69);
 assert(std::abs(feel.level-.45)<1e-6&&std::abs(feel.offset-.46)<1e-6);
 for(int i=0;i<8;i++)for(int grid=0;grid<4;grid++)for(double span:{.5,1.,2.,2./3.}){
  v[0]=i;v[1]=grid;double prev=-1;
  for(int j=0;j<64;j++){
   auto f=t.groove.feel(j,span,j%2?-50:49,49,.92);
   assert(j+f.offset>prev&&f.level>=0&&f.level<=1);prev=j+f.offset;
  }
 }
 Motion m;Patterns p,q;t.length=64;t.pattern[63].on=true;m.data[255]=82;
 m.write(10,Motion::multi,63,1);m.write(3,Motion::master,0,0);
 p.slot=15;p.save(s,m);assert(p.writeFile("test-roundtrip.jdp"));
 Patterns::clear(s,m,11);assert(!t.pattern[63].on&&m.data[255]==0);
 assert(q.readFile("test-roundtrip.jdp")&&q.slot==15);q.recall(s,m);
 assert(t.pattern[63].on&&m.data[255]==82&&t.length==64);
 assert(v[0]==7&&v[1]==3&&v[4]==100);
 auto* prev=std::fopen("v2.jdp","wb");assert(prev);std::fwrite("JDP2",1,4,prev);std::fputc(15,prev);
 for(int j=0;j<16;j++)std::fwrite(p.slots[j].data(),1,Patterns::v2Size,prev);
 std::fclose(prev);assert(q.readFile("v2.jdp"));q.recall(s,m);
 assert(v==Groove{}.v&&s.swing==25&&t.pattern[63].on);std::remove("v2.jdp");
 assert(m.get(10,Motion::multi,63)==255&&m.get(0,Motion::master,0)==1);
 auto* old=std::fopen("old.jdp","wb");assert(old);
 std::fwrite("JDP1",1,4,old);std::fputc(15,old);
 for(int j=0;j<16;j++)std::fwrite(p.slots[j].data(),1,Patterns::legacySize,old);
 std::fclose(old);assert(q.readFile("old.jdp"));q.recall(s,m);
 assert(m.data[255]==82&&!m.get(10,Motion::multi,63));std::remove("old.jdp");
 std::vector<uint8_t> v1(1+11*256);v1[0]=1;v1.back()=77;
 Motion legacy;legacy.load(v1.data(),v1.size());assert(legacy.get(10,3,63)==77);
 assert(!q.clearOrUndo(s,m,0));assert(!t.pattern[63].on&&m.data[255]==0);
 assert(q.clearOrUndo(s,m,0));assert(t.pattern[63].on&&m.data[255]==82);
 assert(!q.clearOrUndo(s,m,11));t.pattern[3].on=true;
 assert(!q.clearOrUndo(s,m,11));assert(q.clearOrUndo(s,m,11)&&t.pattern[3].on&&!t.pattern[63].on);
 std::remove("test-roundtrip.jdp");
}
