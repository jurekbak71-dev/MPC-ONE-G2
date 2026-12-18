#include "magnetic_modules.h"
#include <iostream>
#include <vector>
#include <numeric>
#include <cstdlib>
#include <limits>
using namespace magnetic;
void require(bool b,const char* msg){if(!b){std::cerr<<"FAIL "<<msg<<"\n";std::exit(1);}}
using V=std::vector<float>;
double difference(const V& a,const V& b){double s=0;for(size_t i=0;i<a.size();++i)s+=std::abs(a[i]-b[i]);return s/a.size();}
double rms(const V& a){double s=0;for(float x:a)s+=double(x)*x;return std::sqrt(s/a.size());}
void finite(const V& a){for(float x:a)require(std::isfinite(x)&&std::abs(x)<128,"finite bounded output");}
template<class E,class P> V run(E& e,P p,V a,V b){e.reset();e.process(a.data(),b.data(),a.size(),p);finite(a);finite(b);return a;}
int main(){
 const int N=24000;V a(N),b(N);
 for(float sr:{44100.f,48000.f,96000.f}){
  for(int i=0;i<N;++i){a[i]=.32f*std::sin(2*pi*440*i/sr)+.13f*std::sin(2*pi*7000*i/sr);b[i]=.28f*std::sin(2*pi*700*i/sr);}
  Tape t;t.prepare(sr);TapeParameters tp;
  Doubletrack d;d.prepare(sr);DoubleParameters dp;
  Lofi l;l.prepare(sr);LofiParameters lp;
  require(run(t,tp,a,b)==a,"Tape default bypass exact");require(run(d,dp,a,b)==a,"Double default bypass exact");require(run(l,lp,a,b)==a,"Lo-fi default bypass exact");
  tp.enabled=true;dp.enabled=true;lp.enabled=true;tp.wow=tp.flutter=tp.age=tp.noise=tp.drop=0;
  auto t0=run(t,tp,a,b);require(difference(t0,a)>.005,"tape actual processed signal");
  V prior=t0;
  for(int m=1;m<8;++m){tp.model=m;auto result=run(t,tp,a,b);require(difference(result,prior)>.0005,"distinct machine profiles");prior=std::move(result);}
  tp.model=0;prior=run(t,tp,a,b);
  for(int f=1;f<6;++f){tp.formula=f;auto result=run(t,tp,a,b);require(difference(result,prior)>.0005,"distinct tape formula");prior=std::move(result);}
  tp.formula=0;tp.drive=24;require(difference(run(t,tp,a,b),t0)>.005,"tape drive");
  tp.drive=8;tp.bias=.8f;require(difference(run(t,tp,a,b),t0)>.005,"tape bias");
  tp.bias=0;tp.hyst=1;require(difference(run(t,tp,a,b),t0)>.001,"independent magnetic memory");
  tp.hyst=.5f;tp.comp=1;require(difference(run(t,tp,a,b),t0)>.003,"independent tape compression");
  tp.comp=.5f;tp.speed=0;require(difference(run(t,tp,a,b),t0)>.001,"tape speed tone");
  tp.speed=2;tp.hf=1;require(difference(run(t,tp,a,b),t0)>.005,"HF loss");tp.hf=.12f;
  tp.bump=1;require(difference(run(t,tp,a,b),t0)>.0001,"head bump");
  tp.mix=0;require(run(t,tp,a,b)==a,"tape dry mix");
  dp.wob=dp.drift=dp.depth=0;dp.lag=20;dp.blend=1;dp.width=1;
  V impulse(N,0),zero(N,0);impulse[0]=1;
  auto positive=run(d,dp,impulse,zero);int at=int(.02f*sr+.5f);require(std::abs(positive[at])>.95,"positive lag impulse");
  dp.lag=-20;dp.blend=0;auto negative=run(d,dp,impulse,zero);require(std::abs(negative[at])>.95,"negative lag delays leading deck");
  dp.lag=18;dp.blend=.5f;dp.wob=.3f;dp.depth=.4f;
  auto d0=run(d,dp,a,b);require(difference(d0,a)>.005,"double active");
  for(int m=1;m<7;++m){dp.mode=m;require(difference(run(d,dp,a,b),d0)>.0005,"distinct double mode");}
  dp.mode=1;dp.autoFlange=true;auto sweep=run(d,dp,a,b);dp.autoFlange=false;require(difference(sweep,run(d,dp,a,b))>.001,"auto flange sweep");
  lp.noise=lp.crack=lp.rumble=lp.hum=0;lp.device=0;prior=run(l,lp,a,b);require(difference(prior,a)>.01,"lofi audio processing");
  for(int m=1;m<9;++m){lp.device=m;auto result=run(l,lp,a,b);require(difference(result,prior)>.0005,"distinct device profile");prior=std::move(result);}
  lp.device=5;lp.cab=0;auto cab0=run(l,lp,a,b);lp.cab=3;require(difference(cab0,run(l,lp,a,b))>.0005,"cabinet changes response");
  lp.mono=true;l.reset();auto x=a,y=b;l.process(x.data(),y.data(),N,lp);require(x==y,"mono profile collapses stereo");
  lp.mix=0;require(run(l,lp,a,b)==a,"lofi dry mix");
  std::cout<<"PASS distinct models, tape controls, relative lag, flange, playback profiles and exact bypass at "<<sr<<" Hz\n";
 }
 // Extreme automation, all three modules enabled and varying block length.
 Tape t;t.prepare(48000);Doubletrack d;d.prepare(48000);Lofi l;l.prepare(48000);
 TapeParameters p;DoubleParameters q;LofiParameters z;p.enabled=q.enabled=z.enabled=true;
 p.drive=24;p.bias=1;p.hyst=p.comp=p.drop=p.age=p.noise=p.wow=p.flutter=1;
 q.feedback=.95f;q.depth=q.wob=q.drift=1;q.width=2;q.blend=1;
 z.dist=z.res=z.drive=z.age=z.noise=z.crack=z.rumble=z.hum=z.wow=1;
 RNG rng;float peak=0;size_t total=0;
 for(int k=0;k<2000;++k){const size_t n=std::array<size_t,3>{32,127,512}[k%3];V x(n),y(n);for(size_t j=0;j<n;++j){x[j]=rng.bipolar();y[j]=rng.bipolar();}
  p.model=k%8;p.formula=k%6;p.enabled=k%7!=0;q.mode=k%7;q.lag=float(k%341)-40;q.enabled=k%11!=0;z.device=k%9;z.enabled=k%13!=0;
  t.process(x.data(),y.data(),n,p);d.process(x.data(),y.data(),n,q);l.process(x.data(),y.data(),n,z);
  finite(x);finite(y);for(float v:x)peak=std::max(peak,std::abs(v));total+=n;
 }
 std::cout<<"PASS all three modules combined, extreme automation "<<total<<" samples, peak "<<peak<<"\n";
 // Fresh processing of a static input must be independent of block partition.
 t.reset();p=TapeParameters{};p.enabled=true;auto whole=run(t,p,a,b);t.reset();auto x=a,y=b;
 for(size_t i=0;i<x.size();i+=127)t.process(x.data()+i,y.data()+i,std::min(size_t(127),x.size()-i),p);
 require(x==whole,"tape block partition exact");
 d.reset();q=DoubleParameters{};q.enabled=true;whole=run(d,q,a,b);d.reset();x=a;y=b;
 for(size_t i=0;i<x.size();i+=127)d.process(x.data()+i,y.data()+i,std::min(size_t(127),x.size()-i),q);
 require(x==whole,"double block partition exact");
 l.reset();z=LofiParameters{};z.enabled=true;whole=run(l,z,a,b);l.reset();x=a;y=b;
 for(size_t i=0;i<x.size();i+=127)l.process(x.data()+i,y.data()+i,std::min(size_t(127),x.size()-i),z);
 require(x==whole,"lofi block partition exact");
 std::cout<<"PASS exact block partition invariance (all new modules)\n";
}
