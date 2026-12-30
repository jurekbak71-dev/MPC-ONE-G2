#pragma once
#include <alsa/asoundlib.h>
#include <cstdlib>
#include <cstdio>
#include "Panel.hpp"
class MidiIn {
 snd_seq_t* seq=nullptr;
public:
 MidiIn(){
  if(snd_seq_open(&seq,"default",SND_SEQ_OPEN_INPUT,SND_SEQ_NONBLOCK)<0){seq=nullptr;return;}
  snd_seq_set_client_name(seq,"Jerzy Drumlog");
  int port=snd_seq_create_simple_port(seq,"Drumlog In",SND_SEQ_PORT_CAP_WRITE|SND_SEQ_PORT_CAP_SUBS_WRITE,
                                      SND_SEQ_PORT_TYPE_APPLICATION|SND_SEQ_PORT_TYPE_MIDI_GENERIC);
  if(port<0){snd_seq_close(seq);seq=nullptr;return;}
  const char* source=std::getenv("DRUMLOG_MIDI_SOURCE");
  if(source&&*source){
   snd_seq_addr_t addr{};
   if(snd_seq_parse_address(seq,&addr,source)<0||snd_seq_connect_from(seq,port,addr.client,addr.port)<0)
    std::fprintf(stderr,"Cannot connect MIDI source %s\n",source);
  }
 }
 ~MidiIn(){if(seq)snd_seq_close(seq);}
 MidiIn(const MidiIn&)=delete;
 MidiIn& operator=(const MidiIn&)=delete;
 template<class Receiver> bool poll(Receiver& p){
  if(!seq)return false;
  bool received=false;
  for(int n=0;n<64;++n){
   snd_seq_event_t* ev=nullptr;
   if(snd_seq_event_input(seq,&ev)<0||!ev)break;
   if(ev->type==SND_SEQ_EVENT_NOTEON)received=true;
   if(ev->type==SND_SEQ_EVENT_NOTEON||ev->type==SND_SEQ_EVENT_NOTEOFF)
    p.midi(ev->data.note.note,ev->type==SND_SEQ_EVENT_NOTEON?ev->data.note.velocity:0);
   if(ev->type==SND_SEQ_EVENT_CONTROLLER&&(ev->data.control.param==120||ev->data.control.param==123))
    p.e.multi.reset();
   snd_seq_free_event(ev);
  }
  return received;
 }
};
