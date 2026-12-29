#pragma once
#include "PadLights.hpp"
#ifdef __linux__
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sound/asequencer.h>
#include <pthread.h>
#include <cstring>
#include <cerrno>
#endif
namespace jerzy {
// An explicitly configured destination only. No raw MIDI claim, discovery or service changes.
void PadLights::start(const std::string& folder){
#ifdef __linux__
 if(enabled)return;
 FILE* input=std::fopen((folder+"/PadRGB.txt").c_str(),"r");if(!input)return;
 int read=std::fscanf(input,"AKAI_RGB %3u:%3u %2x",&client,&port,&product);
 std::fclose(input);
 if(read!=3||client<16||client>=253||port>=253||!product||product>=127)return;
 enabled=pthread_create(&threadId,nullptr,[](void* obj)->void*{
  auto& p=*static_cast<PadLights*>(obj);
  int fd=open("/dev/snd/seq",O_RDWR|O_NONBLOCK|O_CLOEXEC);
  if(fd<0){std::perror("Pad RGB");return nullptr;}
  snd_seq_port_info info{};
  std::snprintf(info.name,sizeof info.name,"Drumlog RGB");
  info.capability=SNDRV_SEQ_PORT_CAP_READ;info.type=SNDRV_SEQ_PORT_TYPE_APPLICATION;
  if(ioctl(fd,SNDRV_SEQ_IOCTL_CREATE_PORT,&info)<0){std::perror("RGB port");close(fd);return nullptr;}
  snd_seq_event event{};
  event.source.port=info.addr.port;event.dest.client=p.client;event.dest.port=p.port;
  event.type=SNDRV_SEQ_EVENT_SYSEX;event.flags=SNDRV_SEQ_EVENT_LENGTH_VARIABLE;
  event.queue=SNDRV_SEQ_QUEUE_DIRECT;event.data.ext.len=12;
  Frame sent{};sent.fill(~0u);
  unsigned char packet[sizeof(event)+12];std::memcpy(packet,&event,sizeof event);
  while(true){
   bool exiting=p.closing.load();
   for(int i=0;i<16;i++){
    unsigned rgb=exiting?0:p.pending[i].load(std::memory_order_relaxed);
    if(sent[i]==rgb)continue;
    auto msg=message(p.product,i,rgb);
    std::memcpy(packet+sizeof event,msg.data(),msg.size());
    if(write(fd,packet,sizeof packet)==ssize_t(sizeof packet))sent[i]=rgb;
    else if(errno!=EAGAIN&&errno!=EINTR){std::perror("RGB destination");close(fd);return nullptr;}
   }
   if(exiting)break;
   usleep(10000);
  }
  close(fd);return nullptr;
 },this)==0;
#else
 (void)folder;
#endif
}
PadLights::~PadLights(){
#ifdef __linux__
 if(enabled){closing=true;pthread_join(threadId,nullptr);}
#endif
}
}
