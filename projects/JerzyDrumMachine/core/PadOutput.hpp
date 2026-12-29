#pragma once
#include "PadLights.hpp"
#ifdef __linux__
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sound/asound.h>
#include <sound/asequencer.h>
#include <pthread.h>
#include <cstring>
#include <cerrno>
#include <dirent.h>
#include <poll.h>
#endif
namespace jerzy {
#ifdef __linux__
namespace pad_io {
inline bool panel(const char* name){
 return std::strstr(name,"MPC One+ Pro")||std::strstr(name,"MPC One G2")||std::strstr(name,"MPC One Gen 2");
}
// Only borrow an already open output of the host. Never reconfigure it or close its descriptor.
inline bool match(int fd){
 snd_rawmidi_info x{};x.stream=SNDRV_RAWMIDI_STREAM_OUTPUT;
 return ioctl(fd,SNDRV_RAWMIDI_IOCTL_INFO,&x)==0&&x.stream==SNDRV_RAWMIDI_STREAM_OUTPUT
  &&x.subdevice==0&&panel(reinterpret_cast<const char*>(x.name))&&
  (fcntl(fd,F_GETFL)&O_ACCMODE)!=O_RDONLY;
}
inline int locate(){
 DIR* dir=opendir("/proc/self/fd");if(!dir)return -1;
 int result=-1;
 while(auto* entry=readdir(dir)){
  char path[128];auto n=readlinkat(dirfd(dir),entry->d_name,path,sizeof(path)-1);
  if(n<14)continue;
  path[n]=0;if(std::strncmp(path,"/dev/snd/midiC",14))continue;
  int fd=-1;if(std::sscanf(entry->d_name,"%d",&fd)==1&&match(fd)){result=fd;break;}
 }
 closedir(dir);return result;
}
struct Output {
 int seq=-1,raw=-1;
 snd_seq_event event{};
 void release(){if(seq>=0)close(seq);seq=raw=-1;}
 ~Output(){release();}
 bool connect(PadLights& p){
  release();
  if(!p.standalone&&!p.manual){raw=locate();if(raw>=0)return true;}
  seq=open("/dev/snd/seq",O_RDWR|O_NONBLOCK|O_CLOEXEC);
  if(seq<0)return false;
  snd_seq_port_info info{};
  std::snprintf(info.name,sizeof info.name,"Drumlog RGB");
  info.capability=SNDRV_SEQ_PORT_CAP_READ;info.type=SNDRV_SEQ_PORT_TYPE_APPLICATION;
  if(ioctl(seq,SNDRV_SEQ_IOCTL_CREATE_PORT,&info)<0){release();return false;}
  event.source.port=info.addr.port;
  event.type=SNDRV_SEQ_EVENT_SYSEX;event.flags=SNDRV_SEQ_EVENT_LENGTH_VARIABLE;
  event.queue=SNDRV_SEQ_QUEUE_DIRECT;event.data.ext.len=12;
  if(p.manual){event.dest.client=p.client;event.dest.port=p.port;return true;}
  snd_seq_client_info client{};client.client=-1;
  while(ioctl(seq,SNDRV_SEQ_IOCTL_QUERY_NEXT_CLIENT,&client)==0){
   if(!panel(client.name))continue;
   snd_seq_port_info dest{};dest.addr.client=client.client;dest.addr.port=255;
   while(ioctl(seq,SNDRV_SEQ_IOCTL_QUERY_NEXT_PORT,&dest)==0){
    if((dest.capability&SNDRV_SEQ_PORT_CAP_WRITE)&&std::strstr(dest.name,"Public")){
     event.dest=dest.addr;return true;
    }
   }
  }
  release();return false;
 }
 bool send(const std::array<unsigned char,12>& msg){
  if(raw>=0){
   int tmp=fcntl(raw,F_DUPFD_CLOEXEC,3);
   if(tmp<0)return false;
   pollfd ready{tmp,POLLOUT,0};
   bool ok=match(tmp)&&poll(&ready,1,0)>0&&(ready.revents&POLLOUT)&&write(tmp,msg.data(),12)==12;
   close(tmp);return ok;
  }
  unsigned char packet[sizeof(event)+12];
  std::memcpy(packet,&event,sizeof event);std::memcpy(packet+sizeof event,msg.data(),12);
  return write(seq,packet,sizeof packet)==ssize_t(sizeof packet);
 }
};
}
#endif
void PadLights::start(const std::string& folder,bool app){
#ifdef __linux__
 if(enabled)return;
 standalone=app;seen=clockMs()-2000;
 FILE* input=std::fopen((folder+"/PadRGB.txt").c_str(),"r");
 if(input){
  int count=std::fscanf(input,"AKAI_RGB %3u:%3u %2x",&client,&port,&product);
  std::fclose(input);
  if(count!=3||client<16||client>=253||port>=253||product>=127){state=Error;return;}
  manual=true;
 }
 enabled=pthread_create(&threadId,nullptr,[](void* obj)->void*{
  auto& p=*static_cast<PadLights*>(obj);
  pad_io::Output out;
  Frame sent{};unsigned last=0,hot=0,retry=0;
  bool active=false,held=false,wait=false;
  while(!p.closing){
   unsigned now=clockMs();
   if(!p.wanted||!p.visible(now)||owner.load()!=&p){
    if(active)out.release();
    active=wait=false;p.state=p.wanted?Waiting:Off;
    usleep(30000);continue;
   }
   if(!active){
    if(wait&&now-retry<1500){usleep(30000);continue;}
    p.state=Searching;retry=now;wait=true;
    if(!out.connect(p)){p.state=Missing;continue;}
    active=true;sent.fill(~0u);last=now;
   }
   if(p.touched.exchange(false)){hot=now;held=true;}
   if(now-hot>=400)held=false;
   if(p.held.load()&&now-hot<10000)held=true;
   if(now-last>=(held?30u:1000u)){sent.fill(~0u);last=now;}
   for(int i=0;i<16&&p.wanted&&owner.load()==&p;i++){
    unsigned rgb=p.pending[i].load(std::memory_order_relaxed);
    if(sent[i]==rgb)continue;
    if(!out.send(message(p.product,i,rgb))){
     out.release();p.state=Error;active=false;retry=now;break;
    }
    sent[i]=rgb;
   }
   if(active)p.state=out.raw>=0?Raw:Seq;
   usleep(10000);
  }
  return nullptr;
 },this)==0;
 if(!enabled)state=Error;
#else
 (void)folder;(void)app;state=Missing;
#endif
}
PadLights::~PadLights(){
#ifdef __linux__
 if(enabled){closing=true;pthread_join(threadId,nullptr);}
 auto* me=this;owner.compare_exchange_strong(me,nullptr);
#endif
}
}
