// Stage 5: rebuilt tape DSP; existing serial path, multi-target XY, bounded telemetry.
#include "mpc_plugin.h"
#include "magnetic_modules.h"
#include "performance.h"
class MagneticTapeMachine final : public mpc::Plugin {
public:
    enum Index { k_m_out=0,k_e_time=1,k_e_fb=2,k_e_mech=3,k_e_mix=4,k_e_speed=5,k_e_inertia=6,k_e_wow=7,k_e_flutter=8,k_e_age=9,k_e_splice=10,k_e_slip=11,k_e_hf=12,k_e_sync=13,k_e_div=14,k_e_noise=15,k_e_output=16,k_e_h1_level=17,k_e_h1_pan=18,k_e_h1_pos=19,k_e_h1_fb=20,k_e_h2_level=21,k_e_h2_pan=22,k_e_h2_pos=23,k_e_h2_fb=24,k_e_h3_level=25,k_e_h3_pan=26,k_e_h3_pos=27,k_e_h3_fb=28,k_e_h4_level=29,k_e_h4_pan=30,k_e_h4_pos=31,k_e_h4_fb=32,k_e_stop=33,k_e_freeze=34,k_e_osc=35,k_e_h1_on=36,k_e_h2_on=37,k_e_h3_on=38,k_e_h4_on=39,k_e_h1_pol=40,k_e_h2_pol=41,k_e_h3_pol=42,k_e_h4_pol=43,k_e_enabled=44,k_t_drive=45,k_t_bias=46,k_t_speed=47,k_t_mix=48,k_t_hyst=49,k_t_comp=50,k_t_bump=51,k_t_hf=52,k_t_wow=53,k_t_flutter=54,k_t_age=55,k_t_drop=56,k_t_in=57,k_t_out=58,k_t_noise=59,k_t_cross=60,k_d_lag=61,k_d_wob=62,k_d_width=63,k_d_blend=64,k_d_drift=65,k_d_rate=66,k_d_depth=67,k_d_feedback=68,k_d_phase=69,k_d_a=70,k_d_b=71,k_d_out=72,k_d_flange=73,k_d_sweep=74,k_d_zero=75,k_d_cross=76,k_l_age=77,k_l_dist=78,k_l_band=79,k_l_mix=80,k_l_size=81,k_l_res=82,k_l_drive=83,k_l_width=84,k_l_noise=85,k_l_crack=86,k_l_hum=87,k_l_rumble=88,k_l_low=89,k_l_high=90,k_l_wow=91,k_l_out=92,k_m_in=93,k_m_mix=94,k_t_model=95,k_t_tape=96,k_d_mode=97,k_l_device=98,k_l_cab=99,k_l_amp=100,k_l_mono=101,k_d_auto=102,k_t_enabled=103,k_d_enabled=104,k_l_enabled=105,k_m_x=106,k_m_y=107,k_m_amount=108,k_m_smooth=109,k_m_target_x=110,k_m_target_y=111,k_m_xy_on=112,k_v_in=113,k_v_out=114,k_v_phase=115,k_v_roller=116,k_m_route=117,k_m_pad_x=118,k_m_pad_y=119,k_m_return=120,k_m_live=121,k_m_depth_x1=122,k_m_target_x2=123,k_m_depth_x2=124,k_m_target_x3=125,k_m_depth_x3=126,k_m_target_x4=127,k_m_depth_x4=128,k_m_depth_y1=129,k_m_target_y2=130,k_m_depth_y2=131,k_m_target_y3=132,k_m_depth_y3=133,k_m_target_y4=134,k_m_depth_y4=135 };
    static mpc::PluginInfo info() {
        mpc::PluginInfo i; i.name="Jerzy Magnetic Tape Machine 0.5.1"; i.vendor="Jerzy Audio";
        i.uniqueId=MPC_FOURCC('J','M','T','1'); i.version=501; i.isInstrument=false;
        i.numInputs=2;i.numOutputs=2;i.tailSamples=0;return i;
    }
    MagneticTapeMachine() : mpc::Plugin(info()) {
        addParam(mpc::floatParam("m_out","Master Out",-24.000000f,12.000000f,0.000000f,"dB",0));
        addParam(mpc::floatParam("e_time","Delay Time",20.000000f,1200.000000f,320.000000f,"ms",0));
        addParam(mpc::floatParam("e_fb","Feedback",0.000000f,120.000000f,40.000000f,"%",0));
        addParam(mpc::floatParam("e_mech","Mechanics",0.000000f,100.000000f,35.000000f,"%",0));
        addParam(mpc::floatParam("e_mix","Mix",0.000000f,100.000000f,33.000000f,"%",0));
        addParam(mpc::floatParam("e_speed","Motor Speed",25.000000f,200.000000f,100.000000f,"%",0));
        addParam(mpc::floatParam("e_inertia","Inertia",0.000000f,100.000000f,40.000000f,"%",0));
        addParam(mpc::floatParam("e_wow","Wow",0.000000f,100.000000f,14.000000f,"%",0));
        addParam(mpc::floatParam("e_flutter","Flutter",0.000000f,100.000000f,8.000000f,"%",0));
        addParam(mpc::floatParam("e_age","Tape Age",0.000000f,100.000000f,20.000000f,"%",0));
        addParam(mpc::floatParam("e_splice","Splice",0.000000f,100.000000f,5.000000f,"%",0));
        addParam(mpc::floatParam("e_slip","Slip",0.000000f,100.000000f,3.000000f,"%",0));
        addParam(mpc::floatParam("e_hf","Repeat loss",0.000000f,100.000000f,35.000000f,"%",0));
        addParam(mpc::choiceParam("e_sync","Clock",{"Free","BPM"},0));
        addParam(mpc::choiceParam("e_div","Division",{"1/16","1/8","1/8D","1/4","1/4D","1/2"},3));
        addParam(mpc::floatParam("e_noise","Noise",0.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::floatParam("e_output","Output",-24.000000f,12.000000f,0.000000f,"dB",0));
        addParam(mpc::floatParam("e_h1_level","H1 Level",0.000000f,100.000000f,75.000000f,"%",0));
        addParam(mpc::floatParam("e_h1_pan","H1 Pan",-100.000000f,100.000000f,-60.000000f,"%",0));
        addParam(mpc::floatParam("e_h1_pos","H1 Position",5.000000f,400.000000f,100.000000f,"%",0));
        addParam(mpc::floatParam("e_h1_fb","H1 Send",0.000000f,100.000000f,25.000000f,"%",0));
        addParam(mpc::floatParam("e_h2_level","H2 Level",0.000000f,100.000000f,75.000000f,"%",0));
        addParam(mpc::floatParam("e_h2_pan","H2 Pan",-100.000000f,100.000000f,60.000000f,"%",0));
        addParam(mpc::floatParam("e_h2_pos","H2 Position",5.000000f,400.000000f,200.000000f,"%",0));
        addParam(mpc::floatParam("e_h2_fb","H2 Send",0.000000f,100.000000f,25.000000f,"%",0));
        addParam(mpc::floatParam("e_h3_level","H3 Level",0.000000f,100.000000f,75.000000f,"%",0));
        addParam(mpc::floatParam("e_h3_pan","H3 Pan",-100.000000f,100.000000f,-30.000000f,"%",0));
        addParam(mpc::floatParam("e_h3_pos","H3 Position",5.000000f,400.000000f,300.000000f,"%",0));
        addParam(mpc::floatParam("e_h3_fb","H3 Send",0.000000f,100.000000f,25.000000f,"%",0));
        addParam(mpc::floatParam("e_h4_level","H4 Level",0.000000f,100.000000f,75.000000f,"%",0));
        addParam(mpc::floatParam("e_h4_pan","H4 Pan",-100.000000f,100.000000f,30.000000f,"%",0));
        addParam(mpc::floatParam("e_h4_pos","H4 Position",5.000000f,400.000000f,400.000000f,"%",0));
        addParam(mpc::floatParam("e_h4_fb","H4 Send",0.000000f,100.000000f,25.000000f,"%",0));
        addParam(mpc::boolParam("e_stop","Tape Stop",false));
        addParam(mpc::boolParam("e_freeze","Freeze",false));
        addParam(mpc::boolParam("e_osc","Oscillate",false));
        addParam(mpc::boolParam("e_h1_on","H1 On",true));
        addParam(mpc::boolParam("e_h2_on","H2 On",false));
        addParam(mpc::boolParam("e_h3_on","H3 On",true));
        addParam(mpc::boolParam("e_h4_on","H4 On",false));
        addParam(mpc::boolParam("e_h1_pol","H1 Invert",false));
        addParam(mpc::boolParam("e_h2_pol","H2 Invert",false));
        addParam(mpc::boolParam("e_h3_pol","H3 Invert",false));
        addParam(mpc::boolParam("e_h4_pol","H4 Invert",false));
        addParam(mpc::boolParam("e_enabled","Echo enabled",true));
        addParam(mpc::floatParam("t_drive","Tape Drive",0.000000f,24.000000f,8.000000f,"dB",0));
        addParam(mpc::floatParam("t_bias","Tape Bias",-100.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::choiceParam("t_speed","Tape Speed",{"3.75 ips","7.5 ips","15 ips","30 ips"},2));
        addParam(mpc::floatParam("t_mix","Tape Mix",0.000000f,100.000000f,100.000000f,"%",0));
        addParam(mpc::floatParam("t_hyst","Tape Memory",0.000000f,100.000000f,50.000000f,"%",0));
        addParam(mpc::floatParam("t_comp","Tape Comp",0.000000f,100.000000f,50.000000f,"%",0));
        addParam(mpc::floatParam("t_bump","Head Bump",0.000000f,100.000000f,50.000000f,"%",0));
        addParam(mpc::floatParam("t_hf","Tape HF Loss",0.000000f,100.000000f,12.000000f,"%",0));
        addParam(mpc::floatParam("t_wow","Tape Wow",0.000000f,100.000000f,12.000000f,"%",0));
        addParam(mpc::floatParam("t_flutter","Tape Flutter",0.000000f,100.000000f,8.000000f,"%",0));
        addParam(mpc::floatParam("t_age","Reel Age",0.000000f,100.000000f,10.000000f,"%",0));
        addParam(mpc::floatParam("t_drop","Tape Dropout",0.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::floatParam("t_in","Tape Input",-24.000000f,24.000000f,0.000000f,"dB",0));
        addParam(mpc::floatParam("t_out","Tape Output",-24.000000f,12.000000f,0.000000f,"dB",0));
        addParam(mpc::floatParam("t_noise","Tape Hiss",0.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::floatParam("t_cross","Crosstalk",0.000000f,100.000000f,4.000000f,"%",0));
        addParam(mpc::floatParam("d_lag","Lag Time",-40.000000f,300.000000f,18.000000f,"ms",0));
        addParam(mpc::floatParam("d_wob","Double Wobble",0.000000f,100.000000f,20.000000f,"%",0));
        addParam(mpc::floatParam("d_width","Double Width",0.000000f,200.000000f,110.000000f,"%",0));
        addParam(mpc::floatParam("d_blend","Double Blend",0.000000f,100.000000f,50.000000f,"%",0));
        addParam(mpc::floatParam("d_drift","Double Drift",0.000000f,100.000000f,15.000000f,"%",0));
        addParam(mpc::floatParam("d_rate","Double Rate",0.050000f,10.000000f,0.400000f,"Hz",2));
        addParam(mpc::floatParam("d_depth","Double Depth",0.000000f,100.000000f,25.000000f,"%",0));
        addParam(mpc::floatParam("d_feedback","Double Feedback",-95.000000f,95.000000f,0.000000f,"%",0));
        addParam(mpc::choiceParam("d_phase","Mix Mode",{"Sum","Invert","Bounce"},0));
        addParam(mpc::floatParam("d_a","Double Deck A Level",-24.000000f,12.000000f,0.000000f,"dB",0));
        addParam(mpc::floatParam("d_b","Double Deck B Level",-24.000000f,12.000000f,0.000000f,"dB",0));
        addParam(mpc::floatParam("d_out","Double Output",-24.000000f,12.000000f,0.000000f,"dB",0));
        addParam(mpc::floatParam("d_flange","Double Sweep",0.000000f,100.000000f,50.000000f,"%",0));
        addParam(mpc::floatParam("d_sweep","Sweep Time",0.100000f,10.000000f,2.000000f,"s",1));
        addParam(mpc::boolParam("d_zero","Through Zero",true));
        addParam(mpc::floatParam("d_cross","Double Crossfeed",0.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::floatParam("l_age","Lo-Fi Age",0.000000f,100.000000f,27.000000f,"%",0));
        addParam(mpc::floatParam("l_dist","Lo-Fi Distortion",0.000000f,100.000000f,15.000000f,"%",0));
        addParam(mpc::floatParam("l_band","Bandwidth",0.000000f,100.000000f,66.000000f,"%",0));
        addParam(mpc::floatParam("l_mix","Lo-Fi Mix",0.000000f,100.000000f,100.000000f,"%",0));
        addParam(mpc::floatParam("l_size","Speaker Size",0.000000f,100.000000f,50.000000f,"%",0));
        addParam(mpc::floatParam("l_res","Cab Resonance",0.000000f,100.000000f,25.000000f,"%",0));
        addParam(mpc::floatParam("l_drive","Lo-Fi Amp Drive",0.000000f,100.000000f,15.000000f,"%",0));
        addParam(mpc::floatParam("l_width","Lo-Fi Stereo Width",0.000000f,200.000000f,100.000000f,"%",0));
        addParam(mpc::floatParam("l_noise","Lo-Fi Noise",0.000000f,100.000000f,5.000000f,"%",0));
        addParam(mpc::floatParam("l_crack","Lo-Fi Crackle",0.000000f,100.000000f,10.000000f,"%",0));
        addParam(mpc::floatParam("l_hum","Lo-Fi Hum",0.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::floatParam("l_rumble","Lo-Fi Rumble",0.000000f,100.000000f,5.000000f,"%",0));
        addParam(mpc::floatParam("l_low","Lo-Fi Low Cut",20.000000f,2000.000000f,80.000000f,"Hz",0));
        addParam(mpc::floatParam("l_high","Lo-Fi High Cut",1000.000000f,20000.000000f,12000.000000f,"Hz",0));
        addParam(mpc::floatParam("l_wow","Lo-Fi Speed Drift",0.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::floatParam("l_out","Lo-Fi Output",-24.000000f,12.000000f,0.000000f,"dB",0));
        addParam(mpc::floatParam("m_in","Master In",-24.000000f,24.000000f,0.000000f,"dB",0));
        addParam(mpc::floatParam("m_mix","Global Mix",0.000000f,100.000000f,100.000000f,"%",0));
        addParam(mpc::choiceParam("t_model","Machine",{"Multitrack 24","Mastering 2T","Home Reel","European 2T","Cassette 4T","Compact Cassette","Tube Reel","Custom"},0));
        addParam(mpc::choiceParam("t_tape","Tape Formula",{"Standard ferric","Low noise","High output","Chrome","Metal","Worn"},0));
        addParam(mpc::choiceParam("d_mode","Double Mode",{"Double Tracking","Through-Zero Flanger","Tape Chorus","Stereo Spread","Slapback","Bounce","ADT"},0));
        addParam(mpc::choiceParam("l_device","Device",{"Patefon \u00b7 1920s","Valve Radio \u00b7 1940s","Vinyl Turntable","Transistor Radio","Boom Box","Guitar Amplifier","Hi-Fi","Studio Quality","Neutral"},0));
        addParam(mpc::choiceParam("l_cab","Cabinet",{"1\u00d78","1\u00d712","2\u00d712","4\u00d712"},1));
        addParam(mpc::choiceParam("l_amp","Amp Type",{"Valve","Solid state"},0));
        addParam(mpc::choiceParam("l_mono","Playback",{"Stereo","Mono"},0));
        addParam(mpc::boolParam("d_auto","Auto Flange",false));
        addParam(mpc::boolParam("t_enabled","Tape On",false));
        addParam(mpc::boolParam("d_enabled","Double On",false));
        addParam(mpc::boolParam("l_enabled","Lo-Fi On",false));
        addParam(mpc::floatParam("m_x","Macro X",0.000000f,100.000000f,50.000000f,"%",0));
        addParam(mpc::floatParam("m_y","Macro Y",0.000000f,100.000000f,50.000000f,"%",0));
        addParam(mpc::floatParam("m_amount","XY Amount",0.000000f,100.000000f,100.000000f,"%",0));
        addParam(mpc::floatParam("m_smooth","XY Glide",0.000000f,250.000000f,35.000000f,"ms",0));
        addParam(mpc::choiceParam("m_target_x","X Target",{"None","Tape Drive","Echo Time","Echo Feedback","Echo Mix","Double Lag","Double Width","Double Blend","Lo-Fi Bandwidth","Lo-Fi Drive"},1));
        addParam(mpc::choiceParam("m_target_y","Y Target",{"None","Tape Drive","Echo Time","Echo Feedback","Echo Mix","Double Lag","Double Width","Double Blend","Lo-Fi Bandwidth","Lo-Fi Drive"},4));
        addParam(mpc::boolParam("m_xy_on","XY On",false));
        { auto p=mpc::floatParam("v_in","Input Peak",0.000000f,1.000000f,0.000000f,"",0); p.automatable=false; addParam(p); }
        { auto p=mpc::floatParam("v_out","Output Peak",0.000000f,1.000000f,0.000000f,"",0); p.automatable=false; addParam(p); }
        { auto p=mpc::floatParam("v_phase","Tape Phase",0.000000f,1.000000f,0.000000f,"",0); p.automatable=false; addParam(p); }
        { auto p=mpc::floatParam("v_roller","Roller Phase",0.000000f,1.000000f,0.000000f,"",0); p.automatable=false; addParam(p); }
        addParam(mpc::choiceParam("m_route","Chain Order",{"T>E>D>L","T>E>L>D","T>D>E>L","T>D>L>E","T>L>E>D","T>L>D>E","E>T>D>L","E>T>L>D","E>D>T>L","E>D>L>T","E>L>T>D","E>L>D>T","D>T>E>L","D>T>L>E","D>E>T>L","D>E>L>T","D>L>T>E","D>L>E>T","L>T>E>D","L>T>D>E","L>E>T>D","L>E>D>T","L>D>T>E","L>D>E>T"},0));
        addParam(mpc::floatParam("m_pad_x","Pad X",0.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::floatParam("m_pad_y","Pad Y",0.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::floatParam("m_return","XY Return",0.000000f,1000.000000f,120.000000f,"ms",0));
        addParam(mpc::boolParam("m_live","Live Meters",true));
        addParam(mpc::floatParam("m_depth_x1","X1 Depth",-100.000000f,100.000000f,100.000000f,"%",0));
        addParam(mpc::choiceParam("m_target_x2","X2 Target",{"None","Tape Drive","Echo Time","Echo Feedback","Echo Mix","Double Lag","Double Width","Double Blend","Lo-Fi Bandwidth","Lo-Fi Drive"},0));
        addParam(mpc::floatParam("m_depth_x2","X2 Depth",-100.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::choiceParam("m_target_x3","X3 Target",{"None","Tape Drive","Echo Time","Echo Feedback","Echo Mix","Double Lag","Double Width","Double Blend","Lo-Fi Bandwidth","Lo-Fi Drive"},0));
        addParam(mpc::floatParam("m_depth_x3","X3 Depth",-100.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::choiceParam("m_target_x4","X4 Target",{"None","Tape Drive","Echo Time","Echo Feedback","Echo Mix","Double Lag","Double Width","Double Blend","Lo-Fi Bandwidth","Lo-Fi Drive"},0));
        addParam(mpc::floatParam("m_depth_x4","X4 Depth",-100.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::floatParam("m_depth_y1","Y1 Depth",-100.000000f,100.000000f,100.000000f,"%",0));
        addParam(mpc::choiceParam("m_target_y2","Y2 Target",{"None","Tape Drive","Echo Time","Echo Feedback","Echo Mix","Double Lag","Double Width","Double Blend","Lo-Fi Bandwidth","Lo-Fi Drive"},0));
        addParam(mpc::floatParam("m_depth_y2","Y2 Depth",-100.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::choiceParam("m_target_y3","Y3 Target",{"None","Tape Drive","Echo Time","Echo Feedback","Echo Mix","Double Lag","Double Width","Double Blend","Lo-Fi Bandwidth","Lo-Fi Drive"},0));
        addParam(mpc::floatParam("m_depth_y3","Y3 Depth",-100.000000f,100.000000f,0.000000f,"%",0));
        addParam(mpc::choiceParam("m_target_y4","Y4 Target",{"None","Tape Drive","Echo Time","Echo Feedback","Echo Mix","Double Lag","Double Width","Double Blend","Lo-Fi Bandwidth","Lo-Fi Drive"},0));
        addParam(mpc::floatParam("m_depth_y4","Y4 Depth",-100.000000f,100.000000f,0.000000f,"%",0));
        addProgram("Echo Init",{0.000000f,320.000000f,40.000000f,35.000000f,33.000000f,100.000000f,40.000000f,14.000000f,8.000000f,20.000000f,5.000000f,3.000000f,35.000000f,0.000000f,3.000000f,0.000000f,0.000000f,75.000000f,-60.000000f,100.000000f,25.000000f,75.000000f,60.000000f,200.000000f,25.000000f,75.000000f,-30.000000f,300.000000f,25.000000f,75.000000f,30.000000f,400.000000f,25.000000f,0.000000f,0.000000f,0.000000f,1.000000f,0.000000f,1.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,1.000000f,8.000000f,0.000000f,2.000000f,100.000000f,50.000000f,50.000000f,50.000000f,12.000000f,12.000000f,8.000000f,10.000000f,0.000000f,0.000000f,0.000000f,0.000000f,4.000000f,18.000000f,20.000000f,110.000000f,50.000000f,15.000000f,0.400000f,25.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,50.000000f,2.000000f,1.000000f,0.000000f,27.000000f,15.000000f,66.000000f,100.000000f,50.000000f,25.000000f,15.000000f,100.000000f,5.000000f,10.000000f,0.000000f,5.000000f,80.000000f,12000.000000f,0.000000f,0.000000f,0.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,1.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,50.000000f,50.000000f,100.000000f,35.000000f,1.000000f,4.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,120.000000f,1.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f});
        addProgram("Clean Studio Tape",{0.000000f,320.000000f,40.000000f,35.000000f,33.000000f,100.000000f,40.000000f,14.000000f,8.000000f,20.000000f,5.000000f,3.000000f,35.000000f,0.000000f,3.000000f,0.000000f,0.000000f,75.000000f,-60.000000f,100.000000f,25.000000f,75.000000f,60.000000f,200.000000f,25.000000f,75.000000f,-30.000000f,300.000000f,25.000000f,75.000000f,30.000000f,400.000000f,25.000000f,0.000000f,0.000000f,0.000000f,1.000000f,0.000000f,1.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,4.000000f,0.000000f,2.000000f,100.000000f,50.000000f,25.000000f,50.000000f,4.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,4.000000f,18.000000f,20.000000f,110.000000f,50.000000f,15.000000f,0.400000f,25.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,50.000000f,2.000000f,1.000000f,0.000000f,27.000000f,15.000000f,66.000000f,100.000000f,50.000000f,25.000000f,15.000000f,100.000000f,5.000000f,10.000000f,0.000000f,5.000000f,80.000000f,12000.000000f,0.000000f,0.000000f,0.000000f,100.000000f,1.000000f,2.000000f,0.000000f,0.000000f,1.000000f,0.000000f,0.000000f,0.000000f,1.000000f,0.000000f,0.000000f,50.000000f,50.000000f,100.000000f,35.000000f,1.000000f,4.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,120.000000f,1.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f});
        addProgram("Vintage Cassette",{0.000000f,320.000000f,40.000000f,35.000000f,33.000000f,100.000000f,40.000000f,14.000000f,8.000000f,20.000000f,5.000000f,3.000000f,35.000000f,0.000000f,3.000000f,0.000000f,0.000000f,75.000000f,-60.000000f,100.000000f,25.000000f,75.000000f,60.000000f,200.000000f,25.000000f,75.000000f,-30.000000f,300.000000f,25.000000f,75.000000f,30.000000f,400.000000f,25.000000f,0.000000f,0.000000f,0.000000f,1.000000f,0.000000f,1.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,12.000000f,0.000000f,0.000000f,100.000000f,50.000000f,50.000000f,50.000000f,12.000000f,28.000000f,24.000000f,62.000000f,12.000000f,0.000000f,0.000000f,18.000000f,4.000000f,18.000000f,20.000000f,110.000000f,50.000000f,15.000000f,0.400000f,25.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,50.000000f,2.000000f,1.000000f,0.000000f,27.000000f,15.000000f,66.000000f,100.000000f,50.000000f,25.000000f,15.000000f,100.000000f,5.000000f,10.000000f,0.000000f,5.000000f,80.000000f,12000.000000f,0.000000f,0.000000f,0.000000f,100.000000f,5.000000f,5.000000f,0.000000f,0.000000f,1.000000f,0.000000f,0.000000f,0.000000f,1.000000f,0.000000f,0.000000f,50.000000f,50.000000f,100.000000f,35.000000f,1.000000f,4.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,120.000000f,1.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f});
        addProgram("Four Heads",{0.000000f,225.000000f,58.000000f,35.000000f,40.000000f,100.000000f,40.000000f,14.000000f,8.000000f,20.000000f,5.000000f,3.000000f,35.000000f,0.000000f,3.000000f,0.000000f,0.000000f,75.000000f,-60.000000f,100.000000f,25.000000f,75.000000f,60.000000f,200.000000f,25.000000f,75.000000f,-30.000000f,300.000000f,25.000000f,75.000000f,30.000000f,400.000000f,25.000000f,0.000000f,0.000000f,0.000000f,1.000000f,1.000000f,1.000000f,1.000000f,0.000000f,0.000000f,0.000000f,0.000000f,1.000000f,8.000000f,0.000000f,2.000000f,100.000000f,50.000000f,50.000000f,50.000000f,12.000000f,12.000000f,8.000000f,10.000000f,0.000000f,0.000000f,0.000000f,0.000000f,4.000000f,18.000000f,20.000000f,110.000000f,50.000000f,15.000000f,0.400000f,25.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,50.000000f,2.000000f,1.000000f,0.000000f,27.000000f,15.000000f,66.000000f,100.000000f,50.000000f,25.000000f,15.000000f,100.000000f,5.000000f,10.000000f,0.000000f,5.000000f,80.000000f,12000.000000f,0.000000f,0.000000f,0.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,1.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,50.000000f,50.000000f,100.000000f,35.000000f,1.000000f,4.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,120.000000f,1.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f});
        addProgram("Stereo Double",{0.000000f,320.000000f,40.000000f,35.000000f,33.000000f,100.000000f,40.000000f,14.000000f,8.000000f,20.000000f,5.000000f,3.000000f,35.000000f,0.000000f,3.000000f,0.000000f,0.000000f,75.000000f,-60.000000f,100.000000f,25.000000f,75.000000f,60.000000f,200.000000f,25.000000f,75.000000f,-30.000000f,300.000000f,25.000000f,75.000000f,30.000000f,400.000000f,25.000000f,0.000000f,0.000000f,0.000000f,1.000000f,0.000000f,1.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,8.000000f,0.000000f,2.000000f,100.000000f,50.000000f,50.000000f,50.000000f,12.000000f,12.000000f,8.000000f,10.000000f,0.000000f,0.000000f,0.000000f,0.000000f,4.000000f,22.000000f,20.000000f,135.000000f,45.000000f,15.000000f,0.400000f,25.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,50.000000f,2.000000f,1.000000f,0.000000f,27.000000f,15.000000f,66.000000f,100.000000f,50.000000f,25.000000f,15.000000f,100.000000f,5.000000f,10.000000f,0.000000f,5.000000f,80.000000f,12000.000000f,0.000000f,0.000000f,0.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,1.000000f,0.000000f,0.000000f,0.000000f,0.000000f,1.000000f,0.000000f,50.000000f,50.000000f,100.000000f,35.000000f,1.000000f,4.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,120.000000f,1.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f});
        addProgram("Tape Flange",{0.000000f,320.000000f,40.000000f,35.000000f,33.000000f,100.000000f,40.000000f,14.000000f,8.000000f,20.000000f,5.000000f,3.000000f,35.000000f,0.000000f,3.000000f,0.000000f,0.000000f,75.000000f,-60.000000f,100.000000f,25.000000f,75.000000f,60.000000f,200.000000f,25.000000f,75.000000f,-30.000000f,300.000000f,25.000000f,75.000000f,30.000000f,400.000000f,25.000000f,0.000000f,0.000000f,0.000000f,1.000000f,0.000000f,1.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,8.000000f,0.000000f,2.000000f,100.000000f,50.000000f,50.000000f,50.000000f,12.000000f,12.000000f,8.000000f,10.000000f,0.000000f,0.000000f,0.000000f,0.000000f,4.000000f,0.000000f,20.000000f,110.000000f,50.000000f,15.000000f,0.400000f,25.000000f,20.000000f,1.000000f,0.000000f,0.000000f,0.000000f,50.000000f,2.000000f,1.000000f,0.000000f,27.000000f,15.000000f,66.000000f,100.000000f,50.000000f,25.000000f,15.000000f,100.000000f,5.000000f,10.000000f,0.000000f,5.000000f,80.000000f,12000.000000f,0.000000f,0.000000f,0.000000f,100.000000f,0.000000f,0.000000f,1.000000f,0.000000f,1.000000f,0.000000f,0.000000f,1.000000f,0.000000f,1.000000f,0.000000f,50.000000f,50.000000f,100.000000f,35.000000f,1.000000f,4.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,120.000000f,1.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f});
        addProgram("Valve Radio",{0.000000f,320.000000f,40.000000f,35.000000f,33.000000f,100.000000f,40.000000f,14.000000f,8.000000f,20.000000f,5.000000f,3.000000f,35.000000f,0.000000f,3.000000f,0.000000f,0.000000f,75.000000f,-60.000000f,100.000000f,25.000000f,75.000000f,60.000000f,200.000000f,25.000000f,75.000000f,-30.000000f,300.000000f,25.000000f,75.000000f,30.000000f,400.000000f,25.000000f,0.000000f,0.000000f,0.000000f,1.000000f,0.000000f,1.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,8.000000f,0.000000f,2.000000f,100.000000f,50.000000f,50.000000f,50.000000f,12.000000f,12.000000f,8.000000f,10.000000f,0.000000f,0.000000f,0.000000f,0.000000f,4.000000f,18.000000f,20.000000f,110.000000f,50.000000f,15.000000f,0.400000f,25.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,50.000000f,2.000000f,1.000000f,0.000000f,27.000000f,15.000000f,65.000000f,100.000000f,50.000000f,25.000000f,15.000000f,100.000000f,10.000000f,8.000000f,8.000000f,5.000000f,80.000000f,12000.000000f,0.000000f,0.000000f,0.000000f,100.000000f,0.000000f,0.000000f,0.000000f,1.000000f,1.000000f,0.000000f,1.000000f,0.000000f,0.000000f,0.000000f,1.000000f,50.000000f,50.000000f,100.000000f,35.000000f,1.000000f,4.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,120.000000f,1.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f});
        addProgram("Worn Echo",{-3.000000f,270.000000f,52.000000f,35.000000f,33.000000f,100.000000f,40.000000f,14.000000f,8.000000f,20.000000f,5.000000f,3.000000f,35.000000f,0.000000f,3.000000f,0.000000f,0.000000f,75.000000f,-60.000000f,100.000000f,25.000000f,75.000000f,60.000000f,200.000000f,25.000000f,75.000000f,-30.000000f,300.000000f,25.000000f,75.000000f,30.000000f,400.000000f,25.000000f,0.000000f,0.000000f,0.000000f,1.000000f,0.000000f,1.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,1.000000f,8.000000f,0.000000f,2.000000f,100.000000f,50.000000f,50.000000f,50.000000f,12.000000f,12.000000f,8.000000f,45.000000f,0.000000f,0.000000f,0.000000f,0.000000f,4.000000f,15.000000f,20.000000f,110.000000f,30.000000f,15.000000f,0.400000f,25.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,50.000000f,2.000000f,1.000000f,0.000000f,27.000000f,15.000000f,66.000000f,30.000000f,50.000000f,25.000000f,15.000000f,100.000000f,5.000000f,10.000000f,0.000000f,5.000000f,80.000000f,12000.000000f,0.000000f,0.000000f,0.000000f,100.000000f,2.000000f,5.000000f,0.000000f,4.000000f,1.000000f,0.000000f,0.000000f,0.000000f,1.000000f,1.000000f,1.000000f,50.000000f,50.000000f,100.000000f,35.000000f,1.000000f,4.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,120.000000f,1.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,100.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f,0.000000f});
    }
    void prepare(double sr,int maxBlock) override { echo_.prepare(sr);tape_.prepare(float(sr)); double_.prepare(float(sr)); lofi_.prepare(float(sr)); capacity_=std::max(1,maxBlock);left_.resize(capacity_);right_.resize(capacity_);dryL_.resize(capacity_);dryR_.resize(capacity_);masterCoeff_=magnetic::smoothCoeff(.016f,echo_.sampleRate()); resetMix(); perf_.reset(); meter_.reset(); route_.reset(getInt(k_m_route),echo_.sampleRate()); reported_.fill(-1.f); }
    void reset() override { echo_.reset();tape_.reset();double_.reset();lofi_.reset();resetMix(); perf_.reset(); meter_.reset(); route_.reset(getInt(k_m_route),echo_.sampleRate()); reported_.fill(-1.f); }
    void process(mpc::ProcessContext& ctx) override {
        if (ctx.numFrames<=0 || ctx.numOutputs<1 || !ctx.outputs || !ctx.outputs[0]) return;
        magnetic::EchoParameters p;
        magnetic::Assignments assign{};
        assign[0]={{{getInt(k_m_target_x),get(k_m_depth_x1)}, {getInt(k_m_target_x2),get(k_m_depth_x2)}, {getInt(k_m_target_x3),get(k_m_depth_x3)}, {getInt(k_m_target_x4),get(k_m_depth_x4)}}};
        assign[1]={{{getInt(k_m_target_y),get(k_m_depth_y1)}, {getInt(k_m_target_y2),get(k_m_depth_y2)}, {getInt(k_m_target_y3),get(k_m_depth_y3)}, {getInt(k_m_target_y4),get(k_m_depth_y4)}}};
        perf_.advanceMulti(getBool(k_m_xy_on),get(k_m_x),get(k_m_y),get(k_m_pad_x),get(k_m_pad_y),get(k_m_amount),get(k_m_smooth),get(k_m_return),assign,ctx.numFrames,echo_.sampleRate());
        route_.request(getInt(k_m_route));
        auto read=[this](int i) {
            switch(i) {
                case k_t_drive:return perf_.apply(1,get(i),0,24,12);
                case k_e_time:return perf_.apply(2,get(i),20,1200,300);
                case k_e_fb:return perf_.feedback(get(i));
                case k_e_mix:return perf_.apply(4,get(i),0,100,50);
                case k_d_lag:return perf_.apply(5,get(i),-40,300,50);
                case k_d_width:return perf_.apply(6,get(i),0,200,75);
                case k_d_blend:return perf_.apply(7,get(i),0,100,50);
                case k_l_band:return perf_.apply(8,get(i),0,100,50);
                case k_l_drive:return perf_.apply(9,get(i),0,100,50);
                default:return get(i);
            }
        };
        auto pct=[&read](int i){return read(i)*.01f;};
        p.timeMs=read(k_e_time);
        p.feedback=read(k_e_fb);
        p.mechanics=pct(k_e_mech);
        p.mix=pct(k_e_mix);
        p.speed=pct(k_e_speed);
        p.inertia=pct(k_e_inertia);
        p.wow=pct(k_e_wow);
        p.flutter=pct(k_e_flutter);
        p.age=pct(k_e_age);
        p.splice=pct(k_e_splice);
        p.slip=pct(k_e_slip);
        p.hfLoss=pct(k_e_hf);
        p.noise=pct(k_e_noise);
        p.outputDb=get(k_e_output);
        p.sync=getInt(k_e_sync)!=0;
        p.division=getInt(k_e_div);
        p.stop=getBool(k_e_stop);
        p.freeze=getBool(k_e_freeze);
        p.oscillate=getBool(k_e_osc);
        p.enabled=getBool(k_e_enabled);
        p.heads[0]={pct(k_e_h1_level),pct(k_e_h1_pan),pct(k_e_h1_pos),pct(k_e_h1_fb),getBool(k_e_h1_on),getBool(k_e_h1_pol)};
        p.heads[1]={pct(k_e_h2_level),pct(k_e_h2_pan),pct(k_e_h2_pos),pct(k_e_h2_fb),getBool(k_e_h2_on),getBool(k_e_h2_pol)};
        p.heads[2]={pct(k_e_h3_level),pct(k_e_h3_pan),pct(k_e_h3_pos),pct(k_e_h3_fb),getBool(k_e_h3_on),getBool(k_e_h3_pol)};
        p.heads[3]={pct(k_e_h4_level),pct(k_e_h4_pan),pct(k_e_h4_pos),pct(k_e_h4_fb),getBool(k_e_h4_on),getBool(k_e_h4_pol)};
        magnetic::TapeParameters tp;
        tp.model=getInt(k_t_model);
        tp.formula=getInt(k_t_tape);
        tp.speed=getInt(k_t_speed);
        tp.drive=read(k_t_drive);
        tp.bias=pct(k_t_bias);
        tp.mix=pct(k_t_mix);
        tp.hyst=pct(k_t_hyst);
        tp.comp=pct(k_t_comp);
        tp.bump=pct(k_t_bump);
        tp.hf=pct(k_t_hf);
        tp.wow=pct(k_t_wow);
        tp.flutter=pct(k_t_flutter);
        tp.age=pct(k_t_age);
        tp.drop=pct(k_t_drop);
        tp.inputDb=get(k_t_in);
        tp.outputDb=get(k_t_out);
        tp.noise=pct(k_t_noise);
        tp.cross=pct(k_t_cross);
        tp.enabled=getBool(k_t_enabled);
        magnetic::DoubleParameters dp;
        dp.mode=getInt(k_d_mode);
        dp.phase=getInt(k_d_phase);
        dp.lag=read(k_d_lag);
        dp.wob=pct(k_d_wob);
        dp.width=pct(k_d_width);
        dp.blend=pct(k_d_blend);
        dp.drift=pct(k_d_drift);
        dp.rate=get(k_d_rate);
        dp.depth=pct(k_d_depth);
        dp.feedback=pct(k_d_feedback);
        dp.aDb=get(k_d_a);
        dp.bDb=get(k_d_b);
        dp.outDb=get(k_d_out);
        dp.flange=pct(k_d_flange);
        dp.sweep=get(k_d_sweep);
        dp.cross=pct(k_d_cross);
        dp.zero=getBool(k_d_zero);
        dp.autoFlange=getBool(k_d_auto);
        dp.enabled=getBool(k_d_enabled);
        magnetic::LofiParameters lp;
        lp.device=getInt(k_l_device);
        lp.cab=getInt(k_l_cab);
        lp.amp=getInt(k_l_amp);
        lp.mono=getBool(k_l_mono);
        lp.age=pct(k_l_age);
        lp.dist=pct(k_l_dist);
        lp.band=pct(k_l_band);
        lp.mix=pct(k_l_mix);
        lp.size=pct(k_l_size);
        lp.res=pct(k_l_res);
        lp.drive=pct(k_l_drive);
        lp.width=pct(k_l_width);
        lp.noise=pct(k_l_noise);
        lp.crack=pct(k_l_crack);
        lp.hum=pct(k_l_hum);
        lp.rumble=pct(k_l_rumble);
        lp.low=get(k_l_low);
        lp.high=get(k_l_high);
        lp.wow=pct(k_l_wow);
        lp.outDb=get(k_l_out);
        lp.enabled=getBool(k_l_enabled);
        if(capacity_<=0)return;
        const float* l=ctx.inputs && ctx.numInputs>0?ctx.inputs[0]:nullptr;
        const float* r=ctx.inputs && ctx.numInputs>1?ctx.inputs[1]:l;
        float* ol=ctx.outputs[0]; float* orr=ctx.numOutputs>1?ctx.outputs[1]:nullptr;
        const float target=magnetic::dbGain(get(k_m_out)), inputTarget=magnetic::dbGain(get(k_m_in)), mixTarget=pct(k_m_mix);
        // Chunk preallocated scratch space even if host exceeds its advertised maxBlock.
        for(int offset=0;offset<ctx.numFrames;) {
            int n=route_.span(std::min(capacity_,ctx.numFrames-offset));
            for(int i=0;i<n;++i){
                auto sample=magnetic::safeStereo(l?l[offset+i]:0,r?r[offset+i]:(l?l[offset+i]:0));
                meter_.input(sample.l,sample.r);
                input_+=masterCoeff_*(inputTarget-input_);
                dryL_[i]=left_[i]=sample.l*input_;dryR_[i]=right_[i]=sample.r*input_;
            }
            for(int module:magnetic::routeOrder(route_.active())){
                switch(module){
                    case 0:tape_.process(left_.data(),right_.data(),n,tp);break;
                    case 1:echo_.process(left_.data(),right_.data(),left_.data(),right_.data(),static_cast<std::size_t>(n),p,ctx.transport.bpm);break;
                    case 2:double_.process(left_.data(),right_.data(),n,dp);break;
                    case 3:lofi_.process(left_.data(),right_.data(),n,lp);break;
                }
            }
            for(int i=0;i<n;++i){master_+=masterCoeff_*(target-master_);mix_+=masterCoeff_*(mixTarget-mix_);
                const float wet=mix_*route_.tick();
                ol[offset+i]=magnetic::clean(magnetic::lerp(dryL_[i],left_[i],wet)*master_);
                const float outR=magnetic::clean(magnetic::lerp(dryR_[i],right_[i],wet)*master_);
                if(orr&&orr!=ol)orr[offset+i]=outR;
                meter_.output(ol[offset+i],orr&&orr!=ol?outR:ol[offset+i]);
            }
            offset+=n;
        }
        if(meter_.advance(ctx.numFrames,echo_.sampleRate())){
            const bool notify=getBool(k_m_live);
            publish(k_v_in,meter_.inValue(),notify,1.f/60.f);publish(k_v_out,meter_.outValue(),notify,1.f/60.f);
            if(p.enabled){ const auto t=echo_.telemetry();publish(k_v_phase,t.phase,notify,1.f/48.f);publish(k_v_roller,std::fmod(t.phase*5.f,1.f),notify,1.f/32.f); }
        }
    }
    bool formatValue(int index,float value,std::string& out) override {
        if(index==k_v_in||index==k_v_out){char b[24];std::snprintf(b,sizeof(b),"%.1f dB",value*60.f-60.f);out=b;return true;}
        return false;
    }
private:
    magnetic::Performance perf_;magnetic::PeakTelemetry meter_;magnetic::RouteTransition route_;
    std::array<float,4> reported_{{-1.f,-1.f,-1.f,-1.f}};
    void publish(int i,float v,bool notify,float threshold){
        set(i,v);
        auto& last=reported_[i-k_v_in];
        if(!notify){last=-1.f;return;}
        if(last<0.f||std::abs(v-last)>=threshold||(v==0.f&&last!=0.f)){last=v;notifyHostParameterChanged(i);}
    }
    void resetMix(){master_=magnetic::dbGain(get(k_m_out));input_=magnetic::dbGain(get(k_m_in));mix_=get(k_m_mix)*.01f;}
    magnetic::Echo echo_;magnetic::Tape tape_;magnetic::Doubletrack double_;magnetic::Lofi lofi_;
    std::vector<float> left_,right_,dryL_,dryR_;int capacity_=0;
    float master_=1.f,input_=1.f,mix_=1.f,masterCoeff_=.001f;
};
MPC_PLUGIN_ENTRY(MagneticTapeMachine)
