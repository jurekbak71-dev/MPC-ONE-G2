#include "echo_core.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>
#include <array>
#include <chrono>
using namespace magnetic;
static void check(bool cond,const char* msg){if(!cond){std::cerr<<"FAIL "<<msg<<"\n";std::exit(1);}}
static bool near(float a,float b,float tol=1e-4f){return std::abs(a-b)<=tol;}
static EchoParameters cleanParams(){
 EchoParameters p;p.timeMs=20;p.mix=1;p.feedback=0;p.mechanics=0;p.hfLoss=0;p.age=0;p.noise=0;p.inertia=0;p.speed=1;
 for(int h=0;h<4;++h){p.heads[h]={1,0,float(h+1),1,true,false};}
 return p;
}
int main(){
 constexpr int N=10000;std::vector<float> l(N),r(N),ol(N),orr(N);l[0]=r[0]=.4f;
 for(float sr:{44100.f,48000.f,96000.f}){
  Echo e;e.prepare(sr);auto p=cleanParams();
  e.process(l.data(),r.data(),ol.data(),orr.data(),N,p);
  for(int h=1;h<=4;++h){int at=int(sr*.02f*h+.5f);check(near(ol[at],.1f,2e-3f),"all four independent head impulse positions");check(near(orr[at],.1f,2e-3f),"stereo head timing");}
  check(near(ol[0],0),"no immediate wet impulse");
  p.heads[1].enabled=false;p.heads[2].invert=true;p.heads[3].pan=1;
  e.reset();e.process(l.data(),r.data(),ol.data(),orr.data(),N,p);
  int d=int(sr*.02f+.5f);
  check(near(ol[2*d],0),"head 2 off");
  check(ol[3*d]<-.1f,"head 3 inverted");
  check(near(ol[4*d],0)&&orr[4*d]>.1f,"head 4 hard right");
  p=cleanParams();p.enabled=false;e.reset();e.process(l.data(),r.data(),ol.data(),orr.data(),N,p);
  check(ol==l&&orr==r,"true bypass on reset");
  p=cleanParams();p.sync=true;p.division=0;for(int h=1;h<4;++h)p.heads[h].enabled=false;
  e.reset();e.process(l.data(),r.data(),ol.data(),orr.data(),N,p,240.0);
  const int at=int(sr*.0625f+.5f);if(at<N)check(std::abs(ol[at])>.15f,"BPM 1/16 at 240");
  std::cout<<"PASS impulse/head on-off/polarity/pan/bypass/sync at "<<sr<<" Hz\n";
 }
 Echo e;e.prepare(48000);
 auto p=cleanParams();for(int i=1;i<4;++i)p.heads[i].enabled=false;
 p.feedback=.8f;e.process(l.data(),r.data(),ol.data(),orr.data(),N,p);check(std::abs(ol[1920])>.01f,"audible second repeat");
 p.heads[0].send=0;e.reset();e.process(l.data(),r.data(),ol.data(),orr.data(),N,p);
 check(near(ol[1920],0),"zero feedback send removes repeat");
 p=cleanParams();p.heads[0].position=.5f;for(int i=1;i<4;++i)p.heads[i].enabled=false;e.reset();
 e.process(l.data(),r.data(),ol.data(),orr.data(),N,p);check(std::abs(ol[480])>.35f,"independent head position");
 p=cleanParams();p.speed=2;for(int i=1;i<4;++i)p.heads[i].enabled=false;e.reset();e.process(l.data(),r.data(),ol.data(),orr.data(),N,p);check(std::abs(ol[480])>.35f,"motor speed changes delay");
 p=cleanParams();p.stop=true;e.reset();e.process(l.data(),r.data(),ol.data(),orr.data(),N,p);check(near(e.telemetry().motor,0)&&near(e.telemetry().wetPeak,0),"stop motor");
 p.stop=false;e.process(l.data(),r.data(),ol.data(),orr.data(),N,p);check(e.telemetry().motor>.9f,"motor restarts with inertia");
 p=cleanParams();p.freeze=true;e.reset();e.process(l.data(),r.data(),ol.data(),orr.data(),N,p);check(near(e.telemetry().wetPeak,0),"freeze gates new recording input");
 p.freeze=false;p.feedback=1.2f;p.oscillate=true;p.mechanics=1;p.wow=1;p.flutter=1;p.age=1;p.slip=1;p.splice=1;p.noise=1;
 e.reset();std::array<float,512> a{},b{},x{},y{};a[0]=1;b[0]=-.5f;
 const auto start=std::chrono::steady_clock::now();std::uint64_t total=0;float peak=0;
 for(int block=0;block<3000;++block) {
   int n=std::array<int,3>{32,128,512}[block%3];p.timeMs=20.f+float(block%200)*5.5f;
   p.freeze=block%200>=130;p.stop=block%700>=620;p.heads[block%4].enabled=block%9!=0;
   e.process(a.data(),b.data(),x.data(),y.data(),n,p);
   for(int i=0;i<n;++i){check(std::isfinite(x[i])&&std::isfinite(y[i]),"extreme output finite");peak=std::max({peak,std::abs(x[i]),std::abs(y[i])});}
   a.fill(0);b.fill(0);total+=n;
 }
 check(peak<=4.1f,"bounded high feedback at unity output");
 auto seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
 std::cout<<"PASS feedback send / speed / stop / freeze / extreme automation "<<total<<" samples, peak="<<peak<<", local wall="<<seconds<<" s (not MPC CPU)\n";
 p=cleanParams();p.timeMs=std::numeric_limits<float>::quiet_NaN();p.speed=std::numeric_limits<float>::infinity();p.heads[0].position=std::numeric_limits<float>::quiet_NaN();
 l[0]=std::numeric_limits<float>::infinity();e.reset();e.process(l.data(),r.data(),ol.data(),orr.data(),N,p);for(auto z:ol)check(std::isfinite(z),"non-finite defense");
 // In-place equivalence for fresh independent instances.
 l[0]=.4f;p=cleanParams();Echo a1,a2;a1.prepare(48000);a2.prepare(48000);auto il=l,ir=r;
 a1.process(l.data(),r.data(),ol.data(),orr.data(),N,p);a2.process(il.data(),ir.data(),il.data(),ir.data(),N,p);
 check(il==ol&&ir==orr,"in-place exactly equivalent");
 // block invariance, no automation.
 e.reset();std::vector<float> zl(N),zr(N);for(int at=0;at<N;at+=127){auto n=std::min(127,N-at);e.process(l.data()+at,r.data()+at,zl.data()+at,zr.data()+at,n,p);}
 check(zl==ol&&zr==orr,"block split exact equivalent");
 std::cout<<"PASS finite input defense / in-place / block-size invariance\n";
}
