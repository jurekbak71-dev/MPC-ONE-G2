#include "../core/Voice.hpp"
#include <iostream>
#include <cmath>
int main() {
 int passed=0;
 for(int sr: {44100,48000,96000}) for(int kind=0;kind<4;++kind){
  jerzy::Voice v; v.prepare(sr); v.trigger(kind,0.8,100,0.05);
  double early=0,late=0;
  for(int i=0;i<sr;++i){
   double x=v.process();
   if(!std::isfinite(x)||std::abs(x)>0.801) return 1;
   if(i<sr/20) early+=x*x;
   if(i>=sr*9/10) late+=x*x;
  }
  if(early<0.01||late>early*1e-8) return 2;
  ++passed;
 }
 std::cout<<passed<<" voice cases passed\n";
}
