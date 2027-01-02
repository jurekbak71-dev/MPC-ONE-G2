 int confirm=-1;
 bool saveSong(){
  const auto& data=instrument.internalSaveState();
  std::ofstream out("User.jds.tmp",std::ios::binary);
  out.write(reinterpret_cast<const char*>(&bpm),sizeof bpm);
  out.write(reinterpret_cast<const char*>(data.data()),data.size());out.close();
  return out&&std::rename("User.jds.tmp","User.jds")==0;
 }
 void songFile(int n){
  if(playing){status="STOP FIRST";return;}
  if(confirm!=n){confirm=n;status="TAP AGAIN";return;}
  confirm=-1;
  if(n==5){status=saveSong()?"SAVED":"DISK ERROR";return;}
  std::string file=n==6?"Acoustic.jds":n<4?"Rock"+std::to_string(n+1)+".jds":"User.jds";
  std::ifstream in(file,std::ios::binary|std::ios::ate);
  auto bytes=in.tellg();
  if(bytes<16||bytes>2000000){status="NO SONG";return;}
  in.seekg(0);float tempo=0;
  in.read(reinterpret_cast<char*>(&tempo),sizeof tempo);
  std::vector<uint8_t> v(size_t(bytes)-sizeof tempo);
  if(!in.read(reinterpret_cast<char*>(v.data()),v.size())||!(tempo>=20&&tempo<=300)||
     !instrument.internalLoadState(v.data(),v.size())){status="BAD SONG";return;}
  instrument.reset();instrument.set(1,0);bpm=tempo;status="LOADED";
 }
