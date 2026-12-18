#include "MagneticTapeMachine.cpp"
#include <cassert>
#include <iostream>
using P=MagneticTapeMachine;
static constexpr int N=256;
struct Render {
    P p;
    std::array<float,N> l{},r{},ol{},orr{};
    const float* in[2]={l.data(),r.data()};
    float* out[2]={ol.data(),orr.data()};
    mpc::ProcessContext c{};
    int samples=0;
    Render(){
        p.prepare(48000,N);p.reset();
        c.inputs=in;c.outputs=out;c.numInputs=2;c.numOutputs=2;c.numFrames=N;c.sampleRate=48000;
    }
    void run(float amp=.3f) {
        for(int i=0;i<N;i++){l[i]=amp*std::sin((samples+i)*.047f);r[i]=amp*.8f*std::sin((samples+i)*.071f);}
        p.process(c);samples+=N;
        for(int i=0;i<N;i++)assert(std::isfinite(ol[i])&&std::isfinite(orr[i]));
    }
    void allModules(){
        p.set(P::k_t_enabled,1);p.set(P::k_d_enabled,1);p.set(P::k_l_enabled,1);
        p.set(P::k_e_sync,0);p.set(P::k_l_device,5);
    }
};
int main(){
    // With XY disabled, all XY inputs must be inaudible, including extreme assignments.
    Render a,b;a.allModules();b.allModules();
    b.p.set(P::k_m_x,100);b.p.set(P::k_m_y,0);b.p.set(P::k_m_target_x,3);
    for(int k=0;k<200;k++){a.run();b.run();assert(a.ol==b.ol&&a.orr==b.orr);}
    b.p.set(P::k_m_x,50);b.p.set(P::k_m_y,50);b.p.set(P::k_m_xy_on,1);
    for(int k=0;k<200;k++){a.run();b.run();assert(a.ol==b.ol&&a.orr==b.orr);}
    std::cout<<"PASS XY disabled and centered: exact stereo equality\n";
    for(int target=1;target<=9;target++){
        Render ref,mod;ref.allModules();mod.allModules();
        mod.p.set(P::k_m_xy_on,1);mod.p.set(P::k_m_target_x,target);
        mod.p.set(P::k_m_x,100);mod.p.set(P::k_m_y,50);
        mod.p.set(P::k_m_smooth,0);
        double delta=0;
        for(int n=0;n<250;n++){ref.run();mod.run();for(int i=0;i<N;i++)delta+=std::abs(ref.ol[i]-mod.ol[i])+std::abs(ref.orr[i]-mod.orr[i]);}
        assert(delta>.01);
        std::cout<<"PASS XY destination "<<target<<" signal difference "<<delta<<"\n";
    }
    magnetic::Performance perf;
    perf.advance(true,100,100,100,0,3,3,N,48000);
    assert(perf.feedback(90)<=.980001f);
    assert(std::abs(perf.feedback(110)-1.10f)<1e-6f);
    perf.advance(false,100,100,100,0,3,3,N,48000);
    assert(std::abs(perf.feedback(40)-.4f)<1e-6f);
    perf.advance(true,100,50,100,100,1,0,N,48000);
    assert(perf.apply(1,8,0,24,12)>8&&perf.apply(1,8,0,24,12)<10);
    Render meters;
    meters.p.set(P::k_e_enabled,0);
    for(int k=0;k<30;k++)meters.run(.5f);
    const auto v=meters.p.get(P::k_v_in),w=meters.p.get(P::k_v_out);
    assert(std::abs(v-(60.f+20.f*std::log10(.5f))/60.f)<.001f);
    assert(std::abs(v-w)<.001f);
    for(int k=0;k<600;k++)meters.run(0);
    assert(meters.p.get(P::k_v_in)<.01f&&meters.p.get(P::k_v_out)<.01f);
    meters.p.set(P::k_e_enabled,1);
    for(int k=0;k<80;k++)meters.run();
    assert(meters.p.get(P::k_v_phase)>.02f);
    meters.p.set(P::k_e_enabled,0);
    const float phase=meters.p.get(P::k_v_phase);
    for(int k=0;k<80;k++)meters.run();
    assert(meters.p.get(P::k_v_phase)==phase);
    for(int i=P::k_v_in;i<=P::k_v_roller;i++)assert(!meters.p.param(i).automatable);
    std::cout<<"PASS actual VST DSP peak values, release, echo phase, feedback cap and telemetry automation exclusion\n";
}
