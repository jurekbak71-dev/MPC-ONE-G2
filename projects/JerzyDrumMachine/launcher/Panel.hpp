#pragma once
#include "../core/FactoryPattern.hpp"
#include <vector>
#include "../core/LaneGroups.hpp"
#include "../core/PadLights.hpp"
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
 bool grid=false,audio=true;
 unsigned mode=0,cursor=0;
 jerzy::PadMap mapping;
 bool lights=false,touched=false,mapError=false;
 unsigned portState=0,held=0;
 const char* status="";
 float vals[12]={1,16,16,1,1,80,100,0,1,0,0,0};
 void load(unsigned n){
  if(e.motion.record)return;
  e.patterns.slot=n;e.patterns.recall(e.sequencer,e.motion);
  status=e.patterns.slots[n][0]?"LOADED":"EMPTY";
 }
 void flip(unsigned i){
  cursor=i;
  auto& tr=e.sequencer.track[part];unsigned step=16*bank+i;
  auto& h=tr.pattern[step];h.on=!h.on;
  if(h.on&&tr.length<=step){tr.length=step+1;e.sequencer.rewind();}
 }

 unsigned page=0;
 bool follow=true;
 static constexpr const char* pages[]={"DRUMS","SAMPLE","MULTI","SEQ","FX","MIX"};
 using Motion=jerzy::Motion;
 float laneDial=0,valueDial=0;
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
   char glyph=(*str>='a'&&*str<='z')?char(*str-'a'+'A'):*str;
   auto g=std::strchr(chars,glyph);
   if(*str=='/'){for(int z=0;z<7*scale;z++)box(x+(7*scale-z)*4/7,y+z,scale,1,color);continue;}
   if(!g)continue;
   for(int j=0;j<7;j++)for(int k=0;k<5;k++)if(font[g-chars][j]&(16>>k))
    box(x+k*scale,y+j*scale,scale,scale,color);
  }
 }
 struct Knob {int x,y; unsigned track; const char* title; float* value; float lo,hi; bool tile,choice;};
 std::array<Knob,32> controls{};
 int count=0;
