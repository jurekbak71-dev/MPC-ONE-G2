#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <vector>
#include <string>
#include <cstdio>

namespace jb {
constexpr int PPQ=480, BAR=1920, MAX_NOTES=2048;
struct Note { int tick=0,length=0,note=0,vel=0,art=-1,step=-1; };
struct Pattern { std::array<Note,MAX_NOTES> notes{}; int count=0,ticks=4*BAR; };
struct Config {
    std::array<int,8> chords{22,1,8,3,0,0,0,0};
    int section=0,style=0,bars=4,octave=0,variation=1;
    float density=.65f,complexity=.5f,swing=.12f,human=.23f,dynamics=.65f,passing=.4f;
};
inline std::vector<std::string> chordNames(){
    const char* names[]={"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
    const char* suffix[]={"","m","7","m7","maj7","dim","sus4"};
    std::vector<std::string> out{"--"};
    for(auto q:suffix)for(auto n:names)out.push_back(std::string(n)+q);
    return out;
}
inline uint32_t rand32(uint32_t& s){ s^=s<<13;s^=s>>17;s^=s<<5;return s; }
inline float rand01(uint32_t& s){return float(rand32(s)>>8)*(1.f/16777216.f);}
inline int root(int code){return (code-1)%12;}
inline int rootNote(int code,int octave){return 28+(root(code)+8)%12+12*octave;}
inline Pattern generate(const Config& c) {
    Pattern p;int bars=std::clamp(c.bars,1,16);p.ticks=bars*BAR;
    int style=std::clamp(c.style,0,6),section=std::clamp(c.section,0,4);
    int keys[8],nk=0;for(int x:c.chords)if(x>=1&&x<=84)keys[nk++]=x;
    if(!nk)return p;
    // 16th-note grids, separate variants per idiom; every phrase is algorithmic and original.
    constexpr uint16_t masks[7][3]={
      {0x1111,0x5555,0xD5D5}, // Rock: eighth backbone
      {0x4909,0xA549,0xDB6D}, // Funk: syncopation
      {0x1111,0x1515,0x5555}, // Blues: walking/shuffle
      {0x1101,0x4545,0x5555}, // Pop
      {0x1111,0x7777,0xFFFF}, // Metal
      {0x0405,0x4505,0x4545}, // Reggae
      {0x1111,0x1511,0x5555}  // Jazz: quarter walking
    };
    constexpr int third[]={4,3,4,3,4,3,5};
    constexpr int fifth[]={7,7,7,7,7,6,7};
    constexpr int seventh[]={12,12,10,10,11,9,12};
    uint32_t rng=0x9E3779B9u*uint32_t(c.variation+1)^uint32_t(style*97+section*353+17);
    float density=std::clamp(c.density+std::array<float,5>{-.17f,0,.17f,-.05f,-.22f}[section],0.f,1.f);
    int tier=density<.34f?0:density<.72f?1:2;
    for(int b=0;b<bars;++b) {
        int chord=keys[b%nk],next=keys[(b+1)%nk],r=rootNote(chord,std::clamp(c.octave,0,2)),nr=rootNote(next,std::clamp(c.octave,0,2));
        int q=(chord-1)/12;auto mask=masks[style][tier];
        // Recurrent one/two-bar rhythmic motifs, with idiomatic final-bar fills.
        if(tier>0 && b%2==1){
            if(style==1)mask=uint16_t(mask ^ 0x1020u);
            if(style==5)mask=uint16_t(mask ^ 0x2020u);
            if(style==0&&section==2)mask=uint16_t(mask | 0x4000u);
            if(style==4&&b%4==3)mask=uint16_t(mask | 0xC000u);
        }
        // Last bar of outro lands on root; chorus deliberately more forceful.
        if(section==4&&b==bars-1)mask=1;
        mask|=1; // chord change always anchored
        int slots[16],count=0;
        for(int s=0;s<16;++s){
            bool hit=mask&(1u<<s);
            if(!hit && s%4 && rand01(rng)<c.complexity*density*.19f && !(section==4&&b==bars-1))hit=true;
            if(hit)slots[count++]=s;
        }
        for(int i=0;i<count && p.count<MAX_NOTES;++i){
            int s=slots[i],n=r,art=-1;float roll=rand01(rng);
            if(s!=0){
                float excursion=c.complexity*(style==6?.90f:style==4?.30f:.65f);
                if(roll<excursion*.32f)n=r+third[q];
                else if(roll<excursion*.73f)n=r+fifth[q];
                else if(roll<excursion)n=r+seventh[q];
                // approach next chord at phrase boundary, never on a downbeat.
                if(i==count-1&&s>=11&&rand01(rng)<c.passing)
                    n=nr+(rand01(rng)<.5f?-1:1);
                else if(style==6&&s%4==0&&s!=0)n=r+std::array<int,4>{0,third[q],fifth[q],seventh[q]}[s/4];
            }
            while(n>64)n-=12;while(n<28)n+=12;
            int tick=b*BAR+s*120;
            if(s%2)tick+=int(std::clamp(c.swing,0.f,1.f)*70);
            if(s!=0)tick+=int((rand01(rng)*2-1)*std::clamp(c.human,0.f,1.f)*19);
            int nextTick=b*BAR+(i+1<count?slots[i+1]*120:BAR);
            // MIDI notes never overlap; allow swing/jitter without crossing next unswung grid.
            int available=std::max(12,nextTick-tick-22);
            float gate=std::array<float,7>{.83f,.57f,.86f,.86f,.65f,.82f,.92f}[style];
            if(section==4&&b==bars-1)gate=.94f;
            // Short, weak muted notes instead of uniform robotic attacks.
            if(s%4!=0 && (style==1||style==4||style==0) && rand01(rng)<.12f+.17f*c.complexity){
                art=4;gate=.27f;n=r;
            }
            int length=std::max(12,int(available*gate));
            int vel=std::clamp(int(91 + (s==0?13:s%4==0?4:-6)*c.dynamics+
              (rand01(rng)*2-1)*c.dynamics*23 + (section==2?7:section==0?-8:0)),28,127);
            if(art==4)vel=std::min(vel,57);
            p.notes[p.count++]={tick,length,n,vel,art,b*16+s};
        }
    }
    return p;
}
inline std::vector<uint8_t> midi(const Pattern& p,double bpm) {
    std::vector<uint8_t> track, out;
    auto vlq=[&](uint32_t x){uint8_t buf[5];int n=0;buf[n++]=x&127;while((x>>=7))buf[n++]=(x&127)|128;while(n)track.push_back(buf[--n]);};
    int tempo=int(60000000/std::clamp(bpm,30.,300.));
    track.insert(track.end(),{0,0xff,0x51,3,uint8_t(tempo>>16),uint8_t(tempo>>8),uint8_t(tempo),0,0xff,0x58,4,4,2,24,8});
    int prev=0;
    for(int i=0;i<p.count;++i){const auto& n=p.notes[i];vlq(n.tick-prev);track.insert(track.end(),{0x90,uint8_t(n.note),uint8_t(n.vel)});vlq(n.length);track.insert(track.end(),{0x80,uint8_t(n.note),0});prev=n.tick+n.length;}
    vlq(std::max(0,p.ticks-prev));track.insert(track.end(),{0xff,0x2f,0});
    out={'M','T','h','d',0,0,0,6,0,0,0,1,1,224,'M','T','r','k'};
    uint32_t sz=track.size();for(int k=3;k>=0;--k)out.push_back(uint8_t(sz>>(8*k)));out.insert(out.end(),track.begin(),track.end());return out;
}
}
