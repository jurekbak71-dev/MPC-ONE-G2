#pragma once
#include "RiffEngine.h"
#include <atomic>
namespace jb {
// Five independently editable section patterns, up to 16 bars, 16 steps per bar.
// The packed atomic representation is persistent and safe to snapshot from the UI thread.
struct Cell {int note=0,vel=90,gate=70,shift=0,art=-1;bool valid=false;};
inline uint32_t pack(Cell c){
 return 0x80000000u | uint32_t(std::clamp(c.note,0,127)) |
 (uint32_t(std::clamp(c.vel,1,127))<<7) |
 (uint32_t(std::clamp(c.gate,1,100))<<14) |
 (uint32_t(std::clamp(c.shift,-24,94)+24)<<21) |
 (uint32_t(std::clamp(c.art,-1,4)+1)<<28);
}
inline Cell unpack(uint32_t x){
 return {int(x&127),std::clamp(int((x>>7)&127),1,127),std::clamp(int((x>>14)&127),1,100),std::clamp(int((x>>21)&127)-24,-24,94),std::clamp(int((x>>28)&7)-1,-1,4),bool(x>>31)};
}
constexpr int CELLS=5*16*16;
inline int index(int section,int bar,int step){return std::clamp(section,0,4)*256+std::clamp(bar,0,15)*16+std::clamp(step,0,15);}
inline int chordAt(const Config& c,int b){int keys[8],n=0;for(int x:c.chords)if(x>=1&&x<=84)keys[n++]=x;return n?keys[b%n]:1;}
inline int pitchForRole(const Config& c,int bar,int role){
 int code=chordAt(c,bar),r=rootNote(code,std::clamp(c.octave,0,2)),q=(code-1)/12;
 constexpr int third[]={4,3,4,3,4,3,5},fifth[]={7,7,7,7,7,6,7},seven[]={10,10,10,10,11,9,10};
 int pitch=role==0?0:role==2?r+third[q]:role==3?r+fifth[q]:role==4?r+seven[q]:role==5?r+12:role==7?r+2:r;
 while(pitch>64)pitch-=12;return pitch;
}
inline int roleFor(const Config& c,int bar,const Cell& cell){
 if(!cell.note)return 0;
 if(cell.art==4&&cell.vel<=65)return 6;
 for(int role:{1,2,3,4,5})if(cell.note==pitchForRole(c,bar,role))return role;
 return 7;
}
inline Cell cellFor(const Pattern& base,int bar,int step){
 for(int i=0;i<base.count;++i){const auto& n=base.notes[i];if(n.step==bar*16+step)
   return {n.note,n.vel,std::clamp(n.length*100/120,1,100),std::clamp(n.tick-(bar*BAR+step*120),-24,94),n.art,true};}
 return {0,90,70,0,-1,true};
}
inline Pattern apply(const Pattern& base,const Config& c,const std::array<std::atomic<uint32_t>,CELLS>& edits){
 Pattern out;out.ticks=base.ticks;
 int cursor=0;
 for(int s=0;s<base.ticks/120;++s){
    const Note* old=nullptr;
    while(cursor<base.count&&base.notes[cursor].step<s)++cursor;
    if(cursor<base.count&&base.notes[cursor].step==s)old=&base.notes[cursor];
    const auto raw=edits[index(c.section,s/16,s%16)].load(std::memory_order_relaxed);
    Cell cell=unpack(raw);Note n;
    if(cell.valid){if(!cell.note)continue;int tick=std::clamp(s*120+cell.shift,0,out.ticks-1);
       n={tick,std::max(12,120*cell.gate/100),cell.note,cell.vel,cell.art,s};}
    else if(old)n=*old;else continue;
    if(out.count){auto& prev=out.notes[out.count-1];if(n.tick<=prev.tick+11)n.tick=prev.tick+12;prev.length=std::clamp(prev.length,1,n.tick-prev.tick);}
    if(n.tick>=out.ticks)break;
    n.length=std::min(n.length,out.ticks-n.tick);out.notes[out.count++]=n;
 }
 return out;
}
inline Pattern song(const std::array<int,8>& sections,Config c,const std::array<std::atomic<uint32_t>,CELLS>& edits){
 Pattern out;out.ticks=0;
 for(int x:sections)if(x>=1&&x<=5){
   c.section=x-1;auto p=apply(generate(c),c,edits);
   for(int j=0;j<p.count&&out.count<MAX_NOTES;++j){auto n=p.notes[j];n.tick+=out.ticks;out.notes[out.count++]=n;}out.ticks+=p.ticks;
 }
 if(out.ticks==0)out.ticks=BAR;
 return out;
}
}
