// Append only. Existing projects and automation keep the v0.7 indices.
enum {AutoBank=623,BankMidi,Copy16,Paste16,DoubleLen,OnlyLocks,Clear16,UndoLocks,ClearPoint,Dynamic};
using M=jerzy::Motion;
std::array<jerzy::Sequencer::Step,16> clip{};
unsigned char locks[M::master][16]{};
std::array<jerzy::Sequencer::Step,16> erasedSteps{};
int erasedTrack=-1,erasedOffset=0;
bool haveClip=false,undoReady=false,primed=false;
std::array<unsigned char,11*M::stride> removed{};
std::atomic<int> routed[9]{};
float routedValue[9]{},previous[M::count]{};
int priorTrack=-1;
void initPerformance(){
 addParam(mpc::boolParam("autoBank","Auto",false));
 addParam(mpc::choiceParam("bankMidi","A-D MIDI",{"Off","0-63","36-99","CTRL"}));
 for(auto n:{"Copy 16","Paste 16","Double","Locks Only","Clear 16","Undo CLR","Clr Point"})
  addParam(mpc::boolParam(n,n,false));
 for(int i=0;i<9;i++)addParam(mpc::floatParam(("route"+std::to_string(i)).c_str(),"Route",0,1,0));
}
void route(bool refresh){
 static constexpr int table[][7]={
  {53,59,60,55,54,57,56},{53,59,60,55,54,57,56},{61,62,63,58,59,60,56},
  {64,53,58,59,60,40,41},{252,253,254,53,58,59,60},
  {255,256,257,258,259,260,262},{263,264,265,266,261,260,259}};
 int t=getInt(73);
 for(int j=0;j<9;j++){
  int id=j<7?table[getInt(MultiPage)][j]:j==7?(getBool(DlySync)?int(Division):int(Time)):
    t<4?42+t:t==8?46:t==9?49:Send;
  int p=Dynamic+j;
  if(!refresh&&priorTrack==t&&routed[j]==id&&get(p)!=routedValue[j]&&(j>=7||t==10))
   put(id,param(id).toPlain(get(p)));
  routed[j]=id;put(p,getNormalised(id));routedValue[j]=get(p);
 }
}
int padIndex(int note,bool press){
 if(getInt(BankMidi)>0&&getInt(BankMidi)<3&&!controlBlock&&mapping.next<0&&(getInt(Pads)==4||getBool(StepRec))){
  int q=note-(getInt(BankMidi)==2?36:0);
  if(q<0||q>=64)return -1;
  if(press){put(AutoBank,0);put(Bank,q/16);}
  return q%16;
 }
 return mapping.index(note);
}
void rememberClear(bool before){
 auto& m=engine.motion;
 for(size_t j=0;j<removed.size();j++){
  if(before)removed[j]=m.data[j].load();
  else if(m.data[j].load())removed[j]=0;
 }
 if(before)erasedTrack=-1;
 undoReady=!before;
}
void bankCommands(){
 auto& m=engine.motion;auto& seq=engine.sequencer;
 unsigned t=getInt(73),b=16*getInt(Bank);
 auto& tr=seq.track[t];
 bool only=getBool(OnlyLocks),dirty=false;
 if(getBool(Copy16)){
  for(unsigned i=0;i<16;i++){
   clip[i]=tr.pattern[b+i];
   for(unsigned k=0;k<M::master;k++)locks[k][i]=m.get(t,k,b+i);
  }
  haveClip=true;
 }
 if(getBool(UndoLocks)&&!undoReady&&engine.patterns.undoTarget>=0){
  auto& bank=engine.patterns;
  if(BankData::capture(seq,m)==bank.afterClear){BankData::apply(bank.beforeClear,seq,m);dirty=true;}
  bank.undoTarget=-1;
 }
 if(getBool(UndoLocks)&&undoReady){
  for(size_t j=0;j<removed.size();j++)if(removed[j]&&!m.data[j].load())m.data[j]=removed[j];
  if(erasedTrack>=0){
   auto& row=seq.track[erasedTrack];
   for(unsigned j=0;j<16;j++)if(!row.pattern[erasedOffset+j].on)row.pattern[erasedOffset+j]=erasedSteps[j];
  }
  undoReady=false;dirty=true;
 }
 if(getBool(ClearPoint)||getBool(Clear16)||getBool(ErasePart)||getBool(EraseStep)||getBool(75))rememberClear(true);
 if(getBool(ClearPoint))m.data[M::index(t,getInt(74),b+getInt(Cursor)-1)]=0;
 if((getBool(Paste16)&&haveClip)||getBool(Clear16)){
  bool del=getBool(Clear16);
  if(del&&!only){
   erasedTrack=t;erasedOffset=b;
   std::copy_n(tr.pattern.begin()+b,16,erasedSteps.begin());
  }
  for(unsigned j=0;j<16;j++){
   if(!only)tr.pattern[b+j]=del?jerzy::Sequencer::Step{}:clip[j];
   for(unsigned k=0;k<M::master;k++)if(M::valid(t,k))m.data[M::index(t,k,b+j)]=del?0:locks[k][j];
  }
  if(!del&&!only)tr.length=std::max(tr.length,b+16);
  dirty=true;
 }
 if(getBool(DoubleLen)){
  for(unsigned u=0;u<11;u++){
   auto& row=seq.track[u];unsigned n=row.length;
   for(unsigned j=n;j<std::min(64u,n*2);j++){
    row.pattern[j]=row.pattern[j-n];
    for(unsigned k=0;k<M::count;k++)if(M::owner(u,k)==u&&M::valid(u,k))
     m.data[M::index(u,k,j)]=m.get(u,k,j-n);
   }
   row.length=std::min(64u,n*2);
  }
  put(AllLength,seq.track[0].length);last[AllLength]=get(AllLength);dirty=true;
 }
 if(dirty){writeHits();seq.changed();snapshot();edit(true);}
}
void captureMotion(){
 static constexpr int knobs[]={Tune,Decay,Gain,Pan,Color,Attack,Tone,Punch,Send,Model,Drive,Cutoff,Res,Filter,Delay,Time,Feedback,DlySync,Division,DelayMode,Reverb,Room,Space,53,54,55,56,57,59,60,62,63,64,253,254,256,257,258,261,262,264,265,266,260,519,520,521,522,523,524,525,526};
 auto& m=engine.motion;int t=getInt(73);
 m.touchOnly=true;
 if(!m.record||!playing||priorTrack!=t)m.touched.fill(false);
 for(unsigned k=0;k<M::count;k++){
  if(!M::valid(t,k))continue;
  int id=knobs[k];float v=get(id);
  if(primed&&priorTrack==t&&v!=previous[k]&&(m.stepRec||(m.record&&playing))){
   float norm=M::norm(t,k,v);
   int pos=m.stepRec?16*getInt(Bank)+getInt(Cursor)-1:engine.playhead[M::owner(t,k)];
   if(pos>=0)m.write(t,k,pos,norm);
   if(m.record){m.touched[k]=pos<0;m.values[k]=norm;}
   else{
    put(id,previous[k]);
    if(id==Tune)put(tuneId[t],previous[k]);
    if(id==Decay)put(decayId[t],previous[k]);
    if(id==Gain||id==Pan)put(2+2*t+id-Gain,previous[k]);
    if(id>=Delay&&id<=Drive)put(Insert0+t*6+id-Delay,previous[k]);
    if(id>=Model&&id<=Res)put(Voices+t*9+id-Model,previous[k]);
    if(id==DlySync||id==Division)put(Clock0+t*2+id-DlySync,previous[k]);
    engine.control(t,k)=previous[k];
    if(id==Color)put(42+t,previous[k]);
    if(id==Attack)put(t==8?46:49,previous[k]);
   }
   m.lane=k;put(74,k);put(Group,0);m.liveValue=false;
  }
  previous[k]=get(id);
 }
 priorTrack=t;primed=true;
}
enum {Groove0=641,TabTick=648};
std::atomic<unsigned> rendered{0};
int lastGroove[7]={0,0,70,0,0,2,0};
void initGroove(){
 addParam(mpc::choiceParam("feel","Groove",{"Global","Straight","Swing","Shuffle","Loose","Funk","Push","Late"}));
 addParam(mpc::choiceParam("feelGrid","Grid",{"Step","1/8","1/16","1/32"}));
 addParam(mpc::intParam("feelDepth","Depth",0,100,70));
 addParam(mpc::intParam("feelTQ","Time Q",0,100,0));
 addParam(mpc::intParam("feelVQ","Vol Q",0,100,0));
 addParam(mpc::choiceParam("feelSteps","Levels",{"2","4","8","16","32"},2));
 addParam(mpc::intParam("feelAcc","Accent",0,100,0));
 for(int i=0;i<6;i++)addParam(mpc::boolParam(("tabTick"+std::to_string(i)).c_str(),"View",false));
}
bool syncGroove(int t,bool refresh){
 auto& v=engine.sequencer.track[t].groove.v;
 bool dirty=false;
 for(int k=0;k<jerzy::Groove::Count;k++){
  int id=Groove0+k;
  if(!refresh&&getInt(id)!=lastGroove[k]){v[k]=getInt(id);dirty=true;}
  put(id,v[k]);lastGroove[k]=v[k];
 }
 return dirty;
}
