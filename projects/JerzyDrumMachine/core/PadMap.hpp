#pragma once
#include <array>
#include <algorithm>
#include <cstdio>
namespace jerzy {
struct PadMap {
 using Keys=std::array<int,16>;
 inline static constexpr Keys g2{72,74,76,77,79,81,83,84,86,88,89,91,93,95,96,98};
 Keys saved=g2,stage{};
 int layout=0,next=-1;
 void begin(){next=0;}
 void cancel(){next=-1;}
 bool learn(int note){
  if(next<0||note<0||note>127)return false;
  if(std::find(stage.begin(),stage.begin()+next,note)!=stage.begin()+next)return false;
  stage[next++]=note;
  if(next!=16)return false;
  saved=stage;layout=2;cancel();return true;
 }
 int index(int note)const{
  if(layout==0)return note>=36&&note<52?note-36:-1;
  auto& v=layout==1?g2:saved;
  auto hit=std::find(v.begin(),v.end(),note);
  return hit==v.end()?-1:int(hit-v.begin());
 }
 bool save()const{
  auto* f=std::fopen("PadMap.tmp","wb");if(!f)return false;
  bool ok=std::fputc(layout,f)!=EOF;
  for(int n:saved)ok=ok&&std::fputc(n,f)!=EOF;
  if(std::fclose(f)||!ok||std::rename("PadMap.tmp","PadMap.bin")){std::remove("PadMap.tmp");return false;}
  return true;
 }
 void load(){
  auto* f=std::fopen("PadMap.bin","rb");if(!f)return;
  int id=std::fgetc(f);PadMap fresh;fresh.begin();bool complete=false;
  for(int i=0;i<16;++i)complete=fresh.learn(std::fgetc(f));
  std::fclose(f);if(complete&&id>=0&&id<3){saved=fresh.saved;layout=id;}
 }
};
}
