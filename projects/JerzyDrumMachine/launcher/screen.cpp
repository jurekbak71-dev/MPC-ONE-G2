#include "../core/PadLights.hpp"
#include "MidiIn.hpp"
#include "Surface.hpp"
#include <SDL2/SDL.h>
#include <alsa/asoundlib.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <cstdlib>
// 3x5 glyphs, one octal digit per row. No external fonts on the MPC.
static void label(SDL_Renderer* r,int x,int y,const char* str,int scale=4){
 constexpr char chars[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+-";
 constexpr unsigned bits[]={025755,065656,034443,065556,074647,074644,034553,055755,072227,011152,055655,044447,057755,057775,025552,065644,025573,065655,034216,072222,055557,055552,055775,055255,055222,071247,
  075557,026227,061247,061216,055711,074616,034752,071222,025252,025716,002720,000700};
 static_assert(sizeof(bits)/sizeof(*bits)==sizeof(chars)-1);
 SDL_SetRenderDrawColor(r,255,255,255,255);
 for(;*str;++str,x+=4*scale){
  auto g=std::strchr(chars,*str);
  if(!g)continue;
  for(int j=0;j<15;++j)if(bits[g-chars]&(1u<<(14-j))){
   SDL_Rect px{x+(j%3)*scale,y+(j/3)*scale,scale,scale};
   SDL_RenderFillRect(r,&px);
  }
 }
}
int main(int argc,char** argv){
 if(argc!=2){std::fprintf(stderr,"Usage: drumlog-screen ALSA_DEVICE\n");return 2;}
 if(SDL_Init(SDL_INIT_VIDEO)<0){std::fprintf(stderr,"Video: %s\n",SDL_GetError());return 1;}
 std::fprintf(stderr,"SDL driver: %s\n",SDL_GetCurrentVideoDriver());
 SDL_Window* w=SDL_CreateWindow("Jerzy Drumlog Launcher v0.9.0",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,800,SDL_WINDOW_FULLSCREEN_DESKTOP);
 SDL_Renderer* r=w?SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE):nullptr;
 if(!r){std::fprintf(stderr,"Window/renderer: %s\n",SDL_GetError());SDL_Quit();return 1;}
 SDL_RenderSetLogicalSize(r,1280,800);
 snd_pcm_t* pcm=nullptr;
 int rc=snd_pcm_open(&pcm,argv[1],SND_PCM_STREAM_PLAYBACK,SND_PCM_NONBLOCK);
 if(rc>=0)rc=snd_pcm_nonblock(pcm,0);
 if(rc>=0)rc=snd_pcm_set_params(pcm,SND_PCM_FORMAT_FLOAT_LE,SND_PCM_ACCESS_RW_INTERLEAVED,2,44100,1,40000);
 bool s16=false;
 if(rc<0&&pcm){
  rc=snd_pcm_set_params(pcm,SND_PCM_FORMAT_S16_LE,SND_PCM_ACCESS_RW_INTERLEAVED,2,44100,1,40000);
  s16=rc>=0;
 }
 if(rc<0){
  std::fprintf(stderr,"ALSA %s: %s. Editor only.\n",argv[1],snd_strerror(rc));
  if(pcm)snd_pcm_close(pcm);
  pcm=nullptr;rc=0;
 }
 Surface panel;
 if(!panel.loaded){std::fprintf(stderr,"Missing or incomplete Surface.bin\n");return 7;}
 auto& app=panel.instrument;auto& e=panel.e;
 if(!pcm)panel.status="NO AUDIO";
 bool run=true;bool& play=panel.playing;
 unsigned bank=0,part=0;
 const char* names[]={"KICK","SNARE","LO TOM","HI TOM","CL HAT","OP HAT","RIM","CLAP",e.ready(0)?"SP1":"EMPTY1",e.ready(1)?"SP2":"EMPTY2","MULTI"};
 std::fprintf(stderr,"Editor ready. Audio %s\n",pcm?(s16?"S16":"float"):"disabled");
 SDL_Texture* texture=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGB888,SDL_TEXTUREACCESS_STREAMING,1280,800);
 if(!texture){std::fprintf(stderr,"Texture: %s\n",SDL_GetError());if(pcm)snd_pcm_close(pcm);SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();return 1;}
 bool dirty=true;
 const bool smoke=std::getenv("DRUMLOG_SMOKE")!=nullptr;
 std::array<float,256*2> b{};
 auto click=[&](int x,int y){
  dirty=true;
  if(x<0||y<0||x>=1280)return;
  if(!panel.grid){panel.down(x,y,run);return;}
  if(y<90){
   if(x<160){play=!play;app.set(1,play);}
   else if(x<400)app.set(292,(x-160)/60);
   else if(x>=1120)panel.grid=false;
   else if(x<720)app.set(306,x<470?std::max(-12.f,app.get(306)-1):x<650?0:std::min(12.f,app.get(306)+1));
   else app.set(307,x<790?std::max(25.f,app.get(307)-5):x<1050?100:std::min(400.f,app.get(307)+5));
   return;
  }
  if(y>=120&&y<780){
   unsigned t=unsigned(y-120)/60;
   if(x<144){
    app.set(73,t);
    return;
   }
   unsigned s=bank*16+unsigned(x-144)/70;
   if(s<bank*16+16){auto& tr=e.sequencer.track[t];tr.pattern[s].on=!tr.pattern[s].on;tr.length=std::max(tr.length,s+1);app.writeHits();app.snapshot();app.edit(true);}
  }
 };
 if(smoke){
  if(!pcm)return 6;
  panel.render(b.data());
  for(int j=0;j<6;j++){click(j*142+35,20);panel.render(b.data());panel.draw();}
  click(40,20);click(30,490);panel.render(b.data());
  click(40,240);panel.move(155);panel.render(b.data());
  if(e.channel[0].tune<=0)return 4;
  click(1050,40);if(!panel.grid)return 5;
  click(350,45);panel.render(b.data());bank=app.getInt(292);
  click(1230,140);if(!e.sequencer.track[0].pattern[63].on)return 3;
  click(1150,40);if(panel.grid)return 5;
 }
 MidiIn midi;
 int previousStep=-1;
 Uint32 refresh=0;
 while(run){
  bank=app.getInt(292);part=app.getInt(73);
  if(panel.dirty){dirty=true;panel.dirty=false;}
  int step=play?e.playhead[part]:-1;
  if(step!=previousStep){dirty=true;previousStep=step;}
  if(midi.poll(panel))dirty=true;
  if(((panel.page==6&&play)||app.armed>=0||(panel.page==5&&e.motion.record&&play))&&Sint32(SDL_GetTicks()-refresh)>=0){
   dirty=true;refresh=SDL_GetTicks()+80;
  }
  SDL_Event ev;
  while(SDL_PollEvent(&ev)){
   if(ev.type==SDL_WINDOWEVENT)dirty=true;
   if(ev.type==SDL_QUIT||(ev.type==SDL_KEYDOWN&&ev.key.keysym.sym==SDLK_ESCAPE))run=false;
   if(ev.type==SDL_MOUSEMOTION&&!panel.grid&&panel.drag>=0){
    panel.move(ev.motion.y);dirty=true;
   }
   if(ev.type==SDL_MOUSEBUTTONUP&&panel.drag>=0){
    panel.release();dirty=true;
   }
   if(ev.type==SDL_MOUSEBUTTONDOWN&&ev.button.button==SDL_BUTTON_LEFT)click(ev.button.x,ev.button.y);
  }
  panel.render(b.data());
  bank=app.getInt(292);part=app.getInt(73);
  if(dirty){
  dirty=false;
  SDL_SetRenderDrawColor(r,18,22,28,255);SDL_RenderClear(r);
  if(!panel.grid){
   panel.draw();
   if(SDL_UpdateTexture(texture,nullptr,panel.pixels.data(),1280*sizeof(uint32_t))<0||
      SDL_RenderCopy(r,texture,nullptr,nullptr)<0){rc=-1;break;}
  }else{
  auto box=[&](int x,int y,int width,int height,int red,int green,int blue){SDL_Rect a{x,y,width,height};SDL_SetRenderDrawColor(r,red,green,blue,255);SDL_RenderFillRect(r,&a);};
  box(6,10,148,72,play?145:20,play?50:115,70);
  label(r,34,32,play?"STOP":"PLAY",6);
  char buf[32];
  for(unsigned i=0;i<4;++i){
   int x=160+int(i)*60;
   box(x,10,55,72,i==bank?180:45,i==bank?95:55,45);
   buf[0]=char('A'+i);buf[1]=0;label(r,x+18,31,buf,6);
  }
  for(int x:{400,650,720,1050}){
   box(x,10,66,72,48,74,94);label(r,x+22,29,x==400||x==720?"-":"+",7);
  }
  std::snprintf(buf,sizeof buf,"TUNE %+d",int(e.channel[part].tune));
  label(r,486,36,buf);
  std::snprintf(buf,sizeof buf,"DECAY %d PC",int(e.channel[part].decayPercent));
  label(r,820,36,buf);
  box(1120,10,154,72,150,45,45);label(r,1134,32,"PANEL",6);
  for(unsigned t=0;t<11;++t){
   int y=120+int(t)*60;
   box(6,y,132,54,t==part?155:40,t==part?85:55,55);
   label(r,16,y+17,names[t]);
   for(unsigned step=0;step<16;++step){
    int x=144+int(step)*70;
    if(t==0){std::snprintf(buf,sizeof buf,"%02u",bank*16+step+1);label(r,x+18,92,buf);}
    bool on=e.sequencer.track[t].pattern[bank*16+step].on;
    box(x,y,64,54,on?220:step%4?45:65,on?145:55,on?45:65);
    if(play&&e.playhead[t]==int(bank*16+step))box(x,y,64,7,57,255,139);
   }
  }
  }
  SDL_RenderPresent(r);
  }
  if(smoke)run=false;
  if(!pcm){SDL_Delay(6);continue;}
  std::array<int16_t,512> ib{};
  if(s16)for(size_t i=0;i<b.size();i++)ib[i]=int16_t(32767*std::clamp(b[i],-1.f,1.f));
  unsigned pos=0;
  while(pos<256){auto n=snd_pcm_writei(pcm,s16?static_cast<void*>(ib.data()+2*pos):static_cast<void*>(b.data()+2*pos),256-pos);if(n<0){if(snd_pcm_recover(pcm,int(n),1)<0){rc=-1;run=false;break;}}else if(n==0){rc=-1;run=false;break;}else pos+=unsigned(n);}
 }
 e.stop();SDL_DestroyTexture(texture);if(pcm){snd_pcm_drop(pcm);snd_pcm_close(pcm);}SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();return rc<0?1:0;
}
