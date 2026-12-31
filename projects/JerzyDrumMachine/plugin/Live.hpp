// The two right columns follow the eight side buttons in surface.py.
using Groups=jerzy::LaneGroups;
enum {Group=596,ActiveLane=606,Ctrl=607,Cycle=613};
inline static constexpr int cycles[]={73,290,Bank,Model,Rate,Filter,DelayMode,Space,Group,74};
inline static constexpr int gridMap[6][8]={
 {308,309,1,267,296,297,290,292},
 {308,309,1,267,296,297,290,292},
 {308,309,1,267,293,73,290,292},
 {318,319,323,324,322,325,320,321},
 {308,309,531,528,533,529,290,530},
 {71,576,575,72,579,577,75,578}
};
inline static constexpr int rightPads[]={14,15,10,11,6,7,2,3};
inline static constexpr int leftBanks[]={12,13,8,9};
static unsigned led(int id,bool on){
 if(!on)return 0x343434;
 return id==72||id==StepRec||id==ClearPart||id==ClearAll?0x7f0509:0x0b7f26;
}
int pulse[8]{},pulseFrames=4800;
void selectCtrlPage(int page){
 if(armed<0||armed==page)return;
 put(Ctrl+armed,0);armed=page;put(Ctrl+armed,1);
 std::fill_n(pulse,8,0);
 for(int j=0;j<6;j++)ctrlWas[j]=j==page;
}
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
 for(int k=0;k<8;k++)if(rightPads[k]==n){
  int id=gridMap[armed][k];
  if(id==Port)return; // The RGB output status is a read-only tile.
  if(id==StepRec&&getBool(72))put(72,0);
  if(id==Cursor)put(Cursor,getInt(Cursor)%16+1);
  else stepControl(id,1);
  return;
 }
 if(getInt(BankMidi)==3){
  for(int j=0;j<4;j++)if(n==leftBanks[j]){put(AutoBank,0);put(Bank,j);return;}
 }
 if(n==0||n==1)stepControl(73,n==0?-1:1);
 if(n==4||n==5){put(AutoBank,0);stepControl(Bank,n==4?-1:1);}
}
void liveInput(mpc::ProcessContext& c){
 for(unsigned j=0;j<sizeof(cycles)/sizeof(int);j++)if(getBool(Cycle+j)){
  stepControl(cycles[j],1);put(Cycle+j,0);
 }
 // VST2 has no tab-change callback. Ignore bulk host display requests.
 unsigned mask=rendered.exchange(0);
 bool manual=false;
 for(int j=0;j<6;j++)if(getBool(Ctrl+j)&&!ctrlWas[j]){
  armed=j;focusPad=-1;manual=true;put(RGB,1);
  std::fill_n(pulse,8,0);
 }
 if(armed>=0&&(!getBool(Ctrl+armed)||getBool(Learn)))armed=-1;
 if(!manual&&armed>=0)for(int j=0;j<6;j++)if(mask==(1u<<j))selectCtrlPage(j);
 for(int j=0;j<6;j++){ctrlWas[j]=armed==j;put(Ctrl+j,ctrlWas[j]);}
 controlBlock=armed>=0;
 if(controlBlock)for(int j=0;j<c.numMidiEvents;j++){
  auto& ev=c.midi[j];int n=mapping.index(ev.note());
  if(ev.isNoteOn()&&n>=0&&editMidi(ev))controlPad(n);
 }
 if(armed>=0)for(int k=0;k<8;k++){
  int id=gridMap[armed][k];
  pulse[k]=std::max(0,pulse[k]-c.numFrames);
  if(((id>=Save&&id<=Random)||id==75||(id>=Write&&id<=NextLock))&&getBool(id))pulse[k]=pulseFrames;
 }
 syncLane();
}
bool controlBlock=false;
void showControl(){
 auto& f=rgb.control;f.fill(0);
 if(armed<0)return;
 for(int k=0;k<8;k++){
  int id=gridMap[armed][k];
  f[rightPads[k]]=led(id,pulse[k]||(param(id).kind==mpc::Param::Kind::Bool&&getBool(id)));
 }
 f[0]=f[1]=0x00193f;f[4]=f[5]=0x231100;
 if(getInt(BankMidi)==3)for(int j=0;j<4;j++)f[leftBanks[j]]=led(Bank,j==getInt(Bank));
}
