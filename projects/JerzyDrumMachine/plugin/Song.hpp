// Append-only VST parameter indices. The host stores the chain with the kit.
enum { Chain=654, Reps=662, Song=670, Loop, Quant, Positions, Position, Current, Pending, Pass, Launch, Flash };
int pos=-1,pass=0,queued=-1,current=0;
bool chaining=false,finished=false;
double boundary=0;
bool lit[16]{};
void initSong(){
 for(int i=0;i<8;i++)addParam(mpc::intParam(("chain"+std::to_string(i)).c_str(),("Pattern "+std::to_string(i+1)).c_str(),1,16,i+1));
 for(int i=0;i<8;i++)addParam(mpc::intParam(("repeatSong"+std::to_string(i)).c_str(),("Cycles "+std::to_string(i+1)).c_str(),1,16,1));
 addParam(mpc::boolParam("songOn","Song",false));
 addParam(mpc::boolParam("loopSong","Loop",false));
 addParam(mpc::choiceParam("quantSong","Switch",{"Off","Bar","End"},0));
 addParam(mpc::intParam("songSize","Length",1,8,4));
 addParam(mpc::intParam("songPos","Pos",0,8,0));
 addParam(mpc::intParam("nowSlot","Now",0,16,1));
 addParam(mpc::intParam("nextSlot","Next",0,16,0));
 addParam(mpc::intParam("songPass","Pass",0,16,0));
 for(int i=0;i<16;i++)addParam(mpc::boolParam(("launch"+std::to_string(i)).c_str(),("P"+std::to_string(i+1)).c_str(),false));
 addParam(mpc::boolParam("blink","Queue",false));
}
void clearSong(){
 pos=queued=-1;pass=0;chaining=finished=false;boundary=0;
 current=std::clamp(getInt(Current)-1,0,15);
 for(int j=0;j<16;j++)lit[j]=getBool(Launch+j);
}
void switchTo(int n,double over=0){
 recall(n);current=n;queued=-1;
 for(auto& m:engine.mods)m.n=0;
 engine.playhead.fill(-1);
 engine.sequencer.carry(over);
 edit(true);motionDisplay();
}
void requestSlot(int n){
 put(Song,0);chaining=false;pos=-1;pass=0;
 auto& q=engine.sequencer;
 if(!playing||!getInt(Quant)||finished){
  if(finished&&playing)q.start();
  finished=false;switchTo(n);return;
 }
 queued=n;
 double span=getInt(Quant)==1?16.:q.duration();
 boundary=std::ceil((q.elapsed()-1e-8)/span)*span;
}
void beginSong(){
 chaining=true;finished=false;queued=-1;pos=0;pass=1;
 engine.sequencer.start();switchTo(getInt(Chain)-1);
}
void songTick(){
 auto& q=engine.sequencer;
 if(queued>=0&&q.elapsed()+1e-8>=boundary){switchTo(queued,std::max(0.,q.elapsed()-boundary));return;}
 if(!chaining||finished||q.elapsed()+1e-8<q.duration())return;
 double extra=std::max(0.,q.elapsed()-q.duration());
 if(pass<getInt(Reps+pos))++pass;
 else{
  pass=1;
  if(++pos>=getInt(Positions)){
   if(!getBool(Loop)){finished=true;q.stop();engine.playhead.fill(-1);pos=-1;pass=0;return;}
   pos=0;
  }
 }
 switchTo(getInt(Chain+pos)-1,extra);
}
void songDisplay(){
 put(Position,pos+1);put(Current,current+1);put(Pending,queued+1);put(Pass,pass);
 bool blink=queued>=0&&int(engine.sequencer.elapsed()*2)%2==0;
 put(Flash,blink);
 for(int j=0;j<16;j++)put(Launch+j,lit[j]=(j==current&&!finished)||(j==queued&&blink));
}
