#include "MagneticTapeMachine.cpp"
#include <iostream>
#include <iomanip>
#include <cstdlib>
#include <numeric>
// Exercise actual adapter parameter IDs and live changes after settling.
using P=MagneticTapeMachine;
using V=std::vector<float>;
struct Audio {V l,r;};
static constexpr int N=256;
static constexpr double PI=3.14159265358979323846;
struct Render {
    P p;
    std::array<float,N> l{},r{},ol{},orr{};
    const float* in[2]={l.data(),r.data()};
    float* out[2]={ol.data(),orr.data()};
    mpc::ProcessContext c{};
    int samples=0;int sr;
    explicit Render(int rate):sr(rate){
        p.prepare(sr,N);p.reset();
        c.inputs=in;c.outputs=out;c.numInputs=2;c.numOutputs=2;c.numFrames=N;c.sampleRate=sr;
        for(int id:{P::k_e_enabled,P::k_d_enabled,P::k_l_enabled,P::k_m_xy_on})p.set(id,0);
        p.set(P::k_t_enabled,1);p.set(P::k_t_mix,100);p.set(P::k_m_mix,100);
        for(int id:{P::k_t_bias,P::k_t_hyst,P::k_t_comp,P::k_t_bump,P::k_t_hf,P::k_t_wow,P::k_t_flutter,P::k_t_age,P::k_t_drop,P::k_t_noise,P::k_t_cross,P::k_t_in,P::k_t_out})p.set(id,0);
        p.set(P::k_t_drive,6);
        p.reset();
    }
    void set(int id,float x){p.set(id,x);if(std::abs(p.get(id)-x)>.001f){std::cerr<<"Parameter not set: "<<id<<"\n";std::exit(1);}}
    Audio run(double seconds,double amp,double frequency,bool multitone=false,bool pan=false,bool capture=true){
        Audio a;
        for(int b=0;b<int(std::ceil(seconds*sr/N));b++){
            for(int i=0;i<N;i++){double t=double(samples+i)/sr;
                double x=amp*std::sin(2*PI*frequency*t);
                if(multitone)x+=amp*.49*std::sin(2*PI*7300*t)+amp*.27*std::sin(2*PI*95*t);
                l[i]=float(x);r[i]=pan?0.f:float(.8*x);
            }
            p.process(c);samples+=N;
            for(int i=0;i<N;i++){
                if(!std::isfinite(ol[i])||!std::isfinite(orr[i]))std::abort();
                if(capture){a.l.push_back(ol[i]);a.r.push_back(orr[i]);}
            }
        }
        return a;
    }
};
static double rms(const V& x){double e=0;for(float v:x)e+=v*v;return std::sqrt(e/x.size());}
static double db(double x){return 20*std::log10(std::max(1e-12,x));}
static double tone(const V& x,int sr,double hz){
    double re=0,im=0,ws=0;
    for(size_t i=0;i<x.size();i++){double w=.5-.5*std::cos(2*PI*i/(x.size()-1));double phi=2*PI*hz*i/sr;re+=w*x[i]*std::cos(phi);im+=w*x[i]*std::sin(phi);ws+=w;}
    return 2*std::hypot(re,im)/ws;
}
static double delta(const V& a,const V& b){double s=0;for(size_t i=0;i<a.size();i++){double d=a[i]-b[i];s+=d*d;}return std::sqrt(s/a.size())/std::max(1e-9,rms(a));}
static double pitchStd(const V& a,int sr){
    V f;double last=-1;
    for(size_t i=1;i<a.size();i++)if(a[i-1]<0&&a[i]>=0){
        double at=double(i-1)-a[i-1]/(a[i]-a[i-1]);
        if(last>=0)f.push_back(float(sr/(at-last)));
        last=at;
    }
    double mu=std::accumulate(f.begin(),f.end(),0.)/f.size(),s=0;
    for(float x:f)s+=(x-mu)*(x-mu);
    return std::sqrt(s/f.size());
}
static void check(bool ok,const char* name,double metric,const char* unit){
    std::cout<<(ok?"PASS ":"FAIL ")<<name<<": "<<std::fixed<<std::setprecision(3)<<metric<<" "<<unit<<std::endl;
    if(!ok)std::exit(1);
}
int main(){
    for(int sr:{44100,48000,96000}){
        std::cout<<"TAPE actual adapter @ "<<sr<<" Hz"<<std::endl;
        auto pair=[&](int id,float value,double amp,double hz,bool multi=false,bool pan=false,double sec=.6){
            Render a(sr),b(sr);a.run(.3,amp,hz,multi,pan,false);b.run(.3,amp,hz,multi,pan,false);
            b.set(id,value);a.run(.30,amp,hz,multi,pan,false);b.run(.30,amp,hz,multi,pan,false);
            return std::pair<Audio,Audio>{a.run(sec,amp,hz,multi,pan),b.run(sec,amp,hz,multi,pan)};
        };
        // Compare all profile choices, with no incidental motion or noise.
        for(auto cfg:{std::pair<int,int>{P::k_t_model,8},{P::k_t_tape,6},{P::k_t_speed,4}}){
            std::vector<V> renders;
            for(int i=0;i<cfg.second;++i){Render a(sr);a.run(.3,.23,500,true,false,false);a.set(cfg.first,float(i));a.run(.3,.23,500,true,false,false);renders.push_back(a.run(.6,.23,500,true).l);}
            double minimum=1e9;
            for(size_t i=0;i<renders.size();i++)for(size_t j=i+1;j<renders.size();j++)minimum=std::min(minimum,delta(renders[i],renders[j]));
            check(minimum>.035,cfg.first==P::k_t_model?"all 8 machines: min pairwise change":cfg.first==P::k_t_tape?"all 6 formulas: min pairwise change":"all 4 speeds: min pairwise change",minimum*100,"% of reference RMS");
        }
        auto speed=pair(P::k_t_speed,0,.12,500,true);
        double speedHF=db(tone(speed.first.l,sr,7300)/tone(speed.second.l,sr,7300));
        check(speedHF>4,"15 vs 3.75 ips HF loss",speedHF,"dB @ 7.3 kHz");
        auto bias=pair(P::k_t_bias,100,.32,500);
        double h2before=tone(bias.first.l,sr,1000),h2after=tone(bias.second.l,sr,1000);
        check(h2after>.01&&h2after>h2before*5,"positive bias 2nd harmonic",db(h2after/std::max(h2before,1e-12)),"dB increase");
        auto neg=pair(P::k_t_bias,-100,.32,500);
        check(tone(neg.second.l,sr,1000)>.01,"negative bias 2nd harmonic",db(tone(neg.second.l,sr,1000)),"dBFS");
        auto memory=pair(P::k_t_hyst,100,.18,4300);
        double mem=db(rms(memory.first.l)/rms(memory.second.l));
        check(mem>3,"memory 0 to 100",mem,"dB @ 4.3 kHz");
        auto low=pair(P::k_t_comp,100,.025,500);
        auto high=pair(P::k_t_comp,100,.6,500);
        double comp=db(rms(high.first.l)/rms(high.second.l))-db(rms(low.first.l)/rms(low.second.l));
        check(comp>6,"compression level-dependent reduction",comp,"dB more reduction at high input");
        auto bump=pair(P::k_t_bump,100,.08,65);
        double boost=db(rms(bump.second.l)/rms(bump.first.l));
        check(boost>5,"head bump 0 to 100",boost,"dB @ 65 Hz");
        auto hiss=pair(P::k_t_noise,100,0,500);
        double hissDb=db(rms(hiss.second.l));
        check(rms(hiss.first.l)==0&&hissDb>-40&&hissDb<-20,"hiss silence to audible noise",hissDb,"dBFS RMS");
        auto cross=pair(P::k_t_cross,100,.25,500,false,true);
        double ratio=rms(cross.second.r)/rms(cross.second.l);
        check(rms(cross.first.r)==0&&ratio>.95&&ratio<1.05,"crosstalk hard left to equal stereo",db(ratio),"dB R/L");
        auto wow=pair(P::k_t_wow,100,.25,440,false,false,5);
        auto flutter=pair(P::k_t_flutter,100,.25,440,false,false,2);
        double w=pitchStd(wow.second.l,sr),f=pitchStd(flutter.second.l,sr);
        check(pitchStd(wow.first.l,sr)<.10&&w>2.5,"wow independent pitch variation",w,"Hz standard deviation");
        check(pitchStd(flutter.first.l,sr)<.10&&f>3.5,"flutter independent pitch variation",f,"Hz standard deviation");
        Render a(sr),b(sr);a.set(P::k_t_enabled,0);b.set(P::k_t_enabled,0);b.set(P::k_t_noise,100);b.set(P::k_t_model,7);b.set(P::k_t_wow,100);
        a.p.reset();b.p.reset();auto x=a.run(.5,.2,440,true),y=b.run(.5,.2,440,true);
        check(x.l==y.l&&x.r==y.r,"disabled Tape unaffected by exposed controls",delta(x.l,y.l),"% changed");
        // Repeat toggling on a running instance: restores wet processing then dry.
        b.set(P::k_t_enabled,1);a.run(.3,.2,440,true,false,false);b.run(.3,.2,440,true,false,false);
        x=a.run(.5,.2,440,true);y=b.run(.5,.2,440,true);
        check(delta(x.l,y.l)>.1,"live Tape On engages actual effect",delta(x.l,y.l)*100,"% RMS difference");
        b.set(P::k_t_enabled,0);a.run(.4,.2,440,true,false,false);b.run(.4,.2,440,true,false,false);
        x=a.run(.5,.2,440,true);y=b.run(.5,.2,440,true);
        check(x.l==y.l&&x.r==y.r,"live Tape Off settles to exact bypass",delta(x.l,y.l),"% changed");
    }
}
