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
 Motion m;Patterns p,q;t.length=64;t.pattern[63].on=true;m.data[255]=82;
 m.write(10,Motion::multi,63,1);m.write(3,Motion::master,0,0);
 p.slot=15;p.save(s,m);assert(p.writeFile("test-roundtrip.jdp"));
 Patterns::clear(s,m,11);assert(!t.pattern[63].on&&m.data[255]==0);
 assert(q.readFile("test-roundtrip.jdp")&&q.slot==15);q.recall(s,m);
 assert(t.pattern[63].on&&m.data[255]==82&&t.length==64);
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
