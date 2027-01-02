#pragma once
#define DRUMLOG_STANDALONE
#include "../plugin/Drumlog.cpp"
#include <fstream>
struct Cell {int page,id,x,y,w,h,n,total,selector,option,off,on,value;const char* title;};
#include "Layout.inc"
struct Surface {
 Drumlog instrument;
 jerzy::Engine& e=instrument.engine;
 std::vector<uint32_t> art=std::vector<uint32_t>(surfaceSize),pixels=std::vector<uint32_t>(1280*800);
 mpc::MidiEvent events[64]{};
 bool listOpen=false,moved=false;
 int count=0,page=0,drag=-1,origin=0,group=0;
 bool grid=false,playing=false,save=false,dirty=true,loaded=false;
 float base=0,bpm=120;
 const char* status="READY";
#include "SongFiles.hpp"
 Surface(){
  std::ifstream file("Surface.bin",std::ios::binary);
  loaded=bool(file.read(reinterpret_cast<char*>(art.data()),surfaceSize*4));
  instrument.prepare(44100,256);
  if(e.patterns.readFile("Patterns.jdp"))instrument.recall(e.patterns.slot);
  instrument.mapping.load();
  if(std::ifstream("PadMap.bin")){
   instrument.set(530,instrument.mapping.layout);
   for(int j=0;j<16;j++)instrument.set(536+j,instrument.mapping.saved[j]);
  }
  instrument.edit(true);
 }
 void midi(int note,int v){
  if(count<64)events[count++]=v?mpc::MidiEvent::noteOn(0,note,v):mpc::MidiEvent::noteOff(0,note);
  dirty=true;
 }
 void render(float* b){
  float l[256],r[256];float* outs[]={l,r};
  mpc::ProcessContext c;c.numFrames=256;c.numOutputs=2;c.outputs=outs;
  c.transport.valid=true;c.transport.playing=playing;c.transport.tempoValid=true;c.transport.bpm=bpm;
  c.midi=events;c.numMidiEvents=count;
  int learn=instrument.mapping.next;
  if(page<6)instrument.selectCtrlPage(page);
  if(instrument.armed==3)for(int j=0;j<count;j++)
   if(events[j].isNoteOn()&&instrument.mapping.index(events[j].note())==14)save=true;
  int prior=instrument.getInt(700);
  instrument.process(c);count=0;
  if(instrument.tempoLoaded){bpm=instrument.tempoLoaded;instrument.tempoLoaded=0;instrument.set(1,0);}
  if(instrument.getInt(700)!=prior)dirty=true;
  if(instrument.finished&&playing){playing=false;instrument.set(1,0);dirty=true;}
  if(learn>=0&&!instrument.getBool(529)&&instrument.mapping.layout==2&&!instrument.mapping.save())status="MAP ERROR";
  if(save){save=false;status=e.patterns.writeFile("Patterns.jdp")?"SAVED":"DISK ERROR";}
  for(int j=0;j<256;j++){b[2*j]=l[j];b[2*j+1]=r[j];}
 }
 void blit(int x,int y,int w,int h,int index){
  for(int j=0;j<h;j++)std::copy_n(art.data()+index+j*w,w,pixels.data()+(y+j)*1280+x);
 }
 void box(int x,int y,int w,int h,unsigned color){
  for(int j=0;j<h;j++)std::fill_n(pixels.data()+(y+j)*1280+x,w,color);
 }
 void text(int x,int y,int w,std::string s,unsigned color=0xfaffff){
  if(s.empty())return;
  int cw=std::min(16,w/int(s.size()));if(cw<1)return;
  x+=(w-cw*int(s.size()))/2;
  for(unsigned char c:s){
   if(c>=32&&c<128)for(int j=0;j<32;j++)for(int k=0;k<cw;k++){
    unsigned a=art[fontBase+j*2112+(c-32)*22+11+(k-cw/2)*16/cw]&255;
    if(a>75)pixels[(y+j)*1280+x+k]=color;
   }
   x+=cw;
  }
 }
 bool visible(const Cell& c)const{return c.page==page&&(c.selector<0||instrument.getInt(c.selector)==c.option);}
 std::string label(int i){
  std::string result;float v=instrument.get(i);
  if(!instrument.formatValue(i,v,result))result=instrument.param(i).display(v);
  return result;
 }
 void draw(){
  if(listOpen){
   box(0,0,1280,800,0x15161a);
   text(0,16,1280,"MOTION    /    "+label(596)+"    /    TAP HERE TO CLOSE");
   auto l=jerzy::LaneGroups::list(e.motion,instrument.getInt(73),instrument.getInt(596));
   for(unsigned j=0;j<l.size;j++){
    int x=j%5*256,y=64+j/5*66;
    bool selected=int(l.keys[j])==instrument.getInt(74);
    box(x+3,y+3,250,60,selected?0x25ff7b:0xc2c5ca);
    text(x+6,y+16,244,jerzy::Motion::specs[l.keys[j]].name,0x151820);
   }
   if(!l.size)text(0,360,1280,"NO ACTIVE LANES");
   return;
  }
  static constexpr const char* titles[]={"DRUMS","SAMPLE","MULTI","SEQ","FX","MIX"};
  box(0,0,1280,800,0x15161a);
  for(int j=0;j<9;j++){
   int x=j*142;box(x+3,4,136,68,j==page?0x47494d:0x282a31);
   text(x,21,140,j<6?titles[j]:j==6?(playing?"STOP":"PLAY"):j==7?"GRID":"EXIT");
   if(j==page||(j==6&&playing))box(x+10,66,120,4,j==page?0xff3048:0x30ff80);
  }
  blit(0,80,1280,628,page*1280*628);
  for(auto& c:cells)if(visible(c)){
   int i=c.id;
   if(c.off){
    bool on=c.value?(i>=641&&instrument.getBool(i)):c.total==1?instrument.getBool(i):instrument.getInt(i)==c.n;
    if(!c.value&&c.x>=880&&c.y<464&&instrument.armed==page)
     on|=instrument.pulse[(c.y-80)/96*2+(c.x-880)/198]>0;
    blit(c.x,c.y,c.w,c.h,on?c.on:c.off);
    if(c.value){
     text(c.x+6,c.y+(c.h<=56?-1:12),c.w-12,c.title,0x141820);
     text(c.x+6,c.y+c.h/2-4,c.w-12,label(i),0x00492c);
    }
   }else{
    blit(c.x,c.y,80,80,dialBase+6400*std::clamp(int(96*instrument.getNormalised(i)+.5f),0,96));
    text(c.x+84,c.y,119,c.title);text(c.x+85,c.y+39,112,label(i),0x48ff94);
   }
  }
  blit(1,577,1278,16,lightsBase+instrument.getInt(527)*1278*16);
  text(4,738,190,"- "+std::to_string(int(bpm))+" +");
  text(202,738,208,status);
  if(page==6){
   static const char* names[]={"IRON","BLACK","CLOCK","DESERT","USER","STORE","DRUMS"};
   for(int j=0;j<7;j++){box(410+123*j,717,119,68,j==confirm?0x9b4422:0x33404a);text(410+123*j,736,119,names[j]);}
   return;
  }
  text(430,738,220,"STEP "+std::to_string(instrument.getInt(292)*16+instrument.getInt(293)));
  text(660,738,244,"PAD "+label(290));
  text(912,738,354,instrument.getBool(72)?"LIVE REC":instrument.getBool(575)?"STEP REC":label(74),0x60ffab);
 }
 void down(int x,int y,bool& run){
  dirty=true;drag=-1;moved=false;
  if(listOpen){
   if(y>=64){
    unsigned j=(y-64)/66*5+x/256;
    auto l=jerzy::LaneGroups::list(e.motion,instrument.getInt(73),instrument.getInt(596));
    if(j<l.size)instrument.set(74,l.keys[j]);
   }
   listOpen=false;return;
  }
  if(page==6&&y>=717&&y<785&&x>=410&&x<1271){songFile((x-410)/123);return;}
  confirm=-1;
  if(y<80){
   int j=x/142;if(j<6){page=j;if(page<6)instrument.selectCtrlPage(page);if(j==2)instrument.set(73,10);if(j==1&&instrument.getInt(73)<8)instrument.set(73,8);}
   else if(j==6){playing=!playing;instrument.set(1,playing);}
   else if(j==7)grid=true;
   else run=false;
   return;
  }
  if(y>=710&&x<200){bpm=std::clamp(bpm+(x<100?-1:1),20.f,300.f);return;}
  for(auto& c:cells)if(visible(c)&&x>=c.x&&x<c.x+c.w&&y>=c.y&&y<c.y+c.h){
   int i=c.id;if(i==533||i==700||i==701||(i>=674&&i<=677))return;
   if(page==3&&x>=1017&&x<1136&&c.y==465){
    if(instrument.armed>=0)instrument.put(607+instrument.armed,0);
    page=6;return;
   }
   if(page==6&&c.y==465&&x>=1097){page=3;return;}
   if(c.total>1)instrument.set(i,c.n);
   else if(c.value&&i>=641){drag=i;origin=y;base=instrument.getNormalised(i);}
   else if(c.value)instrument.stepControl(i,1);
   else if(c.off){instrument.set(i,!instrument.getBool(i));if(i==318)save=true;}
   else{drag=i;origin=y;base=instrument.getNormalised(i);}
   return;
  }
 }
 void release(){
  if(!moved&&(drag==74||(drag>=597&&drag<=606)))listOpen=true;
  else if(!moved&&drag>=0&&instrument.param(drag).kind==mpc::Param::Kind::Choice)instrument.stepControl(drag,1);
  drag=-1;dirty=true;
 }
 void move(int y){
  if(drag<0)return;
  if(std::abs(y-origin)<5&&!moved)return;
  moved=true;
  instrument.setNormalised(drag,std::clamp(base+(origin-y)/190.f,0.f,1.f));dirty=true;
 }
};
