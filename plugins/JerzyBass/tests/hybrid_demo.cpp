#ifndef BASS_SOURCE
#define BASS_SOURCE "../src/JerzyBass.cpp"
#endif
#include BASS_SOURCE
#include <cassert>
#include <fstream>
#include <cstdio>
static constexpr int SR=44100;
void render(int style,int technique,const char* path) {
    JerzyBass b;b.setProgram(technique==1?1:0);b.set(32,style);b.set(31,2);b.set(33,4);
    b.set(34,.78f);b.set(35,.7f);b.set(37,.27f);b.set(39,.83f);b.set(42,technique);
    b.set(43,style==1?108:124);b.set(45,0);b.set(44,1);b.prepare(SR,128);
    std::ofstream f(path,std::ios::binary);double energy=0,peak=0;int samples=int(SR*(16*60./(style==1?108:124)+.7));
    for(int pos=0;pos<samples;pos+=128){float l[128],r[128];float* chans[]={l,r};mpc::ProcessContext c;c.outputs=chans;c.numOutputs=2;c.numFrames=std::min(128,samples-pos);c.sampleRate=SR;b.process(c);
        for(int i=0;i<c.numFrames;++i){assert(std::isfinite(l[i]));assert(std::abs(l[i])<1);energy+=l[i]*l[i];peak=std::max(peak,double(std::abs(l[i])));}
        f.write(reinterpret_cast<char*>(l),c.numFrames*sizeof(float));
    }
    assert(energy/samples>1e-6);printf("%s: %.2fs RMS %.6f peak %.4f\n",path,samples/double(SR),std::sqrt(energy/samples),peak);
}
int main(){render(0,1,"rock_pick.raw");render(1,0,"funk_finger.raw");}
