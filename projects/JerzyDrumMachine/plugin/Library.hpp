enum {Collection=696,TrackNo,FetchTrack,StoreTrack,FileStatus,TrackTempo};
using Disk=jerzy::SongDisk;
Disk disk;
int confirmTrack=-1,confirmFrames=0;
int tempoLoaded=0;
bool cancelled=false;
void initLibrary(){
 addParam(mpc::choiceParam("collection","Collection",{"A Analog","B Acoustic","C Noise","D User"}));
 addParam(mpc::choiceParam("trackNo","Track",{"01","02","03","04","05","06","07","08","09","10"}));
 addParam(mpc::boolParam("readBank","Open song",false));
 addParam(mpc::boolParam("writeBank","Store D",false));
 addParam(mpc::choiceParam("bankStatus","Status",{"Ready","Again","Busy","Loaded","Saved","Empty","Error","Stop","D only","Retry"}));
 addParam(mpc::intParam("bankTempo","BPM",20,300,120));
#ifdef DRUMLOG_STANDALONE
 disk.start("Content");
#else
 disk.start(mpc::contentFolder());
#endif
}
void captureFile(Disk::File& f,int tempo){
 f.tempo=std::clamp(tempo,20,300);
 for(int j=0;j<696;j++)f.params[j]=getNormalised(j);
 for(int i=0;i<16;i++)f.slots[i]=engine.patterns.slots[i];
 f.slots[16]=BankData::capture(engine.sequencer,engine.motion);
}
void applyFile(const Disk::File& f){
 for(int j=0;j<696;j++)setNormalised(j,f.params[j]);
 for(int i=0;i<17;i++)staging.slots[i]=f.slots[i];
 staging.slot=getInt(Slot)-1;staging.undoTarget=-1;
 for(unsigned t=0;t<11;t++)for(unsigned k=0;k<M::stride;k++)pending.data[t*M::stride+k]=0;
 restoringBank=true;restore=true;reset();
 BankData::apply(f.slots[16],engine.sequencer,engine.motion);
 engine.patterns.slot=staging.slot;
 for(int i:{72,575,576,529,607,608,609,610,611,612})put(i,0);
 armed=-1;writeHits();edit(true);syncLane();motionDisplay();
 put(TrackTempo,f.tempo);tempoLoaded=int(f.tempo);displayDirty=true;
}
void libraryBlock(const mpc::ProcessContext& c){
 const int id=10*getInt(Collection)+getInt(TrackNo);
 bool busy=c.transport.playing||engine.motion.record;
 int op=disk.job.load();
 bool load=getBool(FetchTrack),save=getBool(StoreTrack);
 if(load)put(FetchTrack,0);
 if(save)put(StoreTrack,0);
 if(op>=Disk::Loaded){
  int state=op==Disk::Saved?4:op==Disk::Missing?5:6;
  if(op==Disk::Loaded){
   if(busy||cancelled||id!=disk.slot)state=9;
   else{applyFile(*disk.data);state=3;}
  }
  put(FileStatus,state);disk.job=Disk::Idle;return;
 }
 if(op!=Disk::Idle)return;
 if(confirmTrack!=-1&&((confirmFrames-=c.numFrames)<=0||confirmTrack%40!=id||busy)){
  confirmTrack=-1;put(FileStatus,0);
 }
 if(!load&&!save)return;
 if(busy){put(FileStatus,7);return;}
 if(save&&id<30){put(FileStatus,8);return;}
 if(!disk.worker.joinable()){put(FileStatus,6);return;}
 int ticket=id+(save?40:0);
 if(confirmTrack!=ticket){confirmTrack=ticket;confirmFrames=probePeriod*22;put(FileStatus,1);return;}
 confirmTrack=-1;disk.slot=id;cancelled=false;
 if(save)captureFile(*disk.data,c.transport.tempoValid?int(c.transport.bpm+.5):getInt(TrackTempo));
 put(FileStatus,2);disk.job=save?Disk::Write:Disk::Read;
}
