#include "../src/ModalString.h"
#include <cassert>
#include <cstdio>
#include <cmath>
double run(float freq,bool muted,float target){
    jb::ModalString s;s.tune(82.4069f,44100,.42f,.18f,.7f,.8f,muted);
    double e=0;
    for(int i=0;i<44100;i++){
        float x=i<22050?std::sin(2*jb::ModalString::pi*freq*i/44100.f):0.f;
        float y=s.process(x);assert(std::isfinite(y));assert(std::abs(y)<2);
        if(i>=int(target*44100)&&i<int((target+.05f)*44100))e+=y*y;
    }
    return e;
}
int main(){
    auto resonant=run(82.4069,false,.4f),off=run(101,false,.4f);
    assert(resonant>off*5);
    auto tail=run(82.4069,false,.65f),muted=run(82.4069,true,.65f);
    assert(tail>muted*4);
    printf("PASS modal resonance energy %.4f vs off %.4f; normal tail %.4f vs muted %.4f\n",resonant,off,tail,muted);
}
