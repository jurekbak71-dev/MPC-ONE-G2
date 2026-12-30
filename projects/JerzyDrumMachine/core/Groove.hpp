#pragma once
#include <array>
#include <algorithm>
#include <cmath>
namespace jerzy {
struct Groove {
 // Shared order with the appended automation controls and the JDP3 trailer.
 enum {Style,Grid,Depth,TimeQ,VelQ,Levels,Accent,Count};
 inline static constexpr int limit[]={7,3,100,100,100,4,100};
 std::array<int,Count> v{0,0,70,0,0,2,0};
 struct Feel {double offset,level;};
 Feel feel(unsigned step,double span,int offset,int swing,double velocity)const{
  // Timing in percent of the selected subdivision. Accent is a percentage
  // of the incoming velocity. Interpolate between grid points on faster tracks.
  static constexpr int shifts[8][8]={
   {},{}, {0,32,0,32,0,32,0,32},{0,46,0,46,0,46,0,46},
   {0,26,6,36,0,24,9,38},{0,18,-7,26,0,21,-4,30},
   {0,-10,5,-12,0,-8,8,-14},{0,12,22,18,0,14,24,20}};
  static constexpr int accents[8][8]={
   {0,-24,-8,-24,0,-24,-8,-24},{},{0,-32,-6,-32,0,-32,-6,-32},
   {0,-40,-8,-32,0,-40,-8,-32},{0,-46,6,-18,-8,-35,8,-24},
   {8,-40,-14,4,-6,-36,6,-20},{4,-20,0,-30,6,-18,0,-28},
   {0,-32,8,-18,0,-28,6,-24}};
  int style=v[Style];
  double unit=v[Grid]==0?span:v[Grid]==1?2.:v[Grid]==2?1.:.5;
  double phase=step*span/unit;
  int i=int(phase)%8,j=(i+1)%8;
  double frac=phase-std::floor(phase);
  double delay=style?((1-frac)*shifts[style][i]+frac*shifts[style][j])*v[Depth]*.01:
                     swing*((i%2)?1-frac:frac);
  double delta=offset*(1-v[TimeQ]*.01)+delay*unit/span;
  constexpr int levels[]={2,4,8,16,32};
  int steps=levels[v[Levels]];
  double level=velocity;
  if(v[VelQ]&&velocity>0){
   double q=std::max(1.,std::round(velocity*steps))/steps;
   level+=(q-velocity)*v[VelQ]*.01;
  }
  level*=1+((1-frac)*accents[style][i]+frac*accents[style][j])*v[Accent]*.0001;
  return {std::clamp(delta,-50.,49.)*.01,std::clamp(level,0.,1.)};
 }
};
}
