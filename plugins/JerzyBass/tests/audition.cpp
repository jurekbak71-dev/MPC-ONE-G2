#include "../src/JerzyBass.cpp"
#include <cassert>
#include <cstdio>
#include <vector>
#include <numeric>
#include <fstream>
static std::vector<float> render(int prog,int rate=44100,int note=28,int vel=95,int changed=-1,float value=0){
  JerzyBass b;b.setProgram(prog);if(changed>=0)b.set(changed,value);b.prepare(rate,128);
  std::vector<float> out(rate*2),r(128),l(128);
  for(int pos=0;pos<(int)out.size();pos+=128){
    int n=std::min(128,(int)out.size()-pos);float* chans[]={l.data(),r.data()};
    mpc::MidiEvent ev[2];int count=0;
    if(pos==0)ev[count++]=mpc::MidiEvent::noteOn(0,note,vel,17);
    if(pos<=rate/2&&rate/2<pos+n)ev[count++]=mpc::MidiEvent::noteOff(0,note,rate/2-pos);
    mpc::ProcessContext c;c.outputs=chans;c.numOutputs=2;c.numFrames=n;c.numMidiEvents=count;c.midi=ev;c.sampleRate=rate;b.process(c);
    for(int i=0;i<n;++i){assert(std::isfinite(l[i]));assert(std::abs(l[i])<1);assert(l[i]==r[i]);out[pos+i]=l[i];}
  }
  for(int i=0;i<17;++i)assert(out[i]==0);
  return out;
}
static float rms(const std::vector<float>&v,int a,int b){double s=0;for(int i=a;i<b;++i)s+=v[i]*v[i];return std::sqrt(s/(b-a));}
static float diff(const std::vector<float>&a,const std::vector<float>&b){double s=0;for(unsigned i=0;i<a.size();++i){float d=a[i]-b[i];s+=d*d;}return std::sqrt(s/a.size());}
int main(){
  std::vector<float> last;
  std::ofstream f("demo.raw",std::ios::binary);
  for(int p=0;p<6;++p){
    auto a=render(p);
    auto b=render(p,48000);
    assert(rms(a,1000,10000)>.002f);assert(rms(b,1000,10000)>.002f);
    assert(rms(a,80000,88000)<.002f);
    if(p)assert(diff(a,last)>.002f);
    last=a;
    printf("Preset %d: RMS %.5f, tail %.7f at 44.1 kHz; 48 kHz PASS\n",p,rms(a,1000,10000),rms(a,80000,88000));
    for(int n:{28,40,52}){auto d=render(p,44100,n);f.write(reinterpret_cast<char*>(d.data()), d.size()*sizeof(float));}
  }
  assert(rms(render(0,44100,28,125),1000,10000)>rms(render(0,44100,28,30),1000,10000));
  float lastRms=0;
  for(int vel:{25,50,80,110,127}){
    float r=rms(render(0,44100,28,vel),1000,10000);
    printf("Velocity %d RMS %.6f\n",vel,r);
    assert(r>lastRms);lastRms=r;
  }
  assert(rms(render(0,44100,28,127),1000,10000)>4*rms(render(0,44100,28,25),1000,10000));
  auto a=render(0);
  for(auto [param,val]:std::vector<std::pair<int,float>>{{0,.2f},{1,1},{2,2},{3,.1f},{4,1},{5,.1f},{6,.05f},{7,15},{8,1},{11,.9f},{12,.9f},{13,2},{14,10},{15,10},{16,0},{17,0},{18,0},{20,1}}){
    float d=diff(a,render(0,44100,28,95,param,val));printf("Param %d changed signal RMS %.6f\n",param,d);assert(d>0.00005f);
  }
  printf("PASS: sample-offset, six presets, 18 parameter audio-response tests, velocity, stereo, 44.1/48 kHz, finite, no clipping and release.\n");
}
