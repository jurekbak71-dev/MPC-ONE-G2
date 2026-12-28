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
 static constexpr const char* pages[]={"MAIN","MULTI","VPM","NOISE","USER","DELAY","FX","MOTION","OSC","FILTER","MOD EG","LFO"};
 static constexpr const char* lanes[]={"TUNE","DECAY","GAIN","PAN"};
 int drag=-1,origin=0;
 float base=0,volume=1,tempo=120;
 static constexpr const char* names[]={"BD","SD","LT","HT","CH","OH","RS","CP","SP1","SP2","MULTI"};
 void box(int x,int y,int w,int h,Color c){
  for(int i=y;i<y+h;++i)std::fill_n(pixels.begin()+1280*i+x,w,c);
 }
 void disk(int x,int y,int radius,Color c){
  for(int i=-radius;i<=radius;++i){
   int a=int(std::sqrt(radius*radius-i*i));
   box(x-a,y+i,2*a+1,1,c);
  }
 }
 void txt(int x,int y,const char* str,int scale=3,Color color=0xe6e1de){
 constexpr char chars[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+-";
 constexpr unsigned bits[]={025755,065656,034443,065556,074647,074644,034553,055755,072227,011152,055655,044447,057555,057775,025552,065644,025573,065655,034216,072222,055557,055552,055775,055255,055222,071247,
  075557,026227,061247,061216,055711,074616,034752,071222,025252,025716,002720,000700};
 static_assert(sizeof(bits)/sizeof(*bits)==sizeof(chars)-1);

  x-=int(std::strlen(str))*2*scale;
  for(;*str;++str,x+=4*scale){
   auto g=std::strchr(chars,*str);
   if(!g)continue;
   for(int j=0;j<15;++j)if(bits[g-chars]&(1u<<(14-j)))
    box(x+j%3*scale,y+j/3*scale,scale,scale,color);
  }
 }
 struct Knob {int x,y; unsigned track; const char* title; float* value; float lo,hi;};
 std::array<Knob,32> controls{};
 int count=0;
 void knob(int x,int y,unsigned t,const char* name,float& v,float lo,float hi,int radius=32){
  controls[count++]={x,y,t,name,&v,lo,hi};
  float u=(v-lo)/(hi-lo);
  double a=(u-.5)*4.8;
  disk(x+2,y+5,radius+3,0x0b0a0c);disk(x,y,radius+1,0x838182);
  disk(x,y+1,radius,0x39383c);disk(x,y-2,radius-3,0x555459);
  for(int j=radius/3;j<radius;++j)disk(x+int(j*std::sin(a)),y-int(j*std::cos(a)),2,0xf0ede5);
  txt(x,y+radius+12,name,3,t==part?0xff6976:0xd9d6d4);
 }
 void key(int x,int y,int w,const char* name,bool active=false){
  box(x,y,w,62,0x09090b);box(x+2,y+2,w-4,55,active?0x9c273b:0x525156);
  box(x+3,y+3,w-6,2,active?0xf06877:0x787779);
  txt(x+w/2,y+22,name);
 }
 void draw(){
  count=0;
  box(0,0,1280,800,0x1b191c);
  for(int x:{0,1260})box(x,0,20,800,0x322827);
  for(unsigned i=0;i<11;++i){
   int x=74+101*i;
   if((i==8||i==9)&&!e.ready(i-8)){txt(x,45,"EMPTY",2,0x989196);txt(x,82,names[i]);continue;}
   knob(x,46,i,names[i],e.channel[i].gain,0,1,23);
  }
  knob(1190,46,11,"VOLUME",volume,0,1,23);
  const char* sections[]={"BASS DRUM","SNARE DRUM","TOMS","HIGH HATS","SAMPLE 1-2"};
  for(int i=0;i<5;++i){
   int x=109+i*148;
   txt(x,131,sections[i]);
   if(i<4)box(x+73,125,1,391,0x807979);
   if(i<3){
    unsigned t=i==2&&part==3?3:i;
    auto& c=e.channel[t];
    knob(x,205,t,t==2?"LT DECAY":t==3?"HT DECAY":"DECAY",c.decayPercent,25,400);
    knob(x,324,t,t==2?"LT TUNE":t==3?"HT TUNE":"TUNE",c.tune,-12,12);
    knob(x,443,t,i==0?"DRIVE":i==1?"SNAPPY":"DETUNE",c.character,i==0?0:-1,1);
   }
  }
  knob(553,205,4,"CH DECAY",e.channel[4].decayPercent,25,400);
  knob(553,324,5,"OH DECAY",e.channel[5].decayPercent,25,400);
  knob(553,443,7,"CP DECAY",e.channel[7].decayPercent,25,400);
  unsigned sp=part==9?9:8;
  auto& sample=e.channel[sp];
  knob(701,205,sp,sp==8?"SP1 ATTACK":"SP2 ATTACK",sample.attack,0,1);
  knob(701,324,sp,sp==8?"SP1 DECAY":"SP2 DECAY",sample.decayPercent,25,400);
  knob(701,443,sp,sp==8?"SP1 TUNE":"SP2 TUNE",sample.tune,-12,12);
  txt(987,126,"JERZY DRUMLOG",5);
  box(786,177,422,146,0x393739);box(793,184,408,132,0x080a11);
  char buf[40];
  std::snprintf(buf,sizeof buf,"%s   BANK %c   %d BPM",names[part],'A'+bank,int(tempo));
  txt(997,204,buf,4);
  auto& m=e.multi;
  auto& fx=e.fx;
  auto& motion=e.motion;
  const char* modes[]={"VPM","NOISE","USER"};
  const char* algorithms[]={"LPF2","LPF4","BPF2","BPF4","HPF2","HPF4","DECIM"};
  if(drag>=0){
   auto& k=controls[drag];
   std::snprintf(buf,sizeof buf,"%s  %d",k.title,int(std::round(*k.value*(k.hi==1?100:1))));
   txt(997,251,buf,4);
  }else if(page==7){
   std::snprintf(buf,sizeof buf,"%s %s %s",names[motion.record?motion.target:part],lanes[motion.lane],motion.record?"REC":motion.enabled?"PLAY":"OFF");
   txt(997,251,buf,4);
  }else if(page>=8){
   const char* waves[]={"WAV","SAW SAW","SQR SQR","TRI TRI","SAW SQR","SAW TRI","SQR TRI","RING 1","RING 2","RING 3"};
   txt(997,251,waves[int(m.shape)],4);
  }else if(page==1||page==2||page==3||page==4){
   std::snprintf(buf,sizeof buf,"%s %s",modes[int(m.mode)],page==3?algorithms[int(m.algo)]:page==4?(m.shape>0?"DUAL":m.user.data.empty()?"TRIANGLE":"USER WAV"):"");
   txt(997,251,buf,4);
  }else for(int i=0;i<16;++i)
   box(812+i*23,e.sequencer.track[part].pattern[bank*16+i].on?252:277,16,5,0xe4eef9);
  auto& c=e.channel[part];
  if(page==0){
  knob(826,384,part,"TUNE",c.tune,-12,12,26);
  knob(934,384,part,"DECAY",c.decayPercent,25,400,26);
  knob(1042,384,part,"PAN",c.pan,-1,1,26);
  knob(1150,384,11,"TEMPO",tempo,40,250,26);
  }else if(page==1){
   knob(826,384,10,"ENGINE",m.mode,0,2,26);
   knob(934,384,10,"NOTE",m.note,0,127,26);
   knob(1042,384,10,"ATTACK",m.attack,0,1,26);
   knob(1150,384,10,"RELEASE",m.release,.002f,3,26);
  }else if(page==2){
   knob(826,384,10,"INDEX",m.index,0,1,26);
   knob(934,384,10,"RATIO",m.ratio,0,18,26);
   knob(1042,384,10,"NOISE",m.noise,0,1,26);
   knob(1150,384,10,"IDX EG",m.mod,-1,1,26);
  }else if(page==3){
   knob(826,384,10,"ALGO",m.algo,0,6,26);
   knob(934,384,10,"COLOR",m.color,0,1,26);
   knob(1042,384,10,"PEAK",m.peak,0,1,26);
   knob(1150,384,10,"EG",m.eg,0,2,26);
  }else if(page==4){
   knob(826,384,10,"MORPH",m.morph,0,1,26);
   knob(934,384,10,"EG",m.eg,0,2,26);
   knob(1042,384,10,"TUNE",e.channel[10].tune,-12,12,26);
   knob(1150,384,10,"DECAY",e.channel[10].decayPercent,25,400,26);
  }else if(page==5){
   knob(826,384,11,"DELAY",fx.delay,0,1,26);
   knob(934,384,11,"TIME",fx.time,.01f,1,26);
   knob(1042,384,11,"FDBK",fx.feedback,0,.92f,26);
   knob(1150,384,11,"REVERB",fx.reverb,0,1,26);
  }else if(page==6){
   knob(826,384,11,"REVERB",fx.reverb,0,1,26);
   knob(934,384,11,"ROOM",fx.room,0,1,26);
   knob(1042,384,11,"DRIVE",fx.drive,0,1,26);
   knob(1150,384,11,"DELAY",fx.delay,0,1,26);
  }else if(page==8){
   knob(826,384,10,"WAVE",m.shape,0,9,26);
   knob(934,384,10,"DETUNE",m.detune,-24,24,26);
   knob(1042,384,10,"BALANCE",m.balance,0,1,26);
   knob(1150,384,10,"FILTER",m.filter,0,2,26);
  }else if(page==9){
   knob(826,384,10,"CUTOFF",m.cutoff,0,1,26);
   knob(934,384,10,"RES",m.resonance,0,1,26);
   knob(1042,384,10,"KEY",m.keytrack,0,1,26);
   knob(1150,384,10,"MOD EG",m.envShape,0,2,26);
  }else if(page==10){
   knob(826,384,10,"EG TIME",m.envTime,.002f,3,26);
   knob(934,384,10,"PITCH EG",m.pitchEG,-1,1,26);
   knob(1042,384,10,"CUT EG",m.cutEG,-1,1,26);
   knob(1150,384,10,"ATTACK",m.attack,0,1,26);
  }else if(page==11){
   knob(826,384,10,"LFO",m.lfo,0,6,26);
   knob(934,384,10,"LFO HZ",m.speed,.05f,30,26);
   knob(1042,384,10,"P LFO",m.pitchLFO,-1,1,26);
   knob(1150,384,10,"C LFO",m.cutLFO,-1,1,26);
  }else{
   key(780,356,100,"ON",motion.enabled);
   key(890,356,100,"REC",motion.record);
   key(1000,356,100,"LANE");key(1110,356,100,"CLEAR");
  }
  key(790,463,130,play?"STOP":"PLAY",play);key(934,463,130,"MUTE",c.mute);key(1078,463,130,"GRID");
  for(int i=0;i<4;++i){char n[]={char('A'+i),0};key(42+90*i,554,80,n,unsigned(i)==bank);}
  key(410,554,100,"PREV");key(520,554,140,pages[page],true);
  key(670,554,100,"NEXT");key(780,554,150,"MOTION",motion.record);
  key(940,554,150,lanes[motion.lane]);key(1110,554,110,"EXIT");
  for(int i=0;i<16;++i){
   int x=77+75*i;
   std::snprintf(buf,sizeof buf,"%d",1+i);
   txt(x,640,buf);
   bool on=e.sequencer.track[part].pattern[bank*16+i].on;
   disk(x,677,10,on?0x9e263e:0x482832);disk(x,677,6,on?0xff5366:0x79404b);
   key(x-33,703,66,i<11?(i==10?"MLT":names[i]):buf,on);
  }
 }
 void move(int y){
  if(drag<0)return;
  auto& k=controls[drag];
  *k.value=std::clamp(base+(origin-y)*(k.hi-k.lo)/240.f,k.lo,k.hi);
  auto& m=e.multi;
  if(k.value==&m.mode||k.value==&m.note||k.value==&m.ratio||k.value==&m.algo||k.value==&m.eg||k.value==&m.lfo||k.value==&m.shape||k.value==&m.filter||k.value==&m.envShape)
   *k.value=std::round(*k.value);
  if(k.value==&tempo)e.sequencer.tempo(tempo);
 }
 void down(int x,int y,bool& run){
  drag=-1;
  for(int i=0;i<count;++i){
   auto& k=controls[i];
   if(std::abs(x-k.x)>46||std::abs(y-k.y)>46)continue;
   drag=i;origin=y;base=*k.value;
   if(k.track<11){part=k.track;e.trigger(part,.85f);}
   return;
  }
  if(page==7&&y>=356&&y<418){
   auto& m=e.motion;
   if(x>=780&&x<880)m.enabled=!m.enabled;
   if(x>=890&&x<990){m.record=!m.record;m.target=part;}
   if(x>=1000&&x<1100&&!m.record)m.lane=(m.lane+1)%4;
   if(x>=1110&&x<1210&&!m.record)m.clear(part,m.lane);
  }
  if(y>=463&&y<525){
   if(x>=790&&x<920){play=!play;if(play)e.sequencer.start();else e.stop();}
   if(x>=934&&x<1064)e.channel[part].mute=!e.channel[part].mute;
   if(x>=1078&&x<1208)grid=true;
  }
  if(y>=554&&y<616){
   if(x>=42&&x<402)bank=(x-42)/90;
   if(x>=410&&x<510)page=(page+11)%12;
   if(x>=520&&x<660)page=0;
   if(x>=670&&x<770)page=(page+1)%12;
   if(x>=780&&x<930)page=7;
   if(x>=940&&x<1090&&!e.motion.record)e.motion.lane=(e.motion.lane+1)%4;
   if(x>=1110&&x<1220)run=false;
  }
  if(y>=635&&y<780&&x>=40&&x<1240){
   unsigned step=bank*16+(x-40)/75;
   auto& t=e.sequencer.track[part];
   t.pattern[step].on=!t.pattern[step].on;
   t.length=std::max(t.length,step+1);
   if(t.pattern[step].on&&!play)e.trigger(part,.85f);
  }
 }
};
