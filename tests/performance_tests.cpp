#include "MagneticTapeMachine.cpp"
#include <cassert>
#include <iostream>
#include <set>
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
    for(int id:{P::k_m_pad_x,P::k_m_pad_y}){
        Render ref,mod;
        mod.p.set(id,90);
        double delta=0;
        for(int k=0;k<200;k++){
            ref.run();mod.run();
            for(int i=0;i<N;i++)delta+=std::abs(ref.ol[i]-mod.ol[i]);
        }
        assert(delta>1);
        std::cout<<"PASS default pad "<<id<<" audio delta "<<delta<<"\n";
    }
    for(int id:{P::k_e_freeze,P::k_e_osc}){
        Render r;
        for(int k=0;k<240;k++)r.run(id==P::k_e_freeze?.25f:0.f);
        r.p.set(id,1);
        auto tail=[&](){
            float peak=0;
            for(int k=0;k<900;k++){
                r.run(0);
                if(k>=720)for(float v:r.ol)peak=std::max(peak,std::abs(v));
            }
            return peak;
        };
        float on=tail();
        r.p.set(id,0);
        float off=tail();
        std::cout<<"Machine "<<id<<" sustained peak "<<on<<" released "<<off<<std::endl;
        assert(on>.005f && on<1.f && off<.002f);
    }
    // With XY disabled, all XY inputs must be inaudible, including extreme assignments.
    Render a,b;a.allModules();b.allModules();
    a.p.set(P::k_m_xy_on,0);b.p.set(P::k_m_xy_on,0);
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

    // Real multi-target assignments on both axes with independent signs.
    magnetic::Assignments assignment{};
    assignment[0][0]={1,100};assignment[0][1]={4,-50};assignment[0][2]={6,30};assignment[0][3]={8,-20};
    assignment[1][0]={2,100};assignment[1][1]={5,-100};assignment[1][2]={7,50};assignment[1][3]={9,80};
    perf.reset();perf.advanceMulti(true,50,50,100,100,100,0,120,assignment,N,48000);
    assert(perf.apply(1,8,0,24,12)==20.f);
    assert(perf.apply(4,50,0,100,50)==25.f);
    assert(perf.apply(2,400,20,1200,300)==700.f);
    assert(perf.apply(5,100,-40,300,50)==50.f);
    assert(std::abs(perf.apply(6,100,0,200,75)-122.5f)<.001f);
    assert(perf.apply(7,50,0,100,50)==75.f);
    assert(perf.apply(8,50,0,100,50)==40.f);
    assert(perf.apply(9,50,0,100,50)==90.f);
    const auto full=perf.apply(1,8,0,24,12);
    perf.advanceMulti(true,50,50,0,0,100,0,120,assignment,N,48000);
    assert(perf.apply(1,8,0,24,12)<full&&perf.apply(1,8,0,24,12)>8);
    for(int k=0;k<400;k++)perf.advanceMulti(true,50,50,0,0,100,0,120,assignment,N,48000);
    assert(perf.apply(1,8,0,24,12)==8.f&&perf.apply(9,50,0,100,50)==50.f);
    // Opposite assignments cancel; repeated targets saturate rather than exceed depth.
    assignment={};assignment[0][0]={1,100};assignment[0][1]={1,-100};
    perf.reset();perf.advanceMulti(true,50,50,100,0,100,0,0,assignment,N,48000);
    assert(perf.apply(1,8,0,24,12)==8.f);
    assignment[0][1]={1,100};perf.advanceMulti(true,50,50,100,0,100,0,0,assignment,N,48000);
    assert(perf.apply(1,8,0,24,12)==20.f);
    std::cout<<"PASS eight independent signed assignments, both momentary axes, cancellation, depth clamp and release to exact neutral\n";
    // Exercise all added slots through the actual plugin, not only helper functions.
    const std::array<int,8> targetIds{P::k_m_target_x,P::k_m_target_x2,P::k_m_target_x3,P::k_m_target_x4,P::k_m_target_y,P::k_m_target_y2,P::k_m_target_y3,P::k_m_target_y4};
    const std::array<int,8> depthIds{P::k_m_depth_x1,P::k_m_depth_x2,P::k_m_depth_x3,P::k_m_depth_x4,P::k_m_depth_y1,P::k_m_depth_y2,P::k_m_depth_y3,P::k_m_depth_y4};
    for(int slot=0;slot<8;++slot){
        Render ref,mod;ref.allModules();mod.allModules();
        for(int i=0;i<8;i++){ref.p.set(targetIds[i],0);mod.p.set(targetIds[i],0);}
        mod.p.set(targetIds[slot],1);mod.p.set(depthIds[slot],100);mod.p.set(P::k_m_xy_on,1);
        mod.p.set(P::k_m_smooth,0);mod.p.set(slot<4?P::k_m_pad_x:P::k_m_pad_y,100);
        double delta=0;
        for(int k=0;k<150;k++){ref.run();mod.run();for(int i=0;i<N;i++)delta+=std::abs(ref.ol[i]-mod.ol[i]);}
        assert(delta>.01);
    }
    std::cout<<"PASS all 8 XY slots affect actual stereo processing\n";
    // Each permutation is unique and must contain each module once.
    std::set<std::array<int,4>> permutations;
    std::set<std::vector<float>> outputs;
    for(int order=0;order<24;order++){
        auto chain=magnetic::routeOrder(order);
        assert(std::set<int>(chain.begin(),chain.end())==std::set<int>({0,1,2,3}));
        assert(permutations.insert(chain).second);
        Render render;render.allModules();render.p.set(P::k_m_route,order);render.p.reset();
        std::vector<float> result;
        for(int k=0;k<190;k++){render.run();if(k>=180)result.insert(result.end(),render.ol.begin(),render.ol.end());}
        assert(outputs.insert(std::move(result)).second);
    }
    std::cout<<"PASS all 24 permutations are unique and generate distinct audio with four enabled modules\n";
    magnetic::RouteTransition rt;rt.reset(0,48000);rt.request(23);
    int left=rt.span(2048);assert(left==576&&rt.active()==0);
    float previous=1.f;
    for(int i=0;i<left;i++){float wet=rt.tick();assert(wet<=previous);previous=wet;}
    assert(previous==0.f&&rt.active()==0);
    assert(rt.span(2048)==2048&&rt.active()==23);
    for(int i=0;i<576;i++){float wet=rt.tick();assert(wet>=previous);previous=wet;}
    assert(previous==1.f);
    Render switching;switching.allModules();
    for(int k=0;k<400;k++){
        if(k%3==0)switching.p.set(P::k_m_route,(k/3)%24);
        switching.run();
    }
    Render bypassA,bypassB;
    bypassA.p.set(P::k_e_enabled,0);bypassB.p.set(P::k_e_enabled,0);
    for(int k=0;k<500;k++){
        if(k%3==0)bypassB.p.set(P::k_m_route,(k/3)%24);
        bypassA.run();bypassB.run();assert(bypassA.ol==bypassB.ol&&bypassA.orr==bypassB.orr);
    }
    std::cout<<"PASS route transition reaches dry before switching, recovers wet, rapid changes finite, bypass remains bit-exact for all orders\n";
}
