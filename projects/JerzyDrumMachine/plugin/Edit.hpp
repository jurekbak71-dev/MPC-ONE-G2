// Included in Drumlog's private section. Legacy automation indices stay unchanged.
enum Edit {
 Pads=290,Slot,Bank,Cursor,Length,Rate,Triplet,Poly,Velocity,Chance,Offset,Repeat,Alt,Ramp,
 Gain,Pan,Tune,Decay,Mute,Solo,Color,Attack,Delay,Time,Feedback,Reverb,Room,Drive,
 Save,Load,ClearPart,ClearAll,Sync,Copy,Paste,Random,AllLength,Swing,Step0,Insert0=Step0+16,Count=Insert0+66
};
using BankData=jerzy::Patterns;
using Image=BankData::Image;
std::vector<std::atomic<uint8_t>> snapshots=std::vector<std::atomic<uint8_t>>(17*BankData::size);
BankData staging;
enum {MultiPage=410,Model,Tone,Punch,Send,DelayMode,Space,Filter,Cutoff,Res,Voices,MasterDJ=Voices+99,Head=MasterDJ+8};
enum {RGB=528,Learn,Map,DlySync,Division,Port,NextPad,Probe,Note0,Clock0=Note0+16};
std::array<float,Clock0> last{};
jerzy::PadMap mapping;
int probeFrames=0,probePeriod=22050;
bool restoringBank=false;
int oldPart=0,oldBank=0,oldCursor=0;
void publish(unsigned slot){
 auto& src=engine.patterns.slots[slot];
 for(size_t k=0;k<src.size();++k)snapshots[slot*src.size()+k].store(src[k],std::memory_order_relaxed);
}
void snapshot(){
 engine.patterns.slots[16]=BankData::capture(engine.sequencer,engine.motion);publish(16);
}
enum {Value=574,StepRec,Write,EraseStep,ErasePart,NextLock,Grid};
bool motionInit=false,gridState[16]{};
float lastValue=0;
int lastLane=-1,lastTrack=-1;
void motionDisplay(){
 auto& m=engine.motion;
 unsigned t=getInt(73),k=getInt(74),b=getInt(Bank)*16,s=b+getInt(Cursor)-1;
 for(unsigned j=0;j<16;j++){
  gridState[j]=m.get(t,k,b+j)!=0;put(Grid+j,gridState[j]);
 }
 put(Value,m.record&&m.liveValue?m.live:engine.position(t,k,s));
 lastValue=get(Value);lastLane=k;lastTrack=t;motionInit=true;
}
void motionEdit(bool clearing=false){
 auto& m=engine.motion;
 unsigned t=m.target,k=m.lane;
 if(motionInit)for(int j=0;j<16;j++)if(getBool(Grid+j)!=gridState[j]){put(Cursor,j+1);break;}
 unsigned s=getInt(Bank)*16+getInt(Cursor)-1;
 if(getBool(NextLock)){k=m.lane=m.next(t,s);put(74,k);}
 if(!m.record||lastLane!=int(k)||lastTrack!=int(t))m.liveValue=false;
 bool moved=motionInit&&std::abs(get(Value)-lastValue)>.00001f;
 if(getInt(Group)==Groups::Active&&activeName.load()<0){m.record=false;}
 else if(getBool(ErasePart))m.erase(t,-1);
 else if(getBool(EraseStep)){
  if(k>=jerzy::Motion::master)m.data[m.index(t,k,s)]=0;
  else m.erase(t,s);
 }else if(clearing){
  m.liveValue=false;m.touched.fill(false);
 }else if(m.record){
  if(moved){
   m.live=get(Value);m.liveValue=true;m.values[k]=m.live;
   int h=engine.playhead[jerzy::Motion::owner(t,k)];
   m.touched[k]=playing&&h<0;
   if(playing&&h>=0)m.write(t,k,h,m.live);
  }
 }else if((moved&&m.stepRec)||getBool(Write)){
  m.write(t,k,s,moved?get(Value):engine.position(t,k,s));
 }
 for(int j=Write;j<Grid;j++)if(getBool(j))put(j,0);
 if(getInt(Group)&&(getInt(74)!=lastLane||getInt(Group)==Groups::Active))syncLane();
 motionDisplay();
}
void initEdit(){
 auto choice=[this](const char* id,std::vector<std::string> opts,int init=0){addParam(mpc::choiceParam(id,id,opts,init));};
 auto number=[this](const char* id,int lo,int hi,int value){addParam(mpc::intParam(id,id,lo,hi,value));};
 auto button=[this](const char* id,bool value=false){addParam(mpc::boolParam(id,id,value));};
 auto knob=[this](const char* id,float lo,float hi,float value){addParam(mpc::floatParam(id,id,lo,hi,value));};
 choice("Pad Mode",{"Play","Mute","Solo","Select","Steps","Patterns"});
 number("Slot",1,16,1);choice("Bank",{"A","B","C","D"});number("Step",1,16,1);
 number("Length",1,64,16);choice("Rate",{"1/8","1/16","1/32"},1);
 button("Triplet");button("Poly",true);
 number("Velocity",0,100,80);number("Chance",0,100,100);number("Offset",-50,49,0);
 number("Ratchet",1,4,1);
 choice("Alternate",{"Always","10","01","100","010","110","001","101","011",
  "1000","0100","1100","0010","1010","0110","1110","0001","1001","0101","1101","0011","1011","0111"});
 number("Ramp",-100,100,0);
 knob("Gain",0,1,.65f);knob("Pan",-1,1,0);knob("Tune",-12,12,0);knob("Decay",25,400,100);
 button("Mute");button("Solo");knob("Character",-1,1,0);knob("Sample Attack",0,1,0);
 const char* labels[]={"Dly Mix","Time","Feedback FX","Rev Mix","Room Size","FX Drive"};
 float low[]={0,.01f,0,0,0,0},high[]={1,1,.92f,1,1,1},initial[]={0,.25f,.35f,0,.55f,0};
 for(int k=0;k<6;k++)knob(labels[k],low[k],high[k],initial[k]);
 for(auto label:{"Save","Load","Clear Part","Clear Pattern","Sync","Copy","Paste","Random"})button(label);
 number("All Length",1,64,16);number("Swing",0,49,0);
 for(int k=0;k<16;k++)button(("Hit "+std::to_string(k+1)).c_str(),engine.sequencer.track[0].pattern[k].on);
 for(int t=0;t<11;t++)for(int k=0;k<6;k++)
  knob(("P"+std::to_string(t+1)+" "+labels[k]).c_str(),low[k],high[k],initial[k]);
 tuneId[8]=48;tuneId[9]=51;decayId[8]=47;decayId[9]=50;
 choice("Multi Edit",{"Off","VPM","Noise","WAV","Dual","Filter","LFO"});
 auto partParams=[&](std::string prefix){
  auto add=[&](const char* n,float lo,float hi,float d){knob((prefix+n).c_str(),lo,hi,d);};
  choice((prefix+"Model").c_str(),{"Classic","Warm","Bright"});
  add("Tone",-1,1,0);add("Punch",0,1,0);add("Send",0,1,1);
  choice((prefix+"Dly Type").c_str(),{"Digi Mono","Digi Stereo","Analog","Tape"});
  choice((prefix+"Rev Type").c_str(),{"Room","Hall","Plate","Spring"});
  choice((prefix+"Filter FX").c_str(),{"Off","LPF","HPF","BPF"});
  add("Cut Hz",30,18000,8000);add("Res",0,1,.15f);
 };
 partParams("");
 for(int t=0;t<11;t++)partParams("P"+std::to_string(t+1)+" ");
 knob("DJ Filter",-1,1,0);knob("Comp dB",-48,0,0);knob("Ratio C",1,16,4);
 knob("Atk ms",1,80,10);knob("Rel ms",20,800,120);
 for(auto n:{"Low dB","Mid dB","High dB"})knob(n,-12,12,0);
 number("Playhead",0,16,0);
 button("Pad RGB");button("Learn");choice("Pad Map",{"36-51","One G2","User"});
 button("Dly Sync");choice("Division",std::vector<std::string>(jerzy::Effects::labels,jerzy::Effects::labels+12),5);
 number("RGB Out",0,6,0);number("Hit Pad",0,16,0);number("View Tick",0,1,0);
 for(int j=0;j<16;j++)number(("Pad Key "+std::to_string(j+1)).c_str(),0,127,mapping.saved[j]);
 for(int j=1;j<=11;j++){
  button(("Dly sync "+std::to_string(j)).c_str());
  number(("Dly div "+std::to_string(j)).c_str(),0,11,5);
 }
 knob("Value",0,1,.5f);button("Step Rec");button("Write");button("Clr Step");button("Clr Motion");button("Next Lock");
 for(int j=0;j<16;j++)button(("Lock "+std::to_string(j+1)).c_str());
 for(auto& x:snapshots)x.store(0);
 engine.patterns.save(engine.sequencer,engine.motion);publish(0);snapshot();
 for(int i=Pads;i<Clock0;i++)last[i]=get(i);
}
void put(int i,float v){
 if(std::abs(get(i)-v)>.0001f){set(i,v);displayDirty=true;}
}
void writeHits(){
 for(int t=0;t<11;t++)for(int k=0;k<16;k++)put(firstStep+t*16+k,engine.sequencer.track[t].pattern[k].on);
}
void recall(int slot){
 undoReady=false;engine.patterns.slot=slot;engine.patterns.recall(engine.sequencer,engine.motion);
 writeHits();snapshot();put(Slot,slot+1);put(Swing,engine.sequencer.swing);
}
void edit(bool refresh=false){
 auto& seq=engine.sequencer;
 int t=getInt(73),b=getInt(Bank),k=getInt(Cursor)-1;
 if(!refresh&&t==oldPart&&b==oldBank){
  for(int j=0;j<16;j++)if(get(Step0+j)!=last[Step0+j]){k=j;put(Cursor,j+1);break;}
 }
 auto& tr=seq.track[t];auto& h=tr.pattern[b*16+k];
 auto changed=[&](int i){return !refresh&&get(i)!=last[i];};
 auto command=[&](int i){return changed(i)&&getBool(i);};
 bool replace=false,dirty=false;
 if(t!=oldPart&&engine.patterns.undoTarget!=11)engine.patterns.undoTarget=-1;
 engine.patterns.slot=getInt(Slot)-1;
 if(command(Load)){int n=engine.patterns.slot;put(Load,0);requestSlot(n);replace=true;}
 if(command(ClearAll)||command(ClearPart)){
  unsigned part=command(ClearAll)?11:t;
  auto& bank=engine.patterns;
  auto current=BankData::capture(seq,engine.motion);
  if(bank.undoTarget!=int(part)||current!=bank.afterClear){bank.beforeClear=current;bank.undoTarget=int(part);}
  BankData::clear(seq,engine.motion,part);bank.afterClear=BankData::capture(seq,engine.motion);
  engine.motion.touched.fill(false);engine.motion.liveValue=false;primed=false;
  undoReady=false;replace=dirty=true;
 }
 if(command(Copy))engine.copyPart(t);
 if(command(Paste)&&engine.copied){engine.pastePart(t);replace=dirty=true;}
 if(command(Random)){engine.randomPart(t);replace=dirty=true;}
 if(command(Sync))seq.sync(t);
 if(replace)writeHits();
 if(changed(AllLength)){
  for(auto& row:seq.track)row.length=getInt(AllLength);
  seq.rewind();dirty=true;
 }
 if(changed(Swing)){seq.swing=getInt(Swing);dirty=true;}
 bool newPart=t!=oldPart||refresh;
 bool newPage=newPart||b!=oldBank||replace;
 bool newStep=newPage||k!=oldCursor;
 auto field=[&](int i,auto& value,bool reset,float multiplier=1.f){
  if(changed(i)&&!reset){value=get(i)/multiplier;dirty=true;}
  else put(i,value*multiplier);
 };
 field(Length,tr.length,replace||newPart||changed(AllLength));
 field(Rate,tr.rate,replace||newPart);field(Triplet,tr.triplet,replace||newPart);field(Poly,tr.poly,replace||newPart);
 if(!newPart&&(changed(Length)||changed(Rate)||changed(Triplet)||changed(Poly)))seq.rewind();
 field(Velocity,h.velocity,newStep,100);field(Chance,h.probability,newStep,100);
 field(Offset,h.offset,newStep);field(Repeat,h.ratchet,newStep);field(Alt,h.alternate,newStep);field(Ramp,h.ramp,newStep);
 for(int j=0;j<16;j++){
  bool& on=tr.pattern[b*16+j].on;
  if(changed(Step0+j)&&!newPage){
   on=getBool(Step0+j);dirty=true;
   if(!b)put(firstStep+16*t+j,on);
   if(on&&tr.length<unsigned(b*16+j+1)){tr.length=b*16+j+1;put(Length,tr.length);seq.rewind();}
  }else put(Step0+j,on);
 }
 auto link=[&](int alias,int target){
  if(!newPart&&changed(alias))put(target,get(alias));
  put(alias,get(target));
 };
 link(DlySync,Clock0+2*t);link(Division,Clock0+2*t+1);
 link(Gain,2+2*t);link(Pan,3+2*t);link(Tune,tuneId[t]);link(Decay,decayId[t]);
 link(Mute,268+2*t);link(Solo,269+2*t);
 if(t<4)link(Color,42+t);
 if(t==8||t==9)link(Attack,t==8?46:49);
 for(int j=0;j<6;j++)link(Delay+j,Insert0+6*t+j);
 for(int j=0;j<9;j++)link(Model+j,Voices+9*t+j);
 // One selector drives both the visible controls and their actual sound source.
 int group=getInt(MultiPage);
 if(t!=10)put(MultiPage,0);
 else if(changed(MultiPage)&&group){
  put(52,group==1?0:group==2?1:2);
  if(group==3)put(252,0);
  else if(group>=4&&!getInt(252))put(252,1);
 }else{
  int source=getInt(52);
  put(MultiPage,source<2?source+1:!getInt(252)?3:std::max(group,4));
 }
 if(syncGroove(t,newPart||replace))dirty=true;
 if(command(Save)){engine.patterns.save(seq,engine.motion);publish(engine.patterns.slot);}
 if(dirty){snapshot();seq.changed();}
 for(int i=Save;i<=Random;i++)if(getBool(i))put(i,0);
 oldPart=t;oldBank=b;oldCursor=k;
 for(int i=Pads;i<Clock0;i++)last[i]=get(i);
}
bool pad(int note,int velocity,int& selected){
 if(note<36||note>51||!velocity)return false;
 int n=note-36,mode=getInt(Pads);
 if(!mode)return false;
 if(mode==4){
  int bank=getInt(Bank);auto& tr=engine.sequencer.track[selected];
  auto& h=tr.pattern[bank*16+n];h.on=!h.on;
  if(!bank)put(firstStep+16*selected+n,h.on);
  if(h.on&&tr.length<unsigned(bank*16+n+1)){tr.length=bank*16+n+1;engine.sequencer.rewind();}
  put(Cursor,n+1);snapshot();
 }else if(mode==5){if(!engine.motion.record)requestSlot(n);}
 else if(n<11){
  if(mode==3){if(!engine.motion.record)selected=n;}
  else{
   int id=268+2*n+(mode==2);put(id,!getBool(id));
   engine.channel[n].mute=getBool(268+2*n);engine.channel[n].solo=getBool(269+2*n);
  }
 }
 return true;
}
void applyBus(){
 for(int t=0;t<11;t++){
  int base=Voices+9*t;auto& sh=engine.shapes[t];auto& fx=engine.inserts[t];
  sh.model=getInt(base);sh.tone=get(base+1);sh.punch=get(base+2);sh.send=get(base+3);
  fx.delayKind=getInt(base+4);fx.space=getInt(base+5);fx.filterKind=getInt(base+6);
  fx.cut=get(base+7);fx.res=get(base+8);
 }
 auto& b=engine.bus;b.dj=get(MasterDJ);b.threshold=get(MasterDJ+1);b.ratio=get(MasterDJ+2);
 b.attack=get(MasterDJ+3);b.release=get(MasterDJ+4);
 b.low=get(MasterDJ+5);b.mid=get(MasterDJ+6);b.high=get(MasterDJ+7);
}
