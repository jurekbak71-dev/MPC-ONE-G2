#include "../core/FactoryPattern.hpp"
#include <alsa/asoundlib.h>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <csignal>
static volatile std::sig_atomic_t running=1;
static void halt(int){running=0;}
int main(int argc,char** argv){
 if(argc!=3){std::fprintf(stderr,"Usage: drumlog-launcher ALSA_DEVICE SECONDS (0=until SIGINT)\n");return 2;}
 char* end=nullptr;long seconds=std::strtol(argv[2],&end,10);
 if(!end||*end||end==argv[2]||seconds<0||seconds>3600)return 2;
 snd_pcm_t* pcm=nullptr;int rc=snd_pcm_open(&pcm,argv[1],SND_PCM_STREAM_PLAYBACK,0);
 if(rc<0){std::fprintf(stderr,"%s\n",snd_strerror(rc));return 1;}
 constexpr unsigned rate=44100;
 rc=snd_pcm_set_params(pcm,SND_PCM_FORMAT_FLOAT_LE,SND_PCM_ACCESS_RW_INTERLEAVED,2,rate,1,40000);
 if(rc<0){std::fprintf(stderr,"%s\n",snd_strerror(rc));snd_pcm_close(pcm);return 1;}
 std::signal(SIGINT,halt);std::signal(SIGTERM,halt);
 jerzy::Engine e;e.prepare(rate);jerzy::factoryPattern(e);e.loadContent("Content");e.sequencer.start();
 std::array<float,256*2> buffer{};long total=0;
 while(running&&(!seconds||total<seconds*rate)){
  unsigned n=seconds?unsigned(std::min<long>(256,seconds*rate-total)):256;
  for(unsigned i=0;i<n;++i){auto f=e.process();buffer[2*i]=f.left;buffer[2*i+1]=f.right;}
  unsigned pos=0;
  while(pos<n&&running){
   auto wrote=snd_pcm_writei(pcm,buffer.data()+2*pos,n-pos);
   if(wrote<0){rc=snd_pcm_recover(pcm,int(wrote),1);if(rc<0){snd_pcm_close(pcm);return 1;}}
   else if(wrote==0){snd_pcm_close(pcm);return 1;}
   else pos+=unsigned(wrote);
  }
  total+=pos;
 }
 e.stop();snd_pcm_drop(pcm);snd_pcm_close(pcm);
 std::printf("Rendered %ld frames\n",total);return 0;
}