#include "Live.hpp"
 void knob(int col,int row,unsigned t,const char* name,float& v,float lo,float hi,const char* label=nullptr){
  int x=94+156*col,y=136+134*row+(page==5&&row==1?3:0);
  const bool held=drag==count;
  bool tile=col<4&&row<2;
  int i=row*4+col;
  if(tile){
   x=171+(i%2)*312;y=111+(i/2)*68;tileIndex[i]=count;
  }
  controls[count++]={x,y,t,name,&v,lo,hi,tile,label!=nullptr&& &v!=&valueDial&& &v!=&laneDial};
  float u=(v-lo)/(hi-lo);
  if(tile){
   box(x-152,y-31,304,63,held||(control&&i==focus)?0x55bfff:0x505860);
   box(x-149,y-28,298,57,0x2d3237);
   txt(x-77,y-12,name,std::strlen(name)>7?2:3,0xc3cbd3);
   char val[32];
   if(!label){
    if(page==3||hi>=100)std::snprintf(val,sizeof val,"%d",int(v));
    else std::snprintf(val,sizeof val,"%.2f",double(v));
    label=val;
   }
   txt(x+71,y-13,label,std::strlen(label)>8?2:std::strlen(label)>6?3:4);
   box(x-141,y+20,int(282*u),5,0x52ec93);
   return;
  }
  double a=(u-.5)*4.8;
  disk(x+2,y+5,37,0x0b0a0c);disk(x,y,35,0x88868a);
  disk(x,y+1,34,0x39383c);disk(x,y-2,31,0x535256);
  for(int j=11;j<34;++j)disk(x+int(j*std::sin(a)),y-int(j*std::cos(a)),2,0xf0ede5);
  for(int j=0;j<=32;++j){
   double b=(j/32.-.5)*4.8;
   disk(x+int(42*std::sin(b)),y-int(42*std::cos(b)),2,j<=u*32?0xf24f66:0x39383b);
  }
  txt(x,y+41,name,std::strlen(name)>8?2:std::strlen(name)>6?3:4,t==part?0xff7685:0xede9e6);
  char value[24];
  if(!label){
   if(hi>=800)std::snprintf(value,sizeof value,"%d",int(v));
   else if(hi==1||hi==.92f)std::snprintf(value,sizeof value,"%d%%",int(std::round(v*100)));
   else if(hi==400)std::snprintf(value,sizeof value,"%d%%",int(v));
   else std::snprintf(value,sizeof value,"%.2f",double(v));
   label=value;
  }
  txt(x,y+70,label,std::strlen(label)>8?2:3,held?0xffffff:0xc2bfc4);
 }
 void key(int x,int y,int w,const char* name,bool active=false){
  if(y>=80){
   box(x,y,w,62,0x191b1f);box(x+2,y+2,w-4,58,active?0x52ec93:0xc6cbd0);
   txt(x+w/2,y+20,name,std::strlen(name)*18+10>unsigned(w)?2:3,0x10191b);
   return;
  }
  box(x,y,w,62,0x100f12);box(x+1,y+1,w-2,58,active?0xa02239:0x38373c);
  box(x+2,y+2,w-4,2,active?0xff697e:0x615f64);
  txt(x+w/2,y+20,name,std::strlen(name)*18+6>unsigned(w)?2:3);
 }
 void draw(){
  if(e.patterns.undoTarget>=0&&e.patterns.undoTarget<11&&unsigned(e.patterns.undoTarget)!=part)e.patterns.undoTarget=-1;
  remember();
  if(menu){drawList();return;}
  std::fill_n(tileIndex,8,-1);
  count=0;
  box(0,0,1280,800,0x1b191c);
  for(int i=0;i<6;++i)key(16+i*151,10,144,pages[i],unsigned(i)==page);
  key(922,10,114,play?"STOP":"PLAY",play);
  key(1043,10,106,"GRID");key(1156,10,108,"EXIT");
  auto& c=e.channel[part];auto& m=e.multi;auto& fx=e.inserts[part];auto& motion=e.motion;
  auto& shape=e.shapes[part];auto& bus=e.bus;
  auto strip=[&](int row){
   knob(0,row,part,"TUNE",c.tune,-12,12);
   knob(1,row,part,"DECAY",c.decayPercent,25,400);
   knob(2,row,part,"GAIN",c.gain,0,1);
   knob(3,row,part,"PAN",c.pan,-1,1);
  };
  if(page<2||(page==2&&part!=10)){
   strip(0);
   const char* tone[]={"DRIVE","SNAPPY","DETUNE","DETUNE"};
   if(part<4)knob(0,2,part,tone[part],c.character,part?-1:0,1);
   if(part==8||part==9){
    knob(0,2,part,"ATTACK",c.attack,0,1);
    txt(440,388,e.ready(part-8)?(part==8?"SP1.WAV":"SP2.WAV"):"EMPTY");
   }else if(page==1)txt(900,415,"SP1 SP2",2);
   if(page==2)txt(920,410,"MULTI",2);
   knob(0,1,part,"DELAY",fx.delay,0,1);knob(1,1,part,"REVERB",fx.reverb,0,1);
   knob(2,1,part,"FX DRIVE",fx.drive,0,1);
   knob(3,1,part,"SEND",shape.send,0,1);
   const char* models[]={"CLASSIC","WARM","BRIGHT"};
   knob(4,0,part,"MODEL",shape.model,0,2,models[int(shape.model)]);
   knob(5,0,part,"TONE",shape.tone,-1,1);knob(6,0,part,"PUNCH",shape.punch,0,1);
   txt(940,270,names[part],6,0xff7685);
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
    knob(1,1,10,"COLOR",m.color,0,1);knob(2,1,10,"PEAK",m.peak,0,1);knob(3,1,10,"PAN",c.pan,-1,1);
   }else{
    const char* waves[]={"WAV","SAW SAW","SQR SQR","TRI TRI","SAW SQR","SAW TRI","SQR TRI","RING 1","RING 2","RING 3"};
    const char* filters[]={"LP","BP","HP"};const char* env[]={"D","A1D","A2D"};
    const char* shapes[]={"TRI","SAW","SQR","TRAP","PEAK","HOLD","RANDOM"};
    knob(0,1,10,"WAVE",m.shape,0,9,waves[int(m.shape)]);
    if(m.shape==0){knob(1,1,10,"MORPH",m.morph,0,1);knob(2,1,10,"PAN",c.pan,-1,1);knob(3,1,10,"SEND",shape.send,0,1);}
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
   auto& seq=e.sequencer;auto& tr=seq.track[part];auto& h=tr.pattern[bank*16+cursor];
   vals[0]=e.patterns.slot+1;vals[2]=tr.length;vals[3]=tr.rate;vals[4]=cursor+1;
   vals[5]=std::round(100*h.velocity);vals[6]=std::round(100*h.probability);
   vals[7]=h.offset;vals[8]=h.ratchet;vals[9]=h.alternate;vals[10]=h.ramp;vals[11]=seq.swing;
   const char* rates[]={"1-8","1-16","1-32"};
   const char* masks[]={"ALL","10","01","100","010","110","001","101","011","1000","0100","1100","0010","1010","0110","1110","0001","1001","0101","1101","0011","1011","0111"};
   knob(0,0,11,"SLOT",vals[0],1,16);knob(1,0,11,"ALL LEN",vals[1],1,64);
   knob(2,0,11,"LENGTH",vals[2],1,64);knob(3,0,11,"RATE",vals[3],0,2,rates[tr.rate]);
   key(646,112,148,"TRIPLET",tr.triplet);key(802,112,148,"POLY",tr.poly);
   key(958,112,148,"SYNC");key(1114,112,148,"RANDOM");
   const char* titles[]={"STEP","VEL","CHANCE","OFFSET","RATCHET","ALT","RAMP","SWING"};
   int lo[]={1,0,0,-50,1,0,-100,0},hi[]={16,100,100,49,4,22,100,49};
   for(int i=0;i<8;i++)knob(i,1,11,titles[i],vals[4+i],lo[i],hi[i],i==5?masks[h.alternate]:nullptr);
   const char* acts[]={"SAVE","LOAD","CLR PART","CLR ALL","COPY","PASTE"};
   for(int i=0;i<6;i++)key(18+156*i,378,152,acts[i]);
   txt(1099,400,status,2);
  }else if(page==4){
   knob(0,0,11,"DELAY",fx.delay,0,1);knob(1,0,11,"TIME",fx.time,.01f,1);
   knob(2,0,11,"FDBK",fx.feedback,0,.92f);knob(3,0,11,"REVERB",fx.reverb,0,1);
   knob(4,0,11,"ROOM",fx.room,0,1);knob(5,0,11,"DRIVE",fx.drive,0,1);
   const char* delays[]={"DIG MONO","DIG ST","ANALOG","TAPE"};
   const char* verbs[]={"ROOM","HALL","PLATE","SPRING"};
   const char* filters[]={"OFF","LPF","HPF","BPF"};
   knob(6,0,part,"DLY TYPE",fx.delayKind,0,3,delays[int(fx.delayKind)]);
   knob(7,0,part,"REV TYPE",fx.space,0,3,verbs[int(fx.space)]);
   strip(1);
   key(18,378,152,"DLY SYNC",fx.sync!=0);
   knob(1,2,11,"DIV",fx.division,0,11,jerzy::Effects::labels[int(fx.division)]);
   key(330,378,152,"PAD RGB",lights);
   const char* maps[]={"36-51","ONE G2","USER"};
   key(486,378,152,maps[mapping.layout],mapping.layout!=0);
   key(642,378,152,"LEARN",mapping.next>=0);
   char prompt[24];
   if(mapping.next>=0)std::snprintf(prompt,sizeof prompt,"PAD %d",mapping.next+1);
   else std::snprintf(prompt,sizeof prompt,"%s",mapError?"MAP ERR":lights?jerzy::PadLights::names[portState]:"OFF");
   txt(875,398,prompt,3,0x7affae);
   knob(4,1,part,"FILTER",fx.filterKind,0,3,filters[int(fx.filterKind)]);
   knob(5,1,part,"CUT HZ",fx.cut,30,18000);knob(6,1,part,"RES",fx.res,0,1);
   knob(7,1,part,"SEND",shape.send,0,1);
  }else{
   strip(0);
   key(20,216,304,"MOTION",motion.enabled);key(332,216,304,"LIVE REC",motion.record);
   key(20,284,304,"STEP REC",motion.stepRec);key(332,284,304,"WRITE");
   knob(4,0,part,"SEND",shape.send,0,1);
   knob(5,0,11,"DJ FLT",bus.dj,-1,1);knob(6,0,11,"COMP DB",bus.threshold,-48,0);
   knob(7,0,11,"RATIO",bus.ratio,1,16);
   knob(0,2,11,"LOW DB",bus.low,-12,12);knob(1,2,11,"MID DB",bus.mid,-12,12);
   knob(2,2,11,"HI DB",bus.high,-12,12);knob(3,2,11,"ATK MS",bus.attack,1,80);
   knob(4,2,11,"REL MS",bus.release,20,800);
   unsigned k=motion.lane,s=bank*16+cursor;
   laneDial=k;valueDial=motion.record&&motion.liveValue?motion.live:e.position(part,k,s);
   char val[24];std::snprintf(val,sizeof val,"%.4g",double(Motion::scale(part,k,valueDial)));
   knob(4,1,11,"LANE",laneDial,0,Motion::count-1,Motion::specs[k].name);
   knob(5,1,11,"VALUE",valueDial,0,1,Motion::valid(part,k)?(k==18?jerzy::Effects::labels[int(Motion::scale(part,k,valueDial))]:val):"N/A");
   key(958,231,146,"CLR LANE");key(1112,231,146,"NEXT");
   key(958,296,146,"CLR STEP");key(1112,296,146,"CLR PART");
   key(800,378,148,"LANES");
   std::snprintf(val,sizeof val,"STEP %u",s+1);txt(874,449,val,2,0x55ffbb);

  }
  if(page!=3&&(page!=2||part!=10||m.mode!=2||m.shape==0)){
   knob(6,2,11,"BPM",tempo,40,250);
   knob(7,2,11,"MASTER",volume,0,1);
  }
  for(int i=0;i<4;i++){char a[]={char('A'+i),0};key(16+i*84,501,78,a,bank==unsigned(i));}
  key(356,501,124,"MUTE",c.mute);key(487,501,124,"SOLO",c.solo);
  key(618,501,148,"FOLLOW",follow);
  const char* modes[]={"PAD PLAY","PAD MUTE","PAD SOLO","PAD PART","PAD STEP","PAD SLOT"};
  key(779,501,188,modes[mode],mode!=0);
  key(975,501,138,"CTRL",control);
  box(1116,501,149,60,0x080a10);
  char buf[40];
  std::snprintf(buf,sizeof buf,"%s %d",names[part],int(tempo));
  txt(1190,520,audio?buf:"NO AUDIO",2,motion.record?0xff6976:0xd9e8fc);
  for(unsigned i=0;i<11;i++)key(16+114*i,576,108,names[i],part==i);
  for(int i=0;i<16;i++){
   bool on=page==5?motion.get(part,motion.lane,bank*16+i)!=0:e.sequencer.track[part].pattern[bank*16+i].on;
   int x=16+i*78;
   if(play&&e.playhead[page==5?Motion::owner(part,motion.lane):part]==int(bank*16+i))box(x+8,642,60,10,0x39ff8b);
   disk(x+36,666,10,on?0xfb445a:0x552931);
   box(x,679,76,108,on?0xa02239:i%4==0?0x55535a:0x39383e);
   if(page==5){
    unsigned v=motion.get(part,motion.lane,bank*16+i);
    if(v)box(x+4,771-v*80/255,68,4,0xffdc92);
    if(unsigned(i)==cursor)box(x,679,76,6,0x55ffbb);
   }
   std::snprintf(buf,sizeof buf,"%u",1+bank*16+i);
   txt(x+37,721,buf,4);
  }
 }
 void move(int y){
  if(drag<0||drag>=count)return;
  if(std::abs(origin-y)>3)moved=true;
  if(!moved&&y!=origin)return;
  auto& k=controls[drag];
  *k.value=std::clamp(base+(origin-y)*(k.hi-k.lo)/240.f,k.lo,k.hi);
  if(k.value==&laneDial){
   auto list=Groups::list(e.motion,part,group);
   if(list.size){
    int start=std::max(0,list.find(unsigned(base)));
    int n=std::clamp(start+int(std::round((origin-y)*int(list.size)/240.f)),0,int(list.size)-1);
    e.motion.lane=list.keys[n];
   }e.motion.liveValue=false;return;}
  if(k.value==&valueDial){
   if(e.motion.record){e.motion.liveValue=true;e.motion.live=valueDial;}
   else e.motion.write(part,e.motion.lane,bank*16+cursor,valueDial);
   return;
  }
  if(page==3){
   int id=int(k.value-vals),v=int(std::round(*k.value));*k.value=v;
   auto& seq=e.sequencer;auto& tr=seq.track[part];auto& h=tr.pattern[bank*16+cursor];
   status="";
   switch(id){
    case 0:e.patterns.slot=v-1;break;
    case 1:for(auto& t:seq.track)t.length=v;break;
    case 2:tr.length=v;break;case 3:tr.rate=v;break;case 4:cursor=v-1;break;
    case 5:h.velocity=v*.01f;break;case 6:h.probability=v*.01f;break;
    case 7:h.offset=v;break;case 8:h.ratchet=v;break;case 9:h.alternate=v;break;
    case 10:h.ramp=v;break;case 11:seq.swing=v;break;
   }
   if(id>=1&&id<=3)seq.rewind();else seq.changed();
   return;
  }
  auto& m=e.multi;
  auto& fx=e.inserts[part];
  if(k.value==&fx.division||k.value==&e.shapes[part].model||k.value==&fx.delayKind||k.value==&fx.space||k.value==&fx.filterKind||k.value==&m.mode||k.value==&m.note||k.value==&m.ratio||k.value==&m.algo||k.value==&m.eg||k.value==&m.lfo||k.value==&m.shape||k.value==&m.filter||k.value==&m.envShape)
   *k.value=std::round(*k.value);
  if(k.value==&tempo){tempo=std::round(tempo);e.sequencer.tempo(tempo);for(auto& x:e.inserts)x.tempo(tempo);}
 }
 void select(unsigned t){
  if(!e.motion.record)part=t;
  e.trigger(t,.85f);
 }
 void midi(unsigned note,unsigned velocity){
  if(note>127)return;
  touched=true;
  if(velocity&&mapping.next>=0){control=false;
   if(mapping.learn(note))mapError=!mapping.save();
   return;
  }
  int padIndex=mapping.index(note);
  if(padIndex>=0){if(velocity)held|=1u<<padIndex;else held&=~(1u<<padIndex);}
  if(!velocity){if(!control)e.multi.off(int(note));return;}
  if(control&&padIndex>=0&&!grid){livePad(padIndex);return;}
  if(e.motion.stepRec&&padIndex>=0){cursor=padIndex;return;}
  if(mode&&padIndex>=0){
   unsigned n=padIndex;
   if(mode==4)flip(n);
   else if(mode==5)load(n);
   else if(n<11){
    if(mode==1)e.channel[n].mute=!e.channel[n].mute;
    if(mode==2)e.channel[n].solo=!e.channel[n].solo;
    if(mode==3&&!e.motion.record&&drag<0)part=n;
   }
   return;
  }
  if(padIndex<0||padIndex>10){if(note>46||padIndex>10)e.trigger(10,velocity/127.f,int(note));return;}
  if(follow&&!e.motion.record&&drag<0)part=padIndex;
  e.trigger(padIndex,velocity/127.f);
 }
 void down(int x,int y,bool& run){
  drag=-1;
  if(x<0||x>=1280||y<0||y>=800)return;
  if(menu){listTap(x,y);return;}
  if(y<80){
   if(x>=16&&x<922){page=(x-16)/151;focus=-1;control=false;draw();}
   else if(x>=922&&x<1043){play=!play;if(play)e.sequencer.start();else e.stop();}
   else if(x>=1043&&x<1156){grid=true;control=false;}
   else if(x>=1156)run=false;
   return;
  }
  if(y>=501&&y<563){
   if(x>=975&&x<1113){control=!control;focus=-1;if(control)e.motion.stepRec=false;}
   if(x>=16&&x<352)bank=(x-16)/84;
   if(x>=356&&x<480)e.channel[part].mute=!e.channel[part].mute;
   if(x>=487&&x<611)e.channel[part].solo=!e.channel[part].solo;
   if(x>=779&&x<967)mode=(mode+1)%6;
   if(x>=618&&x<766)follow=!follow;
   return;
  }
  if(y>=576&&y<638&&x>=16&&x<1270){select((x-16)/114);return;}
  if(y>=649&&y<789&&x>=16&&x<1264){
   if(page==5){cursor=(x-16)/78;return;}
   flip((x-16)/78);
   if(e.sequencer.track[part].pattern[bank*16+cursor].on&&!play)e.trigger(part,.85f);
   return;
  }
  if(page==3){
   auto& seq=e.sequencer;auto& tr=seq.track[part];
   if(y>=112&&y<174&&x>=646&&x<1262){
    switch((x-646)/156){
     case 0:tr.triplet=!tr.triplet;seq.rewind();break;
     case 1:tr.poly=!tr.poly;seq.rewind();break;
     case 2:seq.sync(part);break;
     case 3:e.randomPart(part);break;
    }
    return;
   }
   if(y>=378&&y<440&&x>=18&&x<954){
    switch((x-18)/156){
     case 0:e.patterns.save(seq,e.motion);status=e.patterns.writeFile("Patterns.jdp")?"SAVED":"DISK ERROR";break;
     case 1:load(e.patterns.slot);break;
     case 2:status=e.patterns.clearOrUndo(seq,e.motion,part)?"RESTORED":"PART CLEARED";break;
     case 3:status=e.patterns.clearOrUndo(seq,e.motion,11)?"RESTORED":"ALL CLEARED";break;
     case 4:e.copyPart(part);status="COPIED";break;
     case 5:if(e.copied){e.pastePart(part);status="PASTED";}break;
    }
    return;
   }
  }
  if(page==4&&y>=378&&y<440){
   if(x>=18&&x<170){auto& fx=e.inserts[part];fx.sync=!fx.sync;return;}
   if(x>=330&&x<482){lights=!lights;return;}
   if(x>=486&&x<638){mapping.cancel();held=0;mapping.layout=(mapping.layout+1)%3;mapError=!mapping.save();return;}
   if(x>=642&&x<794){if(mapping.next<0){held=0;mapping.begin();}else mapping.cancel();return;}
  }
  if(page==5&&x>=800&&x<948&&y>=378&&y<440){menu=true;return;}
  if(page==5&&x>=20&&x<636&&y>=216&&y<346){
   auto& m=e.motion;
   if(y<278){
    if(x<324)m.enabled=!m.enabled;
    else if(x>=332){m.record=!m.record;m.target=part;m.liveValue=false;m.stepRec=false;}
   }else if(y>=284&&!m.record){
    if(x<324){m.stepRec=!m.stepRec;control=false;}
    else if(x>=332)m.write(part,m.lane,bank*16+cursor,e.position(part,m.lane,bank*16+cursor));
   }
   return;
  }
  if(page==5&&x>=958&&x<1258&&y>=231&&y<358){
   auto& m=e.motion;unsigned s=bank*16+cursor;
   if(y<293){
    if(x>=1112){m.lane=m.next(part,s);m.liveValue=false;}
    else if(!m.record)m.clear(part,m.lane);
   }else if(y>=296&&!m.record){
    if(x>=1112)m.erase(part,-1);
    else if(m.lane>=Motion::master)m.data[m.index(part,m.lane,s)]=0;
    else m.erase(part,s);
   }
   return;
  }
  for(int i=0;i<count;++i){
   const auto& k=controls[i];
   if(std::abs(x-k.x)>(k.tile?152:67)||std::abs(y-k.y)>(k.tile?31:54))continue;
   moved=false;
   for(int j=0;j<8;j++)if(tileIndex[j]==i)focus=j;
   drag=i;origin=y;base=*k.value;
   if(k.track<11&&!play)select(k.track);
   return;
  }
 }
};
