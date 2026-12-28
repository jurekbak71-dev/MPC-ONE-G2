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
   if(i==8||i==9){txt(x,45,"EMPTY",2,0x989196);txt(x,82,names[i]);continue;}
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
  txt(701,265,"SP1 EMPTY",3,0x989196);txt(701,322,"SP2 EMPTY",3,0x989196);
  txt(987,126,"JERZY DRUMLOG",5);
  box(786,177,422,146,0x393739);box(793,184,408,132,0x080a11);
  char buf[40];
  std::snprintf(buf,sizeof buf,"%s   BANK %c   %d BPM",names[part],'A'+bank,int(tempo));
  txt(997,204,buf,4);
  if(drag>=0){
   auto& k=controls[drag];
   std::snprintf(buf,sizeof buf,"%s  %d",k.title,int(std::round(*k.value*(k.hi==1?100:1))));
   txt(997,251,buf,4);
  }else for(int i=0;i<16;++i)
   box(812+i*23,e.sequencer.track[part].pattern[bank*16+i].on?252:277,16,5,0xe4eef9);
  auto& c=e.channel[part];
  knob(826,384,part,"TUNE",c.tune,-12,12,26);
  knob(934,384,part,"DECAY",c.decayPercent,25,400,26);
  knob(1042,384,part,"PAN",c.pan,-1,1,26);
  knob(1150,384,11,"TEMPO",tempo,40,250,26);
  key(790,463,130,play?"STOP":"PLAY",play);key(934,463,130,"MUTE",c.mute);key(1078,463,130,"GRID");
  for(int i=0;i<4;++i){char n[]={char('A'+i),0};key(42+90*i,554,80,n,unsigned(i)==bank);}
  txt(631,576,"STEP EDIT",4);txt(964,576,"DRAG KNOBS UP-DOWN",3);key(1110,554,110,"EXIT");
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
  if(y>=463&&y<525){
   if(x>=790&&x<920){play=!play;if(play)e.sequencer.start();else e.stop();}
   if(x>=934&&x<1064)e.channel[part].mute=!e.channel[part].mute;
   if(x>=1078&&x<1208)grid=true;
  }
  if(y>=554&&y<616){
   if(x>=42&&x<402)bank=(x-42)/90;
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
