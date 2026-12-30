#pragma once
#include "Motion.hpp"
namespace jerzy {
struct LaneGroups {
 enum {All,Drums,Sample,Mix,Filter,Delay,Reverb,Multi,Mod,Master,Active,Count};
 inline static constexpr const char* names[]={"All","Drums","Sample","Mix","Filter","Delay","Reverb","Multi","Mod","Master","Active"};
 struct List {
  unsigned keys[Motion::count]{},size=0;
  int find(unsigned k)const{for(unsigned i=0;i<size;i++)if(keys[i]==k)return int(i);return -1;}
 };
 static bool belongs(unsigned g,unsigned k){
  switch(g){
   case Drums:return k<2||k==4||k==6||k==7||k==9||k==10;
   case Sample:return k<2||k==5||k==6||k==7||k==9||k==10;
   case Mix:return k==2||k==3||k==8;
   case Filter:return k>=11&&k<=13;
   case Delay:return k>=14&&k<=19;
   case Reverb:return k>=20&&k<=22;
   case Multi:return k>=23&&k<=34;
   case Mod:return k>=35&&k<44;
   case Master:return k>=44;
   default:return true;
  }
 }
 static List list(const Motion& m,unsigned t,unsigned g,bool allParts=false){
  List l;
  for(unsigned k=0;k<Motion::count;k++){
   if(!belongs(g,k)||(!allParts&&!Motion::valid(t,k)))continue;
   if(g==Active){
    unsigned s=0;while(s<64&&!m.get(t,k,s))s++;
    if(s==64)continue;
   }
   l.keys[l.size++]=k;
  }
  return l;
 }
 static bool available(unsigned t,unsigned g){
  if(g==Multi||g==Mod)return t==10;
  if(g==Sample)return t==8||t==9;
  return g!=Drums||t<8;
 }
};
}
