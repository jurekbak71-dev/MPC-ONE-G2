#ifdef DRUMLOG_STANDALONE
#include "../core/PadLights.hpp"
#else
#include "../core/PadOutput.hpp"
#endif
#include "mpc_plugin.h"
#include "../core/SongDisk.hpp"
#include "../core/LaneGroups.hpp"
#include "../core/FactoryPattern.hpp"
class Drumlog final: public mpc::Plugin {
#ifdef DRUMLOG_STANDALONE
public:
#endif
 jerzy::Engine engine;
 jerzy::PadLights rgb;
 std::array<int,11> tuneId{},decayId{};
 bool resumeState=false;
 bool displayDirty=false;
 // VST2 has no physical-pad origin flag. Reserve MIDI channel 16 for editing.
 bool editMidi(const mpc::MidiEvent& event) const {
#ifdef DRUMLOG_STANDALONE
  (void)event;return true;
#else
  return event.channel()==15;
#endif
 }
 int addParam(mpc::Param p){
  int i=numParams();
  // Only stable sound parameters are exposed as automatable. UI aliases and commands are not.
  p.automatable=i==0||(i>=2&&i<=70)||(i>=252&&i<=266)||(i>=268&&i<290)||(i>=Insert0&&i<Count)||(i>=Voices&&i<Head)||(i>=Clock0&&i<Value);
  return mpc::Plugin::addParam(p);
 }
 bool playing=false,clearHeld=false,recordGuard=false;
 int firstStep=0;
 jerzy::Motion pending;
 std::atomic<bool> restore{false};
#include "Edit.hpp"
#include "Live.hpp"
#include "Performance.hpp"
#include "Song.hpp"
#include "Library.hpp"
 static mpc::PluginInfo info(){
  mpc::PluginInfo i;i.name="Jerzy Drumlog Plugin v0.11.0";i.vendor="Jerzy Audio";
  i.uniqueId=MPC_FOURCC('J','D','L','1');i.version=1100;i.isInstrument=true;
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
  addParam(mpc::floatParam("sp1_attack","SP1 Attack",0,1,0));
  addParam(mpc::floatParam("sp1_decay","SP1 Decay",25,400,100));
  addParam(mpc::floatParam("sp1_tune","SP1 Tune",-12,12,0));
  addParam(mpc::floatParam("sp2_attack","SP2 Attack",0,1,0));
  addParam(mpc::floatParam("sp2_decay","SP2 Decay",25,400,100));
  addParam(mpc::floatParam("sp2_tune","SP2 Tune",-12,12,0));
  addParam(mpc::choiceParam("engine","Engine",{"VPM","Noise","User"}));
  addParam(mpc::floatParam("note","Note",0,127,64));
  addParam(mpc::floatParam("index","Index",0,1,.4f));
  addParam(mpc::choiceParam("ratio","Ratio",{"1/4","1/2","3/4","1x","2x","3x","4x","5x","6x","7x","8x","9x","10x","11x","12x","13x","14x","15x","16x"},4));
  addParam(mpc::floatParam("noise_mod","Noise Mod",0,1,0));
  addParam(mpc::floatParam("index_eg","Index EG",-1,1,.3f));
  addParam(mpc::choiceParam("envelope","Envelope",{"AR","ASR","Gate"}));
  addParam(mpc::floatParam("attack","Attack",0,1,0));
  addParam(mpc::floatParam("release","Release",.002f,3,.3f));
  addParam(mpc::choiceParam("algorithm","Algo",{"LPF2","LPF4","BPF2","BPF4","HPF2","HPF4","Decim"}));
  addParam(mpc::floatParam("color","Color",0,1,.5f));
  addParam(mpc::floatParam("peak","Peak",0,1,.25f));
  addParam(mpc::floatParam("user_morph","Morph",0,1,.5f));
  addParam(mpc::floatParam("delay","Delay",0,1,0));
  addParam(mpc::floatParam("delay_time","Delay Time",.01f,1,.25f));
  addParam(mpc::floatParam("feedback","Feedback",0,.92f,.35f));
  addParam(mpc::floatParam("reverb","Reverb",0,1,0));
  addParam(mpc::floatParam("room","Room",0,1,.55f));
  addParam(mpc::floatParam("master_drive","Master Drive",0,1,0));
  addParam(mpc::boolParam("motion","Motion",true));
  addParam(mpc::boolParam("record","Live Rec",false));
  addParam(mpc::choiceParam("part","Part",{"BD","SD","LT","HT","CH","OH","RS","CP","SP1","SP2","MULTI"}));
  std::vector<std::string> lanes;
  for(auto& spec:jerzy::Motion::specs)lanes.push_back(spec.name);
  addParam(mpc::choiceParam("lane","Lane",lanes));
  addParam(mpc::boolParam("clear_lane","Clear Lane",false));
  jerzy::factoryPattern(engine);
#ifdef DRUMLOG_STANDALONE
  engine.loadContent("Content");
  rgb.start("Content",true);
#else
  engine.loadContent(mpc::contentFolder());
  rgb.start(mpc::contentFolder());
#endif
  firstStep=numParams();
  const char* shortNames[]={"BD","SD","LT","HT","CH","OH","RS","CP","SP1","SP2","MULTI"};
  for(int t=0;t<11;t++)for(int k=0;k<16;k++){
   auto id="step"+std::to_string(t)+"_"+std::to_string(k);
   auto label=std::string(shortNames[t])+" "+std::to_string(k+1);
   addParam(mpc::boolParam(id.c_str(),label.c_str(),engine.sequencer.track[t].pattern[k].on));
  }
  addParam(mpc::choiceParam("usr_shape","User Wave",{"WAV","Saw Saw","Sqr Sqr","Tri Tri","Saw Sqr","Saw Tri","Sqr Tri","Ring 1","Ring 2","Ring 3"}));
  addParam(mpc::floatParam("usr_detune","Detune",-24,24,.08f));
  addParam(mpc::floatParam("usr_balance","Balance",0,1,.5f));
  addParam(mpc::choiceParam("usr_filter","Filter",{"LP","BP","HP"}));
  addParam(mpc::floatParam("usr_cutoff","Cutoff",0,1,.6f));
  addParam(mpc::floatParam("usr_resonance","Resonance",0,1,.25f));
  addParam(mpc::floatParam("usr_keytrack","Keytrack",0,1,0));
  addParam(mpc::choiceParam("usr_envShape","Mod EG",{"D","A1D","A2D"}));
  addParam(mpc::floatParam("usr_envTime","EG Time",.002f,3,.2f));
  addParam(mpc::floatParam("usr_pitchEG","Pitch EG",-1,1,0));
  addParam(mpc::floatParam("usr_cutEG","Cut EG",-1,1,0));
  addParam(mpc::choiceParam("usr_lfo","LFO",{"Tri","Saw","Sqr","Trap","Peak","Hold","Random"}));
  addParam(mpc::floatParam("usr_speed","LFO Hz",.05f,30,2));
  addParam(mpc::floatParam("usr_pitchLFO","Pitch LFO",-1,1,0));
  addParam(mpc::floatParam("usr_cutLFO","Cut LFO",-1,1,0));
  // Append new controls after all 267 legacy parameters, including step automation.
  addParam(mpc::boolParam("padFollow","Pad Follow",true));
  for(int t=0;t<11;t++){
   auto id=std::to_string(t);
   auto label=std::string(shortNames[t]);
   addParam(mpc::boolParam(("mute"+id).c_str(),(label+" Mute").c_str(),false));
   addParam(mpc::boolParam(("solo"+id).c_str(),(label+" Solo").c_str(),false));
  }
  initEdit();initLive();initPerformance();initGroove();initSong();
  addParam(mpc::boolParam("acousticKit","Acoustic",false));initLibrary();
 }
 bool formatValue(int index,float value,std::string& out)override{
  if(index>=Dynamic&&index<Dynamic+9){
   int id=routed[index-Dynamic];if(!id)return false;
   out=param(id).display(param(id).toPlain(value));return true;
  }
  if(index==ActiveLane){
   int k=activeName.load();out=k<0?"Empty":jerzy::Motion::specs[k].name;return true;
  }
  if(index==Value){
   unsigned t=getInt(73),k=getInt(74);
   if(!jerzy::Motion::valid(t,k)){out=k==5?"SP only":k==4?"BD-HT":"MULTI";return true;}
   float v=jerzy::Motion::scale(t,k,value);
   char buf[32];std::snprintf(buf,sizeof buf,"%.4g",double(v));
   out=k==18?jerzy::Effects::labels[int(v)]:buf;return true;
  }
  if(index>=TabTick&&index<TabTick+6){
   rendered.fetch_or(1u<<(index-TabTick));rgb.shown();out=" ";return true;
  }
  if(index==Probe){rgb.shown();out=" ";return true;}
  if(index==Port){out=jerzy::PadLights::names[std::clamp(int(value),0,6)];return true;}
  if(index==NextPad&&value==0){out="Ready";return true;}
  return false;
 }
 void prepare(double sr,int) override {pulseFrames=int(sr*.12);probePeriod=int(sr*.18);engine.prepare(sr);playing=false;}
 void saveExtraState(std::vector<uint8_t>& out) override {engine.motion.save(out);
  for(auto& x:snapshots)out.push_back(x.load(std::memory_order_relaxed));}
 void loadExtraState(const uint8_t* src,size_t size) override {
  if(!size||(*src!=1&&*src!=2))return;
  size_t header=(*src==1?11*256:pending.data.size())+1;
  size_t bytes=*src==1?BankData::legacySize:BankData::size;
  if(size==header+17*BankData::v2Size)bytes=BankData::v2Size;
  if(size!=header&&size!=header+17*bytes)return;
  restoringBank=size!=header;
  if(restoringBank)for(size_t i=0;i<17;i++){
   staging.slots[i].fill(0);
   std::copy_n(src+header+i*bytes,bytes,staging.slots[i].begin());
   if(bytes<BankData::size)BankData::upgrade(staging.slots[i]);
  }
  // Never erase or overwrite a restored pattern because a command was left armed.

  pending.load(src,header);restore.store(true);
 }
 void reset() override {
  engine.stop();playing=false;clearSong();rgb.held=0;
  confirmTrack=-1;cancelled=true;put(FetchTrack,0);put(StoreTrack,0);
  if(restore.exchange(false)){
   resumeState=true;
   if(restoringBank){
    engine.patterns=staging;
    BankData::apply(staging.slots[16],engine.sequencer,engine.motion);
    for(int i=0;i<17;i++)publish(i);
   }
   for(int i=Pads;i<Clock0;i++)last[i]=get(i);
   mapping.cancel(); // Restart unfinished learning from pad 1 on the next block.
   oldPart=-1;
   rendered=0;armed=focusPad=-1;groupWas=0;
   std::fill_n(selectedLane,11,0);std::fill_n(selectedGroup,11,0);
   for(int j=0;j<6;j++){ctrlWas[j]=getBool(Ctrl+j);if(ctrlWas[j])armed=j;}
   for(int i=Cycle;i<AutoBank;i++)if(getBool(i))set(i,0);
   for(int i=Copy16;i<Dynamic;i++)if(i!=OnlyLocks)set(i,0);
   primed=undoReady=haveClip=false;priorTrack=-1;std::fill_n(routed,9,0);
   motionInit=false;engine.motion.liveValue=false;probeFrames=probePeriod;
   for(int i=Write;i<Grid;i++)if(getBool(i))set(i,0);
   clearHeld=getBool(75);recordGuard=getBool(72);
   for(size_t i=0;i<pending.data.size();++i)engine.motion.data[i]=pending.data[i].load();
  }
 }
 void process(mpc::ProcessContext& c) override {
  libraryBlock(c);
  for(int t=0;t<11;t++)for(int k=0;k<16;k++)
   engine.sequencer.track[t].pattern[k].on=getBool(firstStep+t*16+k);
  if(engine.acoustic.enabled!=getBool(695)){
   engine.acoustic.reset();engine.acoustic.enabled=getBool(695);
  }
  mapping.layout=getInt(Map);
  for(int j=0;j<16;j++)mapping.saved[j]=getInt(Note0+j);
  liveInput(c);
  if(getInt(Bank)!=oldBank)put(AutoBank,0);
  if(getInt(MultiPage)&&getInt(73)!=10&&oldPart==getInt(73))put(73,10);
  route(false);edit();route(true);applyBus();
  bankCommands();
  bool clearing=getBool(ClearPoint)||getBool(Clear16)||getBool(ErasePart)||getBool(EraseStep)||getBool(75);
  if(mapping.layout!=getInt(Map))rgb.held=0;
  mapping.layout=getInt(Map);
  for(int j=0;j<16;j++)mapping.saved[j]=getInt(Note0+j);
  if(!getBool(Learn))mapping.cancel();
  else if(mapping.next<0)mapping.begin();
  if(getBool(RGB)||armed>=0){
   probeFrames-=c.numFrames;
   // The port belongs to the device. Refresh it on UI ticks, after state restoration.
   if(probeFrames<=0){
    for(int j=0;j<6;j++)put(TabTick+j,1-getInt(TabTick+j));
    put(Port,getBool(RGB)?int(rgb.state.load()):0);probeFrames=probePeriod;
   }
  }else{probeFrames=0;put(Port,0);}
  for(int t=0;t<11;t++){
   int id=Insert0+t*6;auto& fx=engine.inserts[t];
   fx.sync=getBool(Clock0+t*2);fx.division=getInt(Clock0+t*2+1);
   if(c.transport.tempoValid)fx.tempo(c.transport.bpm);
   fx.delay=get(id);fx.time=get(id+1);fx.feedback=get(id+2);
   fx.reverb=get(id+3);fx.room=get(id+4);fx.drive=get(id+5);
  }
  bool run=getBool(1)&&c.transport.valid&&c.transport.playing;
  if(c.transport.tempoValid)engine.sequencer.tempo(c.transport.bpm);
  if(run&&!playing){
   if(resumeState&&getInt(Head))engine.sequencer.resume(getInt(73),16*getInt(Bank)+getInt(Head)-1);
   else engine.sequencer.start();
  }
  resumeState=false;
  if(!run&&playing)engine.stop();
  if(!run){queued=pos=-1;pass=0;chaining=finished=false;}
  if(run&&getBool(Song)&&!chaining)beginSong();
  if(!getBool(Song)&&chaining){chaining=false;pos=-1;pass=0;if(finished&&run)engine.sequencer.start();finished=false;}
  playing=run;
  for(int j=0;j<16;j++){
   bool was=lit[j];
   if(getBool(Launch+j)&&!was){requestSlot(j);break;}
  }
  for(unsigned n=0;n<11;++n){engine.channel[n].gain=get(2+2*n);engine.channel[n].pan=get(3+2*n);
   engine.channel[n].mute=getBool(268+2*n);
   engine.channel[n].solo=getBool(269+2*n);
  }
  for(unsigned n:jerzy::Engine::synthParts){
   engine.channel[n].tune=get(tuneId[n]);
   engine.channel[n].decayPercent=get(decayId[n]);
  }
  for(int n=0;n<4;++n)engine.channel[n].character=get(42+n);
  engine.channel[8].attack=get(46);
  engine.channel[8].decayPercent=get(47);
  engine.channel[8].tune=get(48);
  engine.channel[9].attack=get(49);
  engine.channel[9].decayPercent=get(50);
  engine.channel[9].tune=get(51);
  engine.multi.mode=getInt(52);
  engine.multi.note=get(53);
  engine.multi.index=get(54);
  engine.multi.ratio=getInt(55);
  engine.multi.noise=get(56);
  engine.multi.mod=get(57);
  engine.multi.eg=getInt(58);
  engine.multi.attack=get(59);
  engine.multi.release=get(60);
  engine.multi.algo=getInt(61);
  engine.multi.color=get(62);
  engine.multi.peak=get(63);
  engine.multi.morph=get(64);
  engine.fx.delay=get(65);
  engine.fx.time=get(66);
  engine.fx.feedback=get(67);
  engine.fx.reverb=get(68);
  engine.fx.room=get(69);
  engine.fx.drive=get(70);
  engine.motion.enabled=getBool(71);
  if(!getBool(72))recordGuard=false;
  engine.motion.record=getBool(72)&&!recordGuard;
  if(engine.motion.record)put(StepRec,0);
  engine.motion.stepRec=getBool(StepRec);
  engine.motion.target=getInt(73);
  engine.motion.lane=getInt(74);

  bool clear=getBool(firstStep-1);
  if(clear&&!clearHeld)engine.motion.clear(engine.motion.target,engine.motion.lane);
  clearHeld=clear;if(clear)put(75,0);

  engine.multi.shape=getInt(252);
  engine.multi.detune=get(253);
  engine.multi.balance=get(254);
  engine.multi.filter=getInt(255);
  engine.multi.cutoff=get(256);
  engine.multi.resonance=get(257);
  engine.multi.keytrack=get(258);
  engine.multi.envShape=getInt(259);
  engine.multi.envTime=get(260);
  engine.multi.pitchEG=get(261);
  engine.multi.cutEG=get(262);
  engine.multi.lfo=getInt(263);
  engine.multi.speed=get(264);
  engine.multi.pitchLFO=get(265);
  engine.multi.cutLFO=get(266);
  if(!controlBlock&&engine.motion.stepRec&&mapping.next<0){
   for(int j=0;j<c.numMidiEvents;j++)if(c.midi[j].isNoteOn()&&editMidi(c.midi[j])){
    int n=padIndex(c.midi[j].note(),true);if(n>=0)put(Cursor,n+1);
   }
  }
  if(clearing){engine.motion.touched.fill(false);engine.motion.liveValue=false;primed=false;}
  else captureMotion();
  motionEdit(clearing);
  if(clearing){rememberClear(false);snapshot();}
  for(int j=Copy16;j<Dynamic;j++)if(j!=OnlyLocks&&getNormalised(j)!=0){set(j,0);displayDirty=true;}
  float master=get(0);int event=0;
  const int initialPart=getInt(73);
  int selected=initialPart;
  const bool follow=getBool(267)&&!engine.motion.record;
  bool padChange=false;
  for(int i=0;i<c.numFrames;++i){
   while(event<c.numMidiEvents&&c.midi[event].sampleOffset<=i){
    const auto& m=c.midi[event++];
    if(m.isNoteOn()||m.isNoteOff()){
     bool editing=editMidi(m);
     int n=editing?padIndex(m.note(),m.isNoteOn()):mapping.index(m.note());
     if(n>=0||mapping.next>=0)rgb.touch(n,m.isNoteOn()&&mapping.next<0);
     if(m.isNoteOff()){if(!editing||!controlBlock||n<0)engine.multi.off(m.note());continue;}
     if(editing&&mapping.next>=0){
      if(controlBlock)continue;
      if(mapping.learn(m.note())){
       for(int j=0;j<16;j++)put(Note0+j,mapping.saved[j]);
       put(Map,2);put(Learn,0);
      }
      continue;
     }
     if(editing&&n>=0&&(controlBlock||engine.motion.stepRec))continue;
     if(editing&&n>=0&&pad(36+n,m.velocity(),selected)){padChange=true;continue;}
     if(n>=0&&n<11){
      if(follow)selected=n;
      engine.trigger(unsigned(n),m.velocity()/127.f);
     }else if(n>=11||m.note()>46)engine.trigger(10,m.velocity()/127.f,m.note());
    }
    if(m.isAllNotesOff()){rgb.held=0;engine.stop();playing=false;clearSong();}
   }
   if(playing&&(queued>=0||chaining))songTick();
   auto f=engine.process();
   if(c.numOutputs>0)c.outputs[0][i]=f.left*master;
   if(c.numOutputs>1)c.outputs[1][i]=f.right*master;
  }

  if(selected!=initialPart&&getInt(73)==initialPart){
   put(73,float(selected));padChange=true;
  }
  int head=engine.playhead[engine.motion.stepRec?jerzy::Motion::owner(getInt(73),getInt(74)):unsigned(getInt(73))];
  if(getBool(AutoBank)&&playing&&head>=0&&head/16!=getInt(Bank)){
   put(Bank,head/16);padChange=true;
  }
  if(padChange||getInt(Bank)!=oldBank||getInt(Cursor)!=oldCursor)edit(true);
  route(true);
  if(padChange||engine.motion.record){syncLane();motionDisplay();}
  int pos=engine.playhead[engine.motion.stepRec?jerzy::Motion::owner(getInt(73),getInt(74)):unsigned(getInt(73))]-16*getInt(Bank);
  put(Head,playing&&pos>=0&&pos<16?pos+1:0);
  put(NextPad,mapping.next+1);
  songDisplay();
  if(displayDirty){displayDirty=false;requestDisplayUpdate();}
  showControl();
  rgb.update(engine,armed>=0?6:getInt(Pads),getInt(73),getInt(Bank),playing,getBool(RGB),mapping.next);
 }
};
#ifndef DRUMLOG_STANDALONE
MPC_PLUGIN_ENTRY(Drumlog)
#endif
