#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
namespace jerzy {
struct Effects {
 float delay=0,time=.25f,feedback=.35f,reverb=0,room=.55f,drive=0;
 struct Ring{
  std::vector<float> buf;
  unsigned pos=0,valid=0;
  void init(unsigned n){buf.assign(n,0);pos=valid=0;}
  float read(unsigned n)const{return n>valid?0:buf[(pos+buf.size()-n)%buf.size()];}
  void write(float x){buf[pos]=x;if(++pos==buf.size())pos=0;if(valid<buf.size())++valid;}
 } dl,dr,tails[4];
 unsigned rate=0;
 void prepare(unsigned sr){
  rate=sr;dl.init(sr+1);dr.init(sr+1);
  const double times[]={.0297,.0371,.0411,.0437};
  for(int i=0;i<4;i++)tails[i].init(unsigned(sr*times[i]));
 }
 void reset(){dl.valid=dr.valid=0;for(auto& t:tails)t.valid=0;}
 void process(float& l,float& r){
  if(!rate)return;
  unsigned n=std::clamp(unsigned(time*rate),1u,rate);
  float a=dl.read(n),b=dr.read(n);
  dl.write(l+b*feedback);dr.write(r+a*feedback);
  l+=a*delay;r+=b*delay;
  float x[4],sum=0;
  for(int i=0;i<4;i++){x[i]=tails[i].read(tails[i].buf.size());sum+=x[i];}
  for(int i=0;i<4;i++)tails[i].write(.25f*(i%2?r:l)+(.35f+.62f*room)*(.5f*sum-x[i]));
  l+=reverb*(x[0]+x[2]);r+=reverb*(x[1]+x[3]);
  l*=1+drive*6;r*=1+drive*6;
 }
};
}
