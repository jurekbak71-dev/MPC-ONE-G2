#pragma once
#include "Patterns.hpp"
#include <atomic>
#include <cstdio>
#include <memory>
#include <thread>
#include <chrono>
#include <cstring>
namespace jerzy {
// The disk worker owns the transfer buffer while job is Read or Write.
// Numbers are little-endian on all supported targets (x86, ARM32/64).
struct SongDisk {
 struct File {
  uint32_t magic=0x3142444a,tempo=120;
  float params[696]{};
  Patterns::Image slots[17]{};
  uint32_t checksum=0;
  uint32_t hash()const{
   uint32_t h=2166136261u;
   auto p=reinterpret_cast<const unsigned char*>(this);
   for(size_t j=0;j<offsetof(File,checksum);j++)h=(h^p[j])*16777619u;
   return h;
  }
  bool valid()const{
   if(magic!=0x3142444a||tempo<20||tempo>300||slots[16][0]!=1||hash()!=checksum)return false;
   for(float p:params)if(!(p>=0&&p<=1))return false;
   return true;
  }
  bool save(const std::string& path){
   checksum=hash();
   auto tmp=path+"."+std::to_string(reinterpret_cast<uintptr_t>(this))+".tmp";
   FILE* f=std::fopen(tmp.c_str(),"wb");if(!f)return false;
   bool good=std::fwrite(this,sizeof(File),1,f)==1;
   if(!std::fclose(f)&&good&&!std::rename(tmp.c_str(),path.c_str()))return true;
   std::remove(tmp.c_str());return false;
  }
 };
 enum {Idle,Read,Write,Loaded,Saved,Missing,Error};
 std::unique_ptr<File> data{new File};
 std::atomic<int> job{Idle};
 std::atomic<bool> closing{false};
 int slot=0;
 std::thread worker;
 static std::string name(int id){return std::string(1,char('A'+id/10))+(id%10==9?"10":"0"+std::to_string(id%10+1))+".jdb";}
 void start(const std::string& root){
  auto path=root+"/Songs/";
  FILE* probe=std::fopen((path+"A01.jdb").c_str(),"rb");if(!probe)return;
  std::fclose(probe);
  worker=std::thread([this,path]{
   while(!closing||job==Write){
    int op=job.load();
    if(op!=Read&&op!=Write){std::this_thread::sleep_for(std::chrono::milliseconds(20));continue;}
    auto file=path+name(slot);
    if(op==Write){job=slot>=30&&slot<40&&data->save(file)?Saved:Error;continue;}
    FILE* f=std::fopen(file.c_str(),"rb");
    if(!f){job=Missing;continue;}
    bool ok=std::fread(data.get(),sizeof(File),1,f)==1&&data->valid();
    std::fclose(f);job=ok?Loaded:Error;
   }
  });
 }
 ~SongDisk(){closing=true;if(worker.joinable())worker.join();}
};
}
