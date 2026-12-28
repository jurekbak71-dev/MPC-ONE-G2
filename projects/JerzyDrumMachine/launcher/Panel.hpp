#pragma once
#include "../core/FactoryPattern.hpp"
#include <vector>
#include <cstdio>
#include <cstring>
struct Panel {
 Panel(jerzy::Engine& engine,unsigned& t,unsigned& b,bool& running):e(engine),part(t),bank(b),play(running){}
 using Color=uint32_t;
 std::vector<Color> pixels=std::vector<Color>(1280*800);
 jerzy::Engine& e;
 unsigned& part;
 unsigned& bank;
 bool& play;
 bool grid=false;
 unsigned page=0;
 bool follow=true;
 static constexpr const char* pages[]={"DRUMS","SAMPLE","MULTI","SEQ","FX","MIX"};
 static constexpr const char* lanes[]={"TUNE","DECAY","GAIN","PAN"};
 int drag=-1,origin=0;
 float base=0,volume=1,tempo=120;
 static constexpr const char* names[]={"BD","SD","LT","HT","CH","OH","RS","CP","SP1","SP2","MULTI"};
 void box(int x,int y,int w,int h,Color c){
  int end=std::min(x+w,1280);
  x=std::max(x,0);
  if(x>=end)return;
  for(int i=std::max(0,y);i<std::min(800,y+h);++i)std::fill_n(pixels.begin()+1280*i+x,end-x,c);
 }
 void disk(int x,int y,int radius,Color c){
  for(int i=-radius;i<=radius;++i){
   int a=int(std::sqrt(radius*radius-i*i));
   box(x-a,y+i,2*a+1,1,c);
  }
 }
 void txt(int x,int y,const char* str,int scale=3,Color color=0xeeeae7){
  constexpr char chars[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+-.%";
  static constexpr unsigned char font[][7]={
   {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
   {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
   {15,16,16,23,17,17,15},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
   {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
   {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},
   {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
   {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
   {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
   {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
   {14,17,17,17,17,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
   {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
   {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
   {14,17,17,15,1,1,14},{0,4,4,31,4,4,0},{0,0,0,31,0,0,0},
   {0,0,0,0,0,0,4},{25,25,2,4,8,19,19}};
  static_assert(sizeof(font)/7==sizeof(chars)-1);
  x-=int(std::strlen(str))*3*scale;
  for(;*str;++str,x+=6*scale){
   auto g=std::strchr(chars,*str);
   if(!g)continue;
   for(int j=0;j<7;j++)for(int k=0;k<5;k++)if(font[g-chars][j]&(16>>k))
    box(x+k*scale,y+j*scale,scale,scale,color);
  }
 }
 struct Knob {int x,y; unsigned track; const char* title; float* value; float lo,hi;};
 std::array<Knob,32> controls{};
 int count=0;
 void knob(int col,int row,unsigned t,const char* name,float& v,float lo,float hi,const char* label=nullptr){
  int x=94+156*col,y=136+134*row;
  const bool held=drag==count;
  controls[count++]={x,y,t,name,&v,lo,hi};
  float u=(v-lo)/(hi-lo);
  double a=(u-.5)*4.8;
  disk(x+2,y+5,37,0x0b0a0c);disk(x,y,35,0x88868a);
  disk(x,y+1,34,0x39383c);disk(x,y-2,31,0x535256);
  for(int j=11;j<34;++j)disk(x+int(j*std::sin(a)),y-int(j*std::cos(a)),2,0xf0ede5);
  for(int j=0;j<=32;++j){
   double b=(j/32.-.5)*4.8;
   disk(x+int(42*std::sin(b)),y-int(42*std::cos(b)),2,j<=u*32?0xf24f66:0x39383b);
  }
  txt(x,y+44,name,std::strlen(name)>7?2:3,t==part?0xff7685:0xede9e6);
  char value[24];
  if(!label){
   if(hi==1||hi==.92f)std::snprintf(value,sizeof value,"%d%%",int(std::round(v*100)));
   else if(hi==400)std::snprintf(value,sizeof value,"%d%%",int(v));
   else std::snprintf(value,sizeof value,"%.2f",double(v));
   label=value;
  }
  txt(x,y+71,label,2,held?0xffffff:0xc2bfc4);
 }
 void key(int x,int y,int w,const char* name,bool active=false){
  box(x,y,w,62,0x100f12);box(x+1,y+1,w-2,58,active?0xa02239:0x38373c);
  box(x+2,y+2,w-4,2,active?0xff697e:0x615f64);
  txt(x+w/2,y+20,name);
 }
 void draw(){
  count=0;
  box(0,0,1280,800,0x1b191c);
  for(int i=0;i<6;++i)key(16+i*151,10,144,pages[i],unsigned(i)==page);
  key(922,10,114,play?"STOP":"PLAY",play);
  key(1043,10,106,"GRID");key(1156,10,108,"EXIT");
  auto& c=e.channel[part];auto& m=e.multi;auto& fx=e.fx;auto& motion=e.motion;
  auto strip=[&](int row){
   knob(0,row,part,"TUNE",c.tune,-12,12);
   knob(1,row,part,"DECAY",c.decayPercent,25,400);
   knob(2,row,part,"GAIN",c.gain,0,1);
   knob(3,row,part,"PAN",c.pan,-1,1);
  };
  if(page==0){
   const char* decay[]={"BD DEC","SD DEC","LT DEC","HT DEC","CH DEC","OH DEC","RIM DEC","CP DEC"};
   for(unsigned t=0;t<8;t++)knob(t,0,t,decay[t],e.channel[t].decayPercent,25,400);
   const char* pitch[]={"BD TUNE","SD TUNE","LT TUNE","HT TUNE","CH TUNE","OH TUNE","RS TUNE","CP TUNE"};
   for(unsigned t=0;t<8;t++)knob(t,1,t,pitch[t],e.channel[t].tune,-12,12);
   const char* tone[]={"DRIVE","SNAPPY","LT DET","HT DET"};
   for(unsigned t=0;t<4;t++)knob(t,2,t,tone[t],e.channel[t].character,t? -1:0,1);
   knob(4,2,part,"GAIN",c.gain,0,1);knob(5,2,part,"PAN",c.pan,-1,1);
  }else if(page==1){
   for(int row=0;row<2;row++){
    auto& sp=e.channel[8+row];
    knob(0,row,8+row,row?"SP2 ATK":"SP1 ATK",sp.attack,0,1);
    knob(1,row,8+row,"DECAY",sp.decayPercent,25,400);
    knob(2,row,8+row,"TUNE",sp.tune,-12,12);
    knob(3,row,8+row,"GAIN",sp.gain,0,1);
    knob(4,row,8+row,"PAN",sp.pan,-1,1);
    txt(1035,130+134*row,e.ready(row)?(row?"SP2.WAV":"SP1.WAV"):"EMPTY",4);
   }
  }else if(page==2){
   const char* modes[]={"VPM","NOISE","USER"};
   const char* eg[]={"AR","ASR","GATE"};
   knob(0,0,10,"ENGINE",m.mode,0,2,modes[int(m.mode)]);
   knob(1,0,10,"NOTE",m.note,0,127);
   knob(2,0,10,"ENV",m.eg,0,2,eg[int(m.eg)]);
   knob(3,0,10,"ATTACK",m.attack,0,1);
   knob(4,0,10,"RELEASE",m.release,.002f,3);
   knob(5,0,10,"TUNE",e.channel[10].tune,-12,12);
   knob(6,0,10,"DECAY",e.channel[10].decayPercent,25,400);
   knob(7,0,10,"GAIN",e.channel[10].gain,0,1);
   if(m.mode==0){
    const char* ratios[]={"0.25","0.5","0.75","1","2","3","4","5","6","7","8","9","10","11","12","13","14","15","16"};
    knob(0,1,10,"INDEX",m.index,0,1);knob(1,1,10,"RATIO",m.ratio,0,18,ratios[int(m.ratio)]);
    knob(2,1,10,"NOISE",m.noise,0,1);knob(3,1,10,"IDX EG",m.mod,-1,1);
   }else if(m.mode==1){
    const char* algos[]={"LPF2","LPF4","BPF2","BPF4","HPF2","HPF4","DECIM"};
    knob(0,1,10,"ALGO",m.algo,0,6,algos[int(m.algo)]);
    knob(1,1,10,"COLOR",m.color,0,1);knob(2,1,10,"PEAK",m.peak,0,1);
   }else{
    const char* waves[]={"WAV","SAW SAW","SQR SQR","TRI TRI","SAW SQR","SAW TRI","SQR TRI","RING 1","RING 2","RING 3"};
    const char* filters[]={"LP","BP","HP"};const char* env[]={"D","A1D","A2D"};
    const char* shapes[]={"TRI","SAW","SQR","TRAP","PEAK","HOLD","RANDOM"};
    knob(0,1,10,"WAVE",m.shape,0,9,waves[int(m.shape)]);
    if(m.shape==0)knob(1,1,10,"MORPH",m.morph,0,1);
    else{
     knob(1,1,10,"DETUNE",m.detune,-24,24);knob(2,1,10,"BALANCE",m.balance,0,1);
     knob(3,1,10,"FILTER",m.filter,0,2,filters[int(m.filter)]);
     knob(4,1,10,"CUTOFF",m.cutoff,0,1);knob(5,1,10,"RESO",m.resonance,0,1);
     knob(6,1,10,"KEYTRK",m.keytrack,0,1);knob(7,1,10,"MOD EG",m.envShape,0,2,env[int(m.envShape)]);
     knob(0,2,10,"EG TIME",m.envTime,.002f,3);knob(1,2,10,"PIT EG",m.pitchEG,-1,1);
     knob(2,2,10,"CUT EG",m.cutEG,-1,1);knob(3,2,10,"LFO",m.lfo,0,6,shapes[int(m.lfo)]);
     knob(4,2,10,"LFO HZ",m.speed,.05f,30);knob(5,2,10,"PIT LFO",m.pitchLFO,-1,1);
     knob(6,2,10,"CUT LFO",m.cutLFO,-1,1);
    }
   }
  }else if(page==3){
   strip(0);
   key(20,265,165,"MOTION",motion.enabled);key(194,265,132,"REC",motion.record);
   key(335,265,143,lanes[motion.lane]);key(488,265,143,"CLEAR");
   txt(329,370,"MOTION SEQUENCING",3);
   for(int i=0;i<16;++i){
    int v=motion.data[(part*4+motion.lane)*64+bank*16+i].load();
    box(665+i*36,105,29,260,0x343238);
    if(v)box(665+i*36,365-v,29,v,0xe45368);
   }
  }else if(page==4){
   knob(0,0,11,"DELAY",fx.delay,0,1);knob(1,0,11,"TIME",fx.time,.01f,1);
   knob(2,0,11,"FDBK",fx.feedback,0,.92f);knob(3,0,11,"REVERB",fx.reverb,0,1);
   knob(4,0,11,"ROOM",fx.room,0,1);knob(5,0,11,"DRIVE",fx.drive,0,1);
   strip(1);
  }else{
   for(unsigned t=0;t<11;t++){
    int col=t%6,row=t/6;
    knob(col,row,t,names[t],e.channel[t].gain,0,1);
   }
   knob(5,1,part,"PAN",c.pan,-1,1);
   txt(1080,176,"MIXER",4);
   txt(1080,238,names[part],4,0xff6976);
  }
  if(page!=2||m.mode!=2||m.shape==0){
   knob(6,2,11,"BPM",tempo,40,250);
   knob(7,2,11,"MASTER",volume,0,1);
  }
  for(int i=0;i<4;i++){char a[]={char('A'+i),0};key(16+i*84,501,78,a,bank==unsigned(i));}
  key(356,501,124,"MUTE",c.mute);key(487,501,124,"SOLO",c.solo);
  key(618,501,148,"FOLLOW",follow);
  box(779,501,485,60,0x080a10);
  char buf[40];
  std::snprintf(buf,sizeof buf,"%s %s  %d BPM",motion.record?"REC":pages[page],names[part],int(tempo));
  txt(1020,520,buf,3,motion.record?0xff6976:0xd9e8fc);
  for(unsigned i=0;i<11;i++)key(16+114*i,576,108,names[i],part==i);
  for(int i=0;i<16;i++){
   bool on=e.sequencer.track[part].pattern[bank*16+i].on;
   int x=16+i*78;
   disk(x+36,666,10,on?0xfb445a:0x552931);
   box(x,689,72,92,on?0xa02239:i%4==0?0x55535a:0x39383e);
   std::snprintf(buf,sizeof buf,"%u",1+bank*16+i);
   txt(x+37,721,buf,4);
  }
 }
 void move(int y){
  if(drag<0)return;
  auto& k=controls[drag];
  *k.value=std::clamp(base+(origin-y)*(k.hi-k.lo)/240.f,k.lo,k.hi);
  auto& m=e.multi;
  if(k.value==&m.mode||k.value==&m.note||k.value==&m.ratio||k.value==&m.algo||k.value==&m.eg||k.value==&m.lfo||k.value==&m.shape||k.value==&m.filter||k.value==&m.envShape)
   *k.value=std::round(*k.value);
  if(k.value==&tempo){tempo=std::round(tempo);e.sequencer.tempo(tempo);}
 }
 void select(unsigned t){
  if(!e.motion.record)part=t;
  e.trigger(t,.85f);
 }
 void midi(unsigned note,unsigned velocity){
  if(note>127||note<36)return;
  if(!velocity){if(note>46)e.multi.off(int(note));return;}
  if(note>46){e.trigger(10,velocity/127.f,int(note));return;}
  if(follow&&!e.motion.record&&drag<0)part=note-36;
  e.trigger(note-36,velocity/127.f);
 }
 void down(int x,int y,bool& run){
  drag=-1;
  if(x<0||x>=1280||y<0||y>=800)return;
  if(y<80){
   if(x>=16&&x<922){page=(x-16)/151;draw();}
   else if(x>=922&&x<1043){play=!play;if(play)e.sequencer.start();else e.stop();}
   else if(x>=1043&&x<1156)grid=true;
   else if(x>=1156)run=false;
   return;
  }
  if(y>=501&&y<563){
   if(x>=16&&x<352)bank=(x-16)/84;
   if(x>=356&&x<480)e.channel[part].mute=!e.channel[part].mute;
   if(x>=487&&x<611)e.channel[part].solo=!e.channel[part].solo;
   if(x>=618&&x<766)follow=!follow;
   return;
  }
  if(y>=576&&y<638&&x>=16&&x<1270){select((x-16)/114);return;}
  if(y>=649&&y<789&&x>=16&&x<1264){
   unsigned step=bank*16+(x-16)/78;
   auto& t=e.sequencer.track[part];
   t.pattern[step].on=!t.pattern[step].on;
   t.length=std::max(t.length,step+1);
   if(t.pattern[step].on&&!play)e.trigger(part,.85f);
   return;
  }
  if(page==3&&y>=265&&y<327){
   auto& m=e.motion;
   if(x>=20&&x<185)m.enabled=!m.enabled;
   if(x>=194&&x<326){m.record=!m.record;m.target=part;}
   if(x>=335&&x<478&&!m.record)m.lane=(m.lane+1)%4;
   if(x>=488&&x<631&&!m.record)m.clear(part,m.lane);
   return;
  }
  for(int i=0;i<count;++i){
   const auto& k=controls[i];
   if(std::abs(x-k.x)>67||std::abs(y-k.y)>54)continue;
   drag=i;origin=y;base=*k.value;
   if(k.track<11)select(k.track);
   return;
  }
 }
};
