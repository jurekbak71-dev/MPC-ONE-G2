#include "../plugin/Drumlog.cpp"
#include <cassert>
#include <iostream>
int main(){
 Drumlog a,b;a.prepare(44100,256);b.prepare(44100,256);
 mpc::ProcessContext c;c.numFrames=256;c.transport.valid=true;c.transport.playing=true;
 float left[256]={},right[256]={};float* out[]={left,right};c.outputs=out;c.numOutputs=2;
 assert(a.numParams()==696);
 a.process(c);a.set(1,1);a.set(72,1);a.set(24,12);a.process(c);a.set(72,0);
 std::vector<uint8_t> expected;a.saveExtraState(expected);assert(expected.at(1)==255);
 a.setNormalised(72,.37f);a.setNormalised(75,.2f);
 auto chunk=a.internalSaveState();
 assert(b.internalLoadState(chunk.data(),chunk.size()));b.reset();
 assert(b.internalSaveState()==chunk);
 std::vector<uint8_t> got;b.saveExtraState(got);assert(got==expected);
 b.set(75,1);b.process(c);got.clear();b.saveExtraState(got);assert(got[1]==0);
 for(int n:{44,45}){
  b.reset();b.set(1,0);mpc::MidiEvent m;m.data[0]=0x90;m.data[1]=n;m.data[2]=127;m.size=3;
  c.midi=&m;c.numMidiEvents=1;b.process(c);
  double energy=0;for(auto f:left)energy+=f*f;assert(energy>.01);
 }
 Drumlog editor;editor.prepare(44100,256);
 mpc::MidiEvent hit;hit.data[0]=0x90;hit.data[2]=110;hit.size=3;
 c.midi=&hit;c.numMidiEvents=1;
 for(int t=0;t<11;t++){
  hit.data[1]=36+t;editor.process(c);assert(editor.getInt(73)==t);
  editor.set(268+2*t,1);editor.reset();editor.process(c);
  for(float f:left)assert(f==0);
  editor.set(268+2*t,0);
 }
 hit.data[1]=36;editor.set(267,0);editor.process(c);assert(editor.getInt(73)==10);
 editor.set(267,1);editor.set(72,1);editor.process(c);assert(editor.getInt(73)==10);
 editor.set(72,0);editor.set(271,1);editor.reset();editor.process(c);
 for(float f:left)assert(f==0);
 editor.set(271,0);editor.reset();editor.process(c);assert(left[1]!=0);
 hit.data[0]=0x9f;editor.reset();editor.set(290,1);editor.process(c);assert(editor.getBool(268));
 for(float f:left)assert(f==0);
 editor.set(290,2);hit.data[1]=37;editor.process(c);assert(editor.getBool(271));
 editor.set(290,3);editor.process(c);assert(editor.getInt(73)==1);
 c.midi=nullptr;c.numMidiEvents=0;
 editor.set(306,5);editor.set(312,.5);editor.process(c);
 std::cout.precision(9);std::cout<<"Snare tune "<<editor.get(26)<<" semitones\n";
 assert(std::abs(editor.get(26)-5.f)<1e-5f&&editor.get(24)==0&&editor.get(350)==.5f&&editor.get(344)==0);
 editor.set(292,3);editor.set(290,4);editor.process(c);
 c.midi=&hit;c.numMidiEvents=1;hit.data[1]=51;editor.process(c);
 assert(editor.getBool(343)&&editor.getInt(294)==64);
 c.midi=nullptr;c.numMidiEvents=0;editor.set(291,16);editor.set(318,1);editor.process(c);
 editor.set(321,1);editor.process(c);assert(!editor.getBool(343));
 editor.set(321,1);editor.process(c);assert(!editor.getBool(343));
 editor.set(630,1);editor.process(c);assert(editor.getBool(343));
 editor.set(323,1);editor.process(c);editor.set(321,1);editor.process(c);assert(!editor.getBool(343));
 editor.set(73,2);editor.process(c);editor.set(324,1);editor.process(c);assert(editor.getBool(343));
 editor.set(73,1);editor.process(c);assert(!editor.getBool(343));
 auto bank=editor.internalSaveState();assert(b.internalLoadState(bank.data(),bank.size()));b.reset();b.process(c);
 assert(!b.getBool(343));b.set(319,1);b.process(c);assert(b.getBool(343)&&b.getInt(294)==64);
 b.set(290,5);c.midi=&hit;c.numMidiEvents=1;hit.data[1]=37;b.process(c);assert(!b.getBool(343));
 hit.data[1]=51;b.process(c);assert(b.getBool(343));
 Drumlog synth;synth.prepare(44100,256);synth.set(73,10);synth.set(267,0);
 c.numMidiEvents=0;synth.process(c);assert(synth.getInt(410)==1);
 hit.data[0]=0x90;
 auto sound=[&](){
  synth.reset();hit.data[1]=46;c.numMidiEvents=1;synth.process(c);c.numMidiEvents=0;
  return std::vector<float>(left,left+256);
 };
 auto compare=[&](int group,int index,float val){
  synth.set(410,group);synth.process(c);assert(synth.getInt(52)==std::min(group-1,2));
  auto before=sound();synth.set(index,val);auto after=sound();
  double delta=0;for(int i=0;i<256;i++)delta+=std::abs(after[i]-before[i]);assert(delta>.0001);
 };
 compare(1,54,.9f);compare(2,62,.85f);compare(3,64,.1f);compare(4,252,4);
 compare(5,256,.25f);compare(6,265,.8f);
 synth.set(73,0);synth.process(c);assert(synth.getInt(410)==0);
 synth.set(411,2);synth.set(415,3);synth.set(414,.25f);synth.process(c);
 synth.set(73,1);synth.process(c);assert(synth.getInt(411)==0&&synth.getInt(415)==0&&synth.get(414)==1);
 synth.set(73,0);synth.process(c);assert(synth.getInt(411)==2&&synth.getInt(415)==3&&synth.get(414)==.25f);
 synth.set(1,1);synth.process(c);assert(synth.getInt(527)==1);
 for(int i=0;i<22;i++)synth.process(c);
 assert(synth.getInt(527)==2);synth.set(1,0);synth.process(c);assert(!synth.getInt(527));
 hit.data[0]=0x9f;synth.set(530,1);synth.set(290,1);c.numMidiEvents=1;
 hit.data[1]=74;synth.process(c);assert(synth.getBool(270));
 synth.set(529,1);
 for(int j=0;j<16;j++){
  hit.data[1]=32-j;synth.process(c);
  if(!j){synth.process(c);assert(synth.getInt(534)==2);}
 }
 assert(!synth.getBool(529)&&synth.getInt(530)==2&&synth.getInt(551)==17);
 hit.data[1]=32;synth.process(c);assert(synth.getBool(268));
 c.numMidiEvents=0;c.transport.tempoValid=true;c.transport.bpm=90;
 synth.set(531,1);synth.set(532,9);synth.process(c);
 assert(synth.getBool(552)&&synth.getInt(553)==9);
 synth.set(73,1);synth.process(c);assert(!synth.getBool(531)&&synth.getInt(532)==5);
 auto preset=synth.internalSaveState();assert(b.internalLoadState(preset.data(),preset.size()));b.reset();b.process(c);
 b.set(73,0);b.process(c);assert(b.getBool(531)&&b.getInt(532)==9);
 c.numMidiEvents=1;b.process(c);assert(!b.getBool(268));
 assert(b.getInt(530)==2&&b.getInt(551)==17);
 // Touch selection and hardware pad selection must never change a note.
 editor.set(73,0);editor.set(292,0);editor.set(74,10);editor.process(c);
 bool note=editor.getBool(332);editor.set(584,1);editor.process(c);
 assert(editor.getInt(293)==5&&!editor.getBool(584)&&editor.getBool(332)==note);
 editor.set(574,.6f);editor.process(c);assert(!editor.getBool(584));
 editor.set(575,1);editor.set(574,.75f);editor.process(c);editor.set(575,0);assert(editor.getBool(584)&&editor.getBool(332)==note);
 editor.set(74,6);editor.process(c);assert(!editor.getBool(584));
 editor.set(575,1);editor.set(574,.1f);editor.process(c);editor.set(575,0);editor.set(579,1);editor.process(c);
 assert(editor.getInt(74)==10&&std::abs(editor.get(574)-.75f)<.003f);
 editor.set(575,1);hit.data[1]=43;c.numMidiEvents=1;bool old=editor.getBool(335);
 editor.process(c);c.numMidiEvents=0;assert(editor.getInt(293)==8&&editor.getBool(335)==old);
 editor.set(576,1);editor.process(c);assert(editor.getBool(587));
 auto motionBank=editor.internalSaveState();assert(b.internalLoadState(motionBank.data(),motionBank.size()));
 b.reset();b.process(c);assert(b.getBool(587)&&b.getBool(584));
 editor.set(577,1);editor.process(c);assert(!editor.getBool(587)&&editor.getBool(584));
 editor.set(578,1);editor.process(c);assert(!editor.getBool(584)&&editor.getBool(332)==note);
 // Live grid, discrete selectors, per-part context and active lanes.
 editor.set(575,0);editor.set(290,0);editor.set(73,0);editor.process(c);
 editor.set(596,5);editor.process(c);assert(editor.getInt(74)==14);
 editor.set(601,4);editor.process(c);assert(editor.getInt(74)==18);
 editor.set(622,1);editor.process(c);assert(editor.getInt(74)==19&&!editor.getBool(622));
 editor.set(576,1);editor.process(c);
 editor.set(596,10);editor.process(c);assert(editor.getInt(74)==19);
 editor.set(73,10);editor.process(c);editor.set(596,7);editor.process(c);assert(editor.getInt(74)==23);
 editor.set(73,0);editor.process(c);assert(editor.getInt(596)==10&&editor.getInt(74)==19);
 editor.set(607,1);editor.process(c);
 auto ctrl=[&](int pad){hit.data[1]=35+pad;c.numMidiEvents=1;editor.process(c);c.numMidiEvents=0;};
 assert(editor.getBool(528));
 bool mute=editor.getBool(308);hit.data[0]=0x90;ctrl(15);assert(editor.getBool(308)==mute);hit.data[0]=0x9f;ctrl(15);assert(editor.getBool(308)!=mute);
 bool solo=editor.getBool(309);ctrl(16);assert(editor.getBool(309)!=solo&&editor.getBool(607));
 bool pat=editor.getBool(1);ctrl(11);assert(editor.getBool(1)!=pat);
 bool follow=editor.getBool(267);ctrl(12);assert(editor.getBool(267)!=follow);
 bool trip=editor.getBool(296);ctrl(7);assert(editor.getBool(296)!=trip);
 bool poly=editor.getBool(297);ctrl(8);assert(editor.getBool(297)!=poly);
 int mode=editor.getInt(290);ctrl(3);assert(editor.getInt(290)==(mode+1)%6);
 int bankCtrl=editor.getInt(292);ctrl(4);assert(editor.getInt(292)==(bankCtrl+1)%4);
 std::string label;
 for(int k=0;k<6;k++)editor.formatValue(648+k,1,label);
 editor.process(c);assert(editor.getBool(607)); // Ignore bulk display polling.
 for(int k=0;k<6;k++){editor.formatValue(648+k,1,label);editor.process(c);assert(editor.getBool(607+k));}
 ctrl(11);assert(editor.getBool(575)&&editor.getBool(612));
 ctrl(12);assert(editor.getBool(72)&&!editor.getBool(575));ctrl(12);
 editor.set(612,0);editor.process(c);
 editor.set(73,0);editor.process(c);
 editor.set(641,3);editor.set(643,81);editor.set(645,70);editor.set(291,9);editor.set(318,1);editor.process(c);
 editor.set(73,1);editor.process(c);assert(editor.getInt(641)==0);
 editor.set(73,0);editor.process(c);assert(editor.getInt(641)==3&&editor.getInt(643)==81);
 editor.set(641,2);editor.process(c);editor.set(319,1);editor.process(c);assert(editor.getInt(641)==3&&editor.getInt(645)==70);
 auto state=editor.internalSaveState();assert(b.internalLoadState(state.data(),state.size()));b.reset();b.process(c);
 assert(b.getInt(641)==3&&b.getInt(643)==81&&b.getInt(645)==70);
 std::cout<<"Right CTRL columns, six tab probes, Groove per part and project restore passed\n";
 assert(!editor.param(73).automatable&&!editor.param(527).automatable&&!editor.param(574).automatable&&editor.param(24).automatable);
 Drumlog live;live.prepare(44100,256);live.process(c);
 auto fire=[&](int i){live.set(i,1);live.process(c);};
 live.set(290,4);live.set(624,2);hit.data[1]=36+32+7;c.numMidiEvents=1;
 live.process(c);c.numMidiEvents=0;
 assert(live.getInt(292)==2&&live.getInt(293)==8&&live.getBool(335));
 fire(575);live.set(306,6);live.process(c);live.process(c);
 assert(live.getBool(587)&&live.getBool(335)&&std::abs(live.get(306))<.001f);
 fire(631);assert(!live.getBool(587)&&live.getBool(335));fire(630);assert(live.getBool(587));
 fire(625);live.set(292,3);live.process(c);fire(626);
 assert(live.getBool(587)&&live.getBool(335)&&live.getInt(294)==64);
 fire(628);fire(629);assert(!live.getBool(587)&&live.getBool(335));
 live.set(628,0);fire(629);assert(!live.getBool(335));fire(630);assert(live.getBool(335));
 live.set(575,0);live.set(292,0);live.process(c);
 live.set(624,3);fire(607);
 for(int j=0;j<4;j++){
  hit.data[1]=j<2?48+j:42+j;c.numMidiEvents=1;live.process(c);assert(live.getInt(292)==j&&live.getBool(607));
 }
 c.numMidiEvents=0;live.set(607,0);live.set(292,0);live.process(c);
 fire(627);assert(live.getInt(294)==64);
 live.set(73,1);live.process(c);assert(live.getInt(294)==32);
 fire(1);fire(72);live.set(306,-6);live.set(307,60);live.process(c);
 assert(live.getBool(580));live.set(74,0);live.process(c);assert(live.getBool(580));
 live.set(74,2);live.process(c);assert(!live.getBool(580));
 live.set(74,0);for(int j=0;j<28;j++)live.process(c);
 assert(live.getBool(580)&&!live.getBool(581));
 std::cout<<"A-D, step and multi-lane recording, clear undo and duplication passed\n";
 std::cout<<"Live pad control, motion groups and active lanes passed\n";
 std::cout<<"Motion state restore, clear and SP1/SP2 MIDI output passed\n";
}
