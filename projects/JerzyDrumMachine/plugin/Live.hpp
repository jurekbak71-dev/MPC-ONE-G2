// Explicit per-tab arm avoids guessing the host's current screen from MIDI.
using Groups=jerzy::LaneGroups;
enum {Group=596,ActiveLane=606,Ctrl=607,Cycle=613};
inline static constexpr int cycles[]={73,290,Bank,Model,Rate,Filter,DelayMode,Space,Group,74};
inline static constexpr int gridMap[6][8]={
 {73,Pads,Tune,Decay,Model,Tone,Mute,Solo},
 {73,Pads,Tune,Decay,Model,Tone,Mute,Solo},
 {73,Pads,Tune,Decay,Velocity,Chance,Mute,Solo},
 {Slot,Bank,AllLength,Length,Velocity,Chance,Alt,Ramp},
 {73,Filter,DelayMode,Delay,Space,Reverb,Gain,Pan},
 {Group,74,Value,Cursor,71,Write,StepRec,72}
};
int armed=-1,focusPad=-1,groupWas=0;
int selectedLane[11]{},selectedGroup[11]{},aliasWas[Groups::Count]{};
bool ctrlWas[6]{};
std::atomic<int> activeName{-1};
void initLive(){
 std::vector<std::string> names(Groups::names,Groups::names+Groups::Count);
 addParam(mpc::choiceParam("motionGroup","Group",names));
 for(int g=1;g<Groups::Active;g++){
  auto l=Groups::list(engine.motion,0,g,true);names.clear();
  for(unsigned j=0;j<l.size;j++)names.push_back(jerzy::Motion::specs[l.keys[j]].name);
  addParam(mpc::choiceParam(("groupLane"+std::to_string(g)).c_str(),"Lane",names));
 }
 addParam(mpc::intParam("activeLane","Active",0,51,0));
 for(auto n:{"Drums","Sample","Multi","Seq","FX","Mix"})
  addParam(mpc::boolParam(("ctrl"+std::string(n)).c_str(),("CTRL "+std::string(n)).c_str(),false));
 for(int i:cycles)addParam(mpc::boolParam(("cycle"+std::to_string(i)).c_str(),"+",false));
}
void changeLane(int delta){
 int g=getInt(Group),t=getInt(73);
 auto l=Groups::list(engine.motion,t,g);
 if(!l.size)return;
 int i=l.find(getInt(74)),size=int(l.size);
 put(74,l.keys[i<0?0:(i+delta+size)%size]);
}
void syncLane(){
 unsigned t=getInt(73);int g=getInt(Group),k=getInt(74);
 bool external=motionInit&&k!=lastLane;
 if(motionInit&&lastTrack!=int(t)&&!external&&g==groupWas){
  g=selectedGroup[t];k=selectedLane[t];
 }
 if(!Groups::available(t,g))g=t==10?Groups::Multi:t>=8?Groups::Sample:Groups::Drums;
 auto& m=engine.motion;
 if(!g&&!jerzy::Motion::valid(t,k)){
  int dir=k<lastLane?-1:1;
  for(unsigned j=0;j<jerzy::Motion::count&&!jerzy::Motion::valid(t,k);j++)k=(k+dir+52)%52;
 }
 if(g){
  auto list=Groups::list(m,t,g);
  int pos=list.find(k);
  if(g==groupWas&&motionInit&&lastTrack==int(t)&&getInt(Group+g)!=aliasWas[g]){
   auto raw=g==Groups::Active?list:Groups::list(m,t,g,true);
   if(raw.size){
    unsigned n=std::min(raw.size-1,unsigned(getInt(Group+g)));
    if(jerzy::Motion::valid(t,raw.keys[n]))k=raw.keys[n];
   }
  }else if(pos<0&&list.size){
   if(external&&g==groupWas&&jerzy::Motion::valid(t,k))g=0;
   else k=list.keys[0];
  }
  if(g){
   auto raw=g==Groups::Active?list:Groups::list(m,t,g,true);
   int n=raw.find(k);
   if(g==Groups::Active)activeName.store(n<0?-1:k);
   aliasWas[g]=std::max(0,n);put(Group+g,aliasWas[g]);
  }
 }
 groupWas=selectedGroup[t]=g;selectedLane[t]=k;
 put(Group,g);put(74,k);
}
void stepControl(int id,int dir){
 const auto& p=param(id);
 if(id==74){changeLane(dir);return;}
 if(p.kind==mpc::Param::Kind::Bool){put(id,!getBool(id));return;}
 if(p.kind==mpc::Param::Kind::Choice){
  int size=int(p.choices.size()),v=getInt(id);
  do{v=(v+dir+size)%size;}while(id==Group&&!Groups::available(getInt(73),v));
  put(id,v);return;
 }
 if(p.kind==mpc::Param::Kind::Int){put(id,std::clamp(get(id)+dir,p.min,p.max));return;}
 put(id,std::clamp(get(id)+dir*(p.max-p.min)/64,p.min,p.max));
}
void controlPad(int n){
 if(armed<0)return;
 if(getInt(BankMidi)==3&&n>=12){
  put(AutoBank,0);put(Bank,n-12);return;
 }
 if(n%4<2){
  focusPad=(3-n/4)*2+n%4;
  int id=gridMap[armed][focusPad];
  if(id==StepRec&&getBool(72))return;
  if(param(id).kind==mpc::Param::Kind::Bool||param(id).kind==mpc::Param::Kind::Choice)stepControl(id,1);
 }else if(n==15){put(Ctrl+armed,0);armed=-1;}
 else if(n==14)stepControl(Bank,1);
 else if(n==10||n==11)stepControl(73,n==10?-1:1);
 else if(n==6||n==7)stepControl(n==6?Mute:Solo,1);
 else if(focusPad>=0){
  int id=gridMap[armed][focusPad];
  if(param(id).kind!=mpc::Param::Kind::Bool)stepControl(id,n==2?-1:1);
 }
}
void liveInput(mpc::ProcessContext& c){
 for(unsigned j=0;j<sizeof(cycles)/sizeof(int);j++)if(getBool(Cycle+j)){
  stepControl(cycles[j],1);put(Cycle+j,0);
 }
 for(int j=0;j<6;j++)if(getBool(Ctrl+j)&&!ctrlWas[j]){
  armed=j;focusPad=-1;put(StepRec,0);
 }
 if(armed>=0&&(!getBool(Ctrl+armed)||getBool(StepRec)||getBool(Learn)))armed=-1;
 for(int j=0;j<6;j++){ctrlWas[j]=armed==j;put(Ctrl+j,ctrlWas[j]);}
 controlBlock=armed>=0;
 if(controlBlock)for(int j=0;j<c.numMidiEvents;j++){
  auto& ev=c.midi[j];int n=mapping.index(ev.note());
  if(ev.isNoteOn()&&n>=0)controlPad(n);
 }
 if(getBool(StepRec)&&armed>=0){put(Ctrl+armed,0);armed=-1;}
 for(int j=0;j<6;j++)ctrlWas[j]=armed==j;
 syncLane();
}
bool controlBlock=false;
void showControl(){
 auto& f=rgb.control;
 f.fill(0x282828);
 if(armed<0)return;
 for(int j=0;j<8;j++){
  int id=gridMap[armed][j];
  bool active=param(id).kind==mpc::Param::Kind::Bool&&getBool(id);
  f[(3-j/2)*4+j%2]=active?0x007f22:j==focusPad?0x003f7f:0x282828;
 }
 f[6]=getBool(Mute)?0x007f22:0x282828;f[7]=getBool(Solo)?0x007f22:0x282828;
 f[15]=0x7f3000;f[2]=f[3]=0x003f7f;
 if(getInt(BankMidi)==3)for(int j=0;j<4;j++)f[12+j]=j==getInt(Bank)?0x007f22:0x151515;
}
