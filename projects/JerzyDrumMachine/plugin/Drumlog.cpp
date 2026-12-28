#include "mpc_plugin.h"
#include "../core/FactoryPattern.hpp"
class Drumlog final: public mpc::Plugin {
 jerzy::Engine engine;
 std::array<int,11> tuneId{},decayId{};
 bool playing=false;
 static mpc::PluginInfo info(){
  mpc::PluginInfo i;i.name="Jerzy Drumlog Plugin v0.2.1";i.vendor="Jerzy Audio";
  i.uniqueId=MPC_FOURCC('J','D','L','1');i.version=201;i.isInstrument=true;
  i.numInputs=0;i.numOutputs=2;return i;
 }
public:
 Drumlog():mpc::Plugin(info()){
  addParam(mpc::floatParam("master","Master",0,1,.8f));
  addParam(mpc::boolParam("pattern","Pattern",false));
  const char* names[]={"Kick","Snare","Low Tom","High Tom","Closed Hat","Open Hat","Rim","Clap","Sample 1","Sample 2","Multi"};
  for(int n=0;n<11;++n){
   auto id=std::to_string(n);
   addParam(mpc::floatParam(("gain"+id).c_str(),(std::string(names[n])+" Gain").c_str(),0,1,.65f));
   addParam(mpc::floatParam(("pan"+id).c_str(),(std::string(names[n])+" Pan").c_str(),-1,1,0));
  }
  // Append so existing mixer automation keeps its indices.
  for(unsigned n:jerzy::Engine::synthParts){
   auto id=std::to_string(n);
   auto name=std::string(names[n]);
   tuneId[n]=addParam(mpc::floatParam(("tune"+id).c_str(),(name+" Tune").c_str(),-12,12,0,"st",1));
   decayId[n]=addParam(mpc::floatParam(("decay"+id).c_str(),(name+" Decay").c_str(),25,400,100,"%",0));
  }
  addParam(mpc::floatParam("drive","BD Drive",0,1,0));
  addParam(mpc::floatParam("snappy","SD Snappy",-1,1,0));
  addParam(mpc::floatParam("detuneLT","LT Detune",-1,1,0));
  addParam(mpc::floatParam("detuneHT","HT Detune",-1,1,0));
  jerzy::factoryPattern(engine);
 }
 void prepare(double sr,int) override {engine.prepare(sr);playing=false;}
 void reset() override {engine.stop();playing=false;}
 void process(mpc::ProcessContext& c) override {
  bool run=getBool(1)&&c.transport.valid&&c.transport.playing;
  if(c.transport.tempoValid)engine.sequencer.tempo(c.transport.bpm);
  if(run&&!playing)engine.sequencer.start();
  if(!run&&playing)engine.stop();
  playing=run;
  for(unsigned n=0;n<11;++n){engine.channel[n].gain=get(2+2*n);engine.channel[n].pan=get(3+2*n);}
  for(unsigned n:jerzy::Engine::synthParts){
   engine.channel[n].tune=get(tuneId[n]);
   engine.channel[n].decayPercent=get(decayId[n]);
  }
  for(int n=0;n<4;++n)engine.channel[n].character=get(42+n);
  float master=get(0);int event=0;
  for(int i=0;i<c.numFrames;++i){
   while(event<c.numMidiEvents&&c.midi[event].sampleOffset<=i){
    const auto& m=c.midi[event++];
    if(m.isNoteOn()&&m.note()>=36&&m.note()<=46)engine.trigger(unsigned(m.note()-36),m.velocity()/127.f);
    if(m.isAllNotesOff()){engine.stop();playing=false;}
   }
   auto f=engine.process();
   if(c.numOutputs>0)c.outputs[0][i]=f.left*master;
   if(c.numOutputs>1)c.outputs[1][i]=f.right*master;
  }
 }
};
MPC_PLUGIN_ENTRY(Drumlog)
