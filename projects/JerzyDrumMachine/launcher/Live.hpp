// Included by Panel. The two left columns mirror pads 13/14 down to 1/2.
using Groups=jerzy::LaneGroups;
int tileIndex[8]{},focus=-1,previousPart=-1;
bool control=false,menu=false,moved=false;
unsigned group=0,savedLane[11]{},savedGroup[11]{};
void remember(){
 if(previousPart>=0&&unsigned(previousPart)!=part){
  savedLane[previousPart]=e.motion.lane;savedGroup[previousPart]=group;
  group=savedGroup[part];e.motion.lane=savedLane[part];focus=-1;drag=-1;
 }
 previousPart=int(part);
}
void drawList(){
 box(0,0,1280,800,0x191b1f);
 txt(166,24,"MOTION LANES",4);
 txt(656,26,names[part],3,0x52ec93);
 key(1090,10,170,"CLOSE");
 for(unsigned j=0;j<Groups::Count;j++)if(Groups::available(part,j))
  key(10+114*j,88,111,Groups::names[j],group==j);
 auto list=Groups::list(e.motion,part,group);
 if(!list.size)txt(640,350,"NO ACTIVE LANES",4);
 for(unsigned i=0;i<list.size;i++){
  int x=12+179*(i%7),y=166+78*(i/7);
  unsigned k=list.keys[i];
  key(x,y,174,Motion::specs[k].name,k==e.motion.lane);
  for(unsigned j=0;j<64;j++)if(e.motion.get(part,k,j)){box(x+8,y+50,158,5,0x087132);break;}
 }
}
void listTap(int x,int y){
 if(y<80){menu=false;return;}
 if(y>=88&&y<150&&x>=10){
  unsigned g=(x-10)/114;
  if(g<Groups::Count&&Groups::available(part,g))group=g;
 }
 if(y>=166&&x>=12&&(x-12)/179<7&&(y-166)%78<62){
  unsigned i=(y-166)/78*7+(x-12)/179;
  auto list=Groups::list(e.motion,part,group);
  if(i<list.size){e.motion.lane=list.keys[i];e.motion.liveValue=false;menu=false;}
 }
}
void nudge(int index,int dir,bool wrap){
 if(index<0||index>=count)return;
 auto k=controls[index];float v=*k.value;
 float delta=k.choice||page==3||k.value==&e.multi.note?1:(k.hi-k.lo)/64;
 float next=v+dir*delta;
 if(wrap&&next>k.hi)next=k.lo;
 if(wrap&&next<k.lo)next=k.hi;
 drag=index;origin=0;base=std::clamp(next,k.lo,k.hi);move(0);drag=-1;
}
void release(){
 if(drag<0||drag>=count){drag=-1;return;}
 auto k=controls[drag];
 if(!moved&&k.value==&laneDial)menu=true;
 else if(!moved&&k.choice)nudge(drag,1,true);
 drag=-1;
 if(k.track<11&&!play)e.trigger(k.track,.85f);
}
void livePad(int n){
 if(menu){if(n==15)menu=false;return;}
 if(n==15){control=false;focus=-1;return;}
 if(n==14){bank=(bank+1)%4;return;}
 if(n==10||n==11){if(!e.motion.record)part=(part+(n==10?10:1))%11;return;}
 auto& c=e.channel[part];
 if(n==6){c.mute=!c.mute;return;}
 if(n==7){c.solo=!c.solo;return;}
 draw();
 if(n%4<2){
  focus=(3-n/4)*2+n%4;
  if(page==5&&focus>=4){
   auto& m=e.motion;
   if(focus==4)m.enabled=!m.enabled;
   if(focus==5){m.record=!m.record;m.target=part;m.liveValue=false;}
   if(focus==6&&!m.record){control=false;m.stepRec=true;}
   if(focus==7&&!m.record)m.write(part,m.lane,bank*16+cursor,e.position(part,m.lane,bank*16+cursor));
   return;
  }
  int j=tileIndex[focus];
  if(j>=0&&controls[j].choice)nudge(j,1,true);
 }else if(focus>=0)nudge(tileIndex[focus],n==2?-1:1,false);
}
void colors(jerzy::PadLights& rgb){
 auto& f=rgb.control;f.fill(0x282828);
 if(focus>=0)f[(3-focus/2)*4+focus%2]=0x003f7f;
 if(page==5){
  if(e.motion.enabled)f[4]=0x007f22;
  if(e.motion.record)f[5]=0x7f0000;
 }
 if(e.channel[part].mute)f[6]=0x007f22;
 if(e.channel[part].solo)f[7]=0x007f22;
 f[15]=0x7f3000;f[2]=f[3]=0x003f7f;
}
