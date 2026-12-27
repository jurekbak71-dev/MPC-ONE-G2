#include "../core/FactoryPattern.hpp"
#include <SDL2/SDL.h>
#include <alsa/asoundlib.h>
#include <array>
#include <cstdio>
int main(int argc,char** argv){
 if(argc!=2){std::fprintf(stderr,"Usage: drumlog-screen ALSA_DEVICE\n");return 2;}
 if(SDL_Init(SDL_INIT_VIDEO)<0)return 1;
 SDL_Window* w=SDL_CreateWindow("Jerzy Drumlog Launcher v0.1.0",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,800,SDL_WINDOW_FULLSCREEN_DESKTOP);
 SDL_Renderer* r=w?SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE):nullptr;
 if(!r){SDL_Quit();return 1;}
 SDL_RenderSetLogicalSize(r,1280,800);
 snd_pcm_t* pcm=nullptr;
 int rc=snd_pcm_open(&pcm,argv[1],SND_PCM_STREAM_PLAYBACK,0);
 if(rc>=0)rc=snd_pcm_set_params(pcm,SND_PCM_FORMAT_FLOAT_LE,SND_PCM_ACCESS_RW_INTERLEAVED,2,44100,1,40000);
 if(rc<0){std::fprintf(stderr,"%s\n",snd_strerror(rc));if(pcm)snd_pcm_close(pcm);SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();return 1;}
 jerzy::Engine e;e.prepare(44100);jerzy::factoryPattern(e);
 bool run=true,play=false;unsigned bank=0;
 std::array<float,256*2> b{};
 auto click=[&](int x,int y){
  if(y<90){if(x<200){play=!play;if(play)e.sequencer.start();else e.stop();}else if(x<400)bank=(bank+1)%4;else if(x>1080)run=false;return;}
  if(x>=80&&x<1200&&y>=120&&y<780){
   unsigned t=unsigned(y-120)/60,s=bank*16+unsigned(x-80)/70;
   if(t<11&&s<64){auto& tr=e.sequencer.track[t];tr.pattern[s].on=!tr.pattern[s].on;tr.length=std::max(tr.length,s+1);}
  }
 };
 while(run){
  SDL_Event ev;
  while(SDL_PollEvent(&ev)){
   if(ev.type==SDL_QUIT||(ev.type==SDL_KEYDOWN&&ev.key.keysym.sym==SDLK_ESCAPE))run=false;
   if(ev.type==SDL_MOUSEBUTTONDOWN&&ev.button.button==SDL_BUTTON_LEFT)click(ev.button.x,ev.button.y);
  }
  SDL_SetRenderDrawColor(r,18,22,28,255);SDL_RenderClear(r);
  auto box=[&](int x,int y,int width,int height,int red,int green,int blue){SDL_Rect a{x,y,width,height};SDL_SetRenderDrawColor(r,red,green,blue,255);SDL_RenderFillRect(r,&a);};
  box(20,15,160,60,play?35:100,play?190:100,80);
  for(unsigned i=0;i<4;++i)box(210+int(i)*42,20,36,50,i==bank?220:70,140,50);
  box(1100,15,160,60,170,45,45);
  for(unsigned t=0;t<11;++t)for(unsigned s=0;s<16;++s){
   bool on=e.sequencer.track[t].pattern[bank*16+s].on;
   box(80+int(s)*70,120+int(t)*60,64,54,on?220:45,on?145:55,on?45:65);
  }
  SDL_RenderPresent(r);
  for(unsigned i=0;i<256;++i){auto f=e.process();b[2*i]=f.left;b[2*i+1]=f.right;}
  unsigned pos=0;
  while(pos<256){auto n=snd_pcm_writei(pcm,b.data()+2*pos,256-pos);if(n<0){if(snd_pcm_recover(pcm,int(n),1)<0){run=false;break;}}else if(n==0){run=false;break;}else pos+=unsigned(n);}
 }
 e.stop();snd_pcm_drop(pcm);snd_pcm_close(pcm);SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();return 0;
}
