#include "mpc_plugin.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "RiffEngine.h"
#include "StepGrid.h"
#include "ModalString.h"
#include <thread>
#include <atomic>
#include <chrono>
#include <ctime>

class JerzyBass final : public mpc::Plugin {
    enum P { Volume, Model, Art, Position, Pickup, Tone, Sustain, Release, Noise,
             Slide, Bend, Drive, Comp, Cab, Low, High, AmpOn, CompOn, CabOn, Legato, Morph, PeakL, PeakR, Ch1, Ch2, Ch3, Ch4, Ch5, Ch6, Ch7, Ch8, Section, Style, Bars, Density, Complexity, Swing, Human, Octave, Dynamics, Passing, Variation, RiffArt, LocalBpm, PlayMode, Loop, NewRiff, Export, ExportStatus, EditBar, EditStep, EditPitch, EditVel, EditGate, EditShift, EditArt, ClearBar, ResetBar, CopyBar, PasteBar, SongMode, Song1, Song2, Song3, Song4, Song5, Song6, Song7, Song8, Step1, Step2, Step3, Step4, Step5, Step6, Step7, Step8, Step9, Step10, Step11, Step12, Step13, Step14, Step15, Step16, PlayPos, Count };
    static constexpr int V=8;
    static constexpr float pi=3.14159265358979323846f;
    struct Sample { int art=0,root=0,layer=0,rr=0; float tune=0; std::vector<int16_t> pcm; };
    struct Voice {
        int note=-1,ch=0,age=0,art=0,string=-1,rr=0;
        bool held=false,pedal=false,generated=false;
        const Sample* sample=nullptr; const Sample* noise=nullptr; const Sample* releaseSample=nullptr;
        jb::ModalString resonator{};
        double pos=0,noisePos=0,releasePos=0;
        float pitch=0,base=0,env=1,amp=0,attack=0,step=0,lp=0,bright=0,noiseGain=0,damp=1,releaseGain=0,releaseRate=1,attackMs=.0005f,velocity=0;
    };
    std::vector<Sample> bank;
    std::array<Voice,V> voices{};
    std::array<std::array<uint8_t,128>,16> repeat{};
    std::array<float,16> bend{},lastPitch{};
    std::array<bool,16> sustainPedal{},hasPitch{};
    float sr=44100,toneLP=0,cabLP=0,bassLP=0,highLP=0,dc=0,master=0,compEnv=0,ampLow=0,ampCab=0;
    uint32_t seed=1234567;
    int clock=0,meterClock=0; float meter=0;
    std::array<float,Count> p{};
    jb::Pattern riff{},exportCopy{},baseRiff{};
    std::array<std::atomic<uint32_t>,jb::CELLS> edits{};
    std::array<uint32_t,16> clipboard{};bool hasClipboard=false,editorReady=false;
    int editSection=-1,editBar=-1,editStep=-1;
    int lastClear=0,lastReset=0,lastCopy=0,lastPaste=0;
    std::array<int,16> shown{};
    std::array<int,5> shownDetail{};
    jb::Cell getCell(int sec,int bar,int step) const {
        auto c=jb::unpack(edits[jb::index(sec,bar,step)].load(std::memory_order_relaxed));
        return c.valid?c:jb::cellFor(baseRiff,bar,step);
    }
    void putCell(int sec,int bar,int step,const jb::Cell& c){edits[jb::index(sec,bar,step)].store(jb::pack(c),std::memory_order_relaxed);}
    void showDetail(int sec,int bar,int step){
        auto c=getCell(sec,bar,step);shownDetail={c.note,c.vel,c.gate,c.shift,c.art+1};
        for(int i=0;i<5;++i)set(EditPitch+i,shownDetail[i]);
    }
    void showEditor(const jb::Config& c,int bar,int step){
        for(int i=0;i<16;++i){shown[i]=jb::roleFor(c,bar,getCell(c.section,bar,i));set(Step1+i,shown[i]);}
        showDetail(c.section,bar,step);
        editSection=c.section;editBar=bar;editStep=step;editorReady=true;
    }
    bool editGrid(const jb::Config& c,bool regenerated){
        int bar=std::clamp(int(p[EditBar])-1,0,15),step=std::clamp(int(p[EditStep])-1,0,15);
        bool newPage=!editorReady||regenerated||editSection!=c.section||editBar!=bar;
        bool dirty=false;
        if(!newPage){
            for(int i=0;i<16;++i)if(int(p[Step1+i])!=shown[i]){
                int role=int(p[Step1+i]);auto cell=getCell(c.section,bar,i);
                cell.note=jb::pitchForRole(c,bar,role);if(role==6){cell.vel=53;cell.gate=25;cell.art=4;}else if(cell.art==4&&cell.vel<=65){cell.art=-1;cell.vel=90;cell.gate=70;}
                putCell(c.section,bar,i,cell);step=i;set(EditStep,i+1);dirty=true;
            }
            if(step==editStep&&!dirty){
                bool detail=false;for(int j=0;j<5;++j)if(int(p[EditPitch+j])!=shownDetail[j])detail=true;
                if(detail){jb::Cell cell{int(p[EditPitch])?std::clamp(int(p[EditPitch]),28,64):0,int(p[EditVel]),int(p[EditGate]),int(p[EditShift]),int(p[EditArt])-1,true};putCell(c.section,bar,step,cell);dirty=true;}
            }
        }
        auto trigger=[&](int param,int& last){int v=int(p[param]);bool x=v!=last;last=v;return x;};
        if(trigger(ClearBar,lastClear)){for(int i=0;i<16;++i)putCell(c.section,bar,i,jb::Cell{});dirty=true;}
        if(trigger(ResetBar,lastReset)){for(int i=0;i<16;++i)edits[jb::index(c.section,bar,i)].store(0);dirty=true;}
        if(trigger(CopyBar,lastCopy)){for(int i=0;i<16;++i)clipboard[i]=jb::pack(getCell(c.section,bar,i));hasClipboard=true;}
        if(trigger(PasteBar,lastPaste)&&hasClipboard){for(int i=0;i<16;++i)edits[jb::index(c.section,bar,i)].store(clipboard[i]);dirty=true;}
        if(newPage||dirty||step!=editStep)showEditor(c,bar,step);
        return dirty;
    }

    std::array<float,Count> prior{};
    bool riffReady=false,riffActive=false,riffFinished=false,riffInhibit=false;
    int riffIndex=0,oldMode=0,lastNew=0,lastExport=0,oldStatus=0;
    double phase=0,offTick=-1,expected=-1,anchor=0,exportBpm=120;
    bool previousHost=false;
    std::atomic<int> exportState{0}; // 0 ready, 1 queued, 2 busy, 3 saved, 4 error
    std::atomic<bool> workerStop{false};
    std::thread worker;
    std::string exportDir;
    void releaseRiff(){for(auto& v:voices)if(v.generated&&v.held)releaseVoice(v);offTick=-1;}
    void seek(double tick){releaseRiff();phase=std::max(0.,tick);riffIndex=0;while(riffIndex<riff.count&&riff.notes[riffIndex].tick+1.e-6<phase)++riffIndex;}
    jb::Config config() const {
        jb::Config c;for(int j=0;j<8;++j)c.chords[j]=int(p[Ch1+j]);
        c.section=int(p[Section]);c.style=int(p[Style]);c.bars=int(p[Bars]);c.octave=int(p[Octave]);c.variation=int(p[Variation]);
        c.density=p[Density];c.complexity=p[Complexity];c.swing=p[Swing];c.human=p[Human];c.dynamics=p[Dynamics];c.passing=p[Passing];return c;
    }
    void exportWorker(){
        using namespace std::chrono_literals;
        while(!workerStop.load(std::memory_order_acquire)||exportState.load()==1){
            if(exportState.load(std::memory_order_acquire)==1){
                exportState.store(2,std::memory_order_release);
                bool ok=false;
                try{
                    auto bytes=jb::midi(exportCopy,exportBpm);
                    auto stamp=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
                    std::string path=exportDir+"/Jerzy-Bass-Riff-"+std::to_string(stamp)+".mid";
                    std::string tmp=path+".tmp";if(auto f=std::fopen(tmp.c_str(),"wb")){
                        bool written=std::fwrite(bytes.data(),1,bytes.size(),f)==bytes.size();bool closed=std::fclose(f)==0;
                        if(written&&closed)ok=std::rename(tmp.c_str(),path.c_str())==0;
                        if(!ok)std::remove(tmp.c_str());
                    }
                }catch(...){}
                exportState.store(ok?3:4,std::memory_order_release);
            }else std::this_thread::sleep_for(15ms);
        }
    }
    double prepareRiff(const mpc::ProcessContext& ctx){
        bool changed=!riffReady;
        if(int(p[NewRiff])!=lastNew){lastNew=int(p[NewRiff]);p[Variation]=1+(int(p[Variation])%128);set(Variation,p[Variation]);changed=true;}
        for(int j=Ch1;j<=Passing;++j)if(p[j]!=prior[j])changed=true;
        if(p[Variation]!=prior[Variation])changed=true;
        bool arrangement=p[SongMode]!=prior[SongMode];for(int j=Song1;j<=Song8;++j)if(p[j]!=prior[j])arrangement=true;
        prior=p;
        auto c=config();
        if(changed)baseRiff=jb::generate(c);
        bool edited=editGrid(c,changed);
        if(changed||edited||arrangement){
            if(p[SongMode]){std::array<int,8> order{};for(int j=0;j<8;++j)order[j]=int(p[Song1+j]);riff=jb::song(order,c,edits);}
            else riff=jb::apply(baseRiff,c,edits);
            riffReady=true;
            // Editing stays in time; generation or song structure change starts at current sync location.
            double old=phase;seek(edited&&!changed&&!arrangement?std::fmod(old,double(riff.ticks)):0.);
            if(changed||arrangement)expected=-1;
            riffFinished=false;riffInhibit=false;
        }
        double bpm=ctx.transport.tempoValid&&std::isfinite(ctx.transport.bpm)?std::clamp(ctx.transport.bpm,30.,300.):p[LocalBpm];
        int es=exportState.load(std::memory_order_acquire);
        if(es!=oldStatus){oldStatus=es;set(ExportStatus,es==1||es==2?1:es==3?2:es==4?3:0);}
        if(int(p[Export])!=lastExport){
            lastExport=int(p[Export]);
            if(es!=1&&es!=2&&riff.count&&worker.joinable()){
                exportCopy=riff;exportBpm=bpm;exportState.store(1,std::memory_order_release);
            }else if(!riff.count)set(ExportStatus,3);
        }
        int mode=int(p[PlayMode]);bool switched=mode!=oldMode;
        if(switched){oldMode=mode;riffInhibit=false;riffFinished=false;seek(0);expected=-1;}
        bool host=ctx.transport.valid&&ctx.transport.playing;
        if(mode==2&&!host){if(previousHost){seek(0);riffFinished=false;riffInhibit=false;}expected=-1;}
        bool active=mode==1||(mode==2&&host&&ctx.transport.ppqValid);
        if(mode==2&&host&&ctx.transport.ppqValid){
            double t=ctx.transport.ppqPos*jb::PPQ;
            if(std::isfinite(t)){
                bool jump=expected<0||std::abs(t-expected)>2.;
                if(jump){if(!p[Loop])anchor=t;double pos=p[Loop]?std::fmod(std::max(0.,t),riff.ticks):0.;seek(pos);}
                expected=t+ctx.numFrames*bpm*jb::PPQ/(60.*sr);
            }else active=false;
        }
        previousHost=host;
        if(!active&&riffActive)releaseRiff();
        riffActive=active&&!riffFinished&&!riffInhibit&&riff.count>0;
        return bpm*jb::PPQ/(60.*sr);
    }
    void stepRiff(double tickStep){
        if(!riffActive||riffInhibit)return;
        if(phase+1.e-7>=riff.ticks){
            if(!p[Loop]){releaseRiff();riffFinished=true;riffActive=false;return;}
            double remainder=std::fmod(phase,riff.ticks);seek(0);phase=remainder;
        }
        if(offTick>=0&&phase+1.e-7>=offTick)releaseRiff();
        while(riffIndex<riff.count&&riff.notes[riffIndex].tick<=phase+1.e-7){
            const auto& n=riff.notes[riffIndex++];releaseRiff();start(n.note,0,n.vel,true,n.art>=0?n.art:int(p[RiffArt]));offTick=n.tick+n.length;
        }
        phase+=tickStep;
    }
    static mpc::PluginInfo info() {
        mpc::PluginInfo i;
        i.name="Jerzy Bass 0.5.0"; i.vendor="Jerzy Audio";
        i.uniqueId=MPC_FOURCC('J','B','a','1');
        i.version=500; i.isInstrument=true; i.numInputs=0; i.numOutputs=2; return i;
    }
    static float pole(float hz,float rate) { return 1-std::exp(-2*pi*hz/rate); }
    bool loadBank() {
        std::vector<uint8_t> data;
        bank.clear();
        if(!mpc::readFile(mpc::contentPath("BassBank.bin"),data)||data.size()<8||data.size()>160000000||std::memcmp(data.data(),"JBB2",4))return false;
        size_t pos=4;
        auto get32=[&](){uint32_t x=0;for(int k=0;k<4;++k)x|=uint32_t(data[pos++])<<(8*k);return x;};
        auto n=get32(); if(n<25||n>500)return false;
        std::vector<Sample> tmp;tmp.reserve(n);
        for(unsigned j=0;j<n;++j){
            if(pos+24>data.size())return false;
            Sample s;s.art=get32();s.root=get32();s.layer=get32();s.rr=get32();
            uint32_t bits=get32();std::memcpy(&s.tune,&bits,4);uint32_t frames=get32();
            if(s.art>12||s.root>127||s.layer>2||s.rr>8||!std::isfinite(s.tune)||std::abs(s.tune-s.root)>2||!frames||frames>44100*8||pos+2ull*frames>data.size())return false;
            s.pcm.resize(frames);
            for(auto& x:s.pcm){uint16_t u=uint16_t(data[pos])|(uint16_t(data[pos+1])<<8);pos+=2;x=static_cast<int16_t>(u);}
            tmp.push_back(std::move(s));
        }
        if(pos!=data.size())return false;
        bank=std::move(tmp); return true;
    }
    const Sample* select(int art,int note,int layer,int rr) const {
        const Sample* best=nullptr;int cost=100000;
        for(auto& s:bank)if(s.art==art){
            int d=std::abs(note-s.root)*32+std::abs(layer-s.layer)*160+std::abs(rr-s.rr);
            if(d<cost){best=&s;cost=d;}
        }
        return best;
    }
    static float read(const Sample* s,double pos) {
        if(!s||pos<0||pos>=s->pcm.size())return 0;
        int i=int(pos), n=int(s->pcm.size());float t=float(pos-i);
        auto at=[&](int k){return k>=0&&k<n?s->pcm[k]/32768.f:0.f;};
        float a=at(i-1),b=at(i),c=at(i+1),d=at(i+2);
        return b+.5f*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*(b-c)+d-a)));
    }
    void releaseVoice(Voice& v,bool quiet=false) {
        if(v.note<0||(!v.held&&!v.pedal))return;
        v.held=v.pedal=false;
        if(!quiet&&v.age>int(sr*.018f)&&v.art!=4){
            v.releaseSample=select(12,v.note,1,v.rr%2);v.releasePos=0;
            v.releaseGain=v.amp*v.env*(.10f+.28f*p[Noise])*std::min(1.f,v.age/(sr*.09f));
            v.releaseRate=44100.f/sr;
        }
    }
    int chooseString(int note,int ch,bool generated) const {
        constexpr int open[]={28,33,38,43};
        int best=0;float bestCost=1000.f;
        for(int i=0;i<4;++i){
            int fret=note-open[i];if(fret<0||fret>24)continue;
            float cost=std::abs(fret-5.f);
            for(const auto& v:voices)if(v.note>=0&&v.held&&v.ch==ch&&v.generated==generated){
                if(v.string==i)cost+=v.note==note?-3.f:11.f;
                else cost+=.7f*std::abs(v.string-i);
            }
            if(cost<bestCost){bestCost=cost;best=i;}
        }
        return best;
    }
    void start(int note,int ch,int velocity,bool generated=false,int technique=-1) {
        Voice* target=&voices[0];
        for(auto& v:voices) {if(v.note<0){target=&v;break;}if((!v.held&&target->held)||(v.held==target->held&&v.age>target->age))target=&v;}
        int string=chooseString(note,ch,generated);
        bool overlap=false;for(const auto& o:voices)if(&o!=target&&o.note>=0&&o.ch==ch&&o.held&&o.generated==generated)overlap=true;
        // A fretted string cannot simultaneously hold two notes. Damp its previous note.
        for(auto& o:voices)if(&o!=target&&o.note>=0&&o.held&&o.ch==ch&&o.generated==generated&&o.string==string){releaseVoice(o,true);o.damp=std::exp(-1.f/(sr*.012f));}
        Voice& v=*target;v=Voice{};v.note=note;v.ch=ch;v.string=string;v.held=true;v.generated=generated;v.base=float(note);
        bool connected=overlap&&p[Legato]&&p[Slide]>0&&hasPitch[ch]&&std::abs(lastPitch[ch]-note)<=7;
        v.pitch=hasPitch[ch]&&p[Slide]>0&&(!p[Legato]||overlap)?lastPitch[ch]:v.base+bend[ch]*p[Bend];
        lastPitch[ch]=v.base;hasPitch[ch]=true;
        v.art=technique<0?int(p[Art]):technique;float vel=velocity/127.f;v.velocity=vel;int layer=velocity<=48?0:velocity<=96?1:2;
        int rr=repeat[std::clamp(v.art,0,15)][note]++;v.rr=rr;
        int model=int(p[Model]);int art=v.art==0?(model==1?0:5):v.art==4?11:v.art==1?9:1;
        int useLayer=art==9||art==11?(velocity<64?0:2):art==5?layer:1;
        int variants=art==9?3:art==11?2:4;
        v.sample=select(art,note,useLayer,rr%variants);
        if(!v.sample){art=v.art==4?(model==1?0:5):v.art==1?1:art;v.sample=select(art,note,art==5?layer:1,rr%4);}
        if(connected){v.pos=44100*.023;v.attackMs=.012f;}
        rr%=4;
        if(!v.sample){v.note=-1;return;}
        v.noise=select(v.art==2||v.art==3?6:v.art==4?7:8,36,1,rr);
        v.amp=(art==11?.34f:.48f)*std::pow(vel,1.50f);
        v.noiseGain=p[Noise]*std::pow(vel,1.7f)*(v.art==2?.20f:v.art==3?.18f:art==11?.008f:v.art==4?.08f:.012f);
        float hz=(2200+10500*vel)*(.35f+.95f*p[Position]+.45f*p[Pickup])*(model==2?.70f:model==1?1.12f:1.f);
        v.bright=pole(std::min(hz,sr*.4f),sr);
        v.resonator.tune(440.f*std::exp2((v.pitch-69.f)/12.f),sr,p[Position],p[Pickup],p[Sustain],vel,v.art==4);
        float life=v.art==4?.09f+.11f*p[Sustain]:1.1f+7.f*p[Sustain];
        v.damp=std::exp(-1/(sr*life));
        v.step=44100.f/sr*std::exp2((v.pitch-v.sample->tune)/12);
    }
    void handle(const mpc::MidiEvent& e) {
        int ch=e.channel();
        if(e.isNoteOn()) start(e.note(),ch,e.velocity());
        else if(e.isNoteOff()) { for(auto& v:voices) if(v.note==e.note()&&v.ch==ch&&v.held&&!v.generated){if(sustainPedal[ch]){v.held=false;v.pedal=true;}else releaseVoice(v);} }
        else if(e.isPitchBend()) bend[ch]=e.pitchBend()/8192.f;
        else if(e.isController()) {
            if(e.controller()==64){sustainPedal[ch]=e.controllerValue()>=64;if(!sustainPedal[ch])for(auto&v:voices)if(v.ch==ch&&v.pedal)releaseVoice(v);}
            if(e.controller()==120 || e.controller()==123){riffInhibit=true;releaseRiff();for(auto&v:voices)if(v.ch==ch){v.held=v.pedal=false;if(e.controller()==120)v.note=-1;}sustainPedal[ch]=false;hasPitch[ch]=false;}
        }
    }
public:
    JerzyBass():mpc::Plugin(info()) {
        using namespace mpc;
        addParam(floatParam("volume","Volume",0,1,.75f));
        addParam(choiceParam("model","Bass Model",{"P-style","J-style","Fretless"},0));
        addParam(choiceParam("art","Technique",{"Finger","Pick","Slap","Pop","Mute"},0));
        addParam(floatParam("position","Pluck Pos",0,1,.52f));
        addParam(floatParam("pickup","Pickup",0,1,.20f));
        addParam(floatParam("tone","Tone",0,1,.65f));
        addParam(floatParam("sustain","Sustain",0,1,.65f));
        addParam(floatParam("release","Release",10,650,95,"ms"));
        addParam(floatParam("noise","String Noise",0,1,.30f));
        addParam(floatParam("slide","Slide",0,250,0,"ms"));
        addParam(intParam("bend","Bend Range",1,12,2,"st"));
        addParam(floatParam("drive","Amp Drive",0,1,.10f));
        addParam(floatParam("comp","Compressor",0,1,.12f));
        addParam(choiceParam("cab","Cabinet",{"DI","Warm","Bright"},1));
        addParam(floatParam("low","Bass EQ",-12,12,0,"dB"));
        addParam(floatParam("high","Treble EQ",-12,12,0,"dB"));
        addParam(boolParam("amp_on","Amp On",true));
        addParam(boolParam("comp_on","Comp On",true));
        addParam(boolParam("cab_on","Cab On",true));
        addParam(boolParam("legato","Legato Only",false));
        addParam(floatParam("morph","Touch Morph",0,1,0));
        auto ml=floatParam("peak_l","Output L",0,1,0);ml.automatable=false;addParam(ml);
        auto mr=floatParam("peak_r","Output R",0,1,0);mr.automatable=false;addParam(mr);
        auto names=jb::chordNames();
        for(int k=0;k<8;++k){std::string id="chord_"+std::to_string(k+1),name="Chord "+std::to_string(k+1);addParam(choiceParam(id.c_str(),name.c_str(),names,std::array<int,8>{22,1,8,3,0,0,0,0}[k]));}
        addParam(choiceParam("section","Section",{"Intro","Verse","Chorus","Bridge","Outro"},0));
        addParam(choiceParam("riff_style","Style",{"Rock","Funk","Blues","Pop","Metal","Reggae","Jazz"},0));
        addParam(intParam("riff_bars","Bars",1,16,4));
        addParam(floatParam("density","Density",0,1,.65f));
        addParam(floatParam("complexity","Complexity",0,1,.5f));
        addParam(floatParam("swing","Swing",0,1,.12f));
        addParam(floatParam("human","Humanize",0,1,.23f));
        addParam(choiceParam("riff_octave","Register",{"Low","Mid","High"},0));
        addParam(floatParam("dynamics","Dynamics",0,1,.65f));
        addParam(floatParam("passing","Passing",0,1,.4f));
        addParam(intParam("variation","Variation",1,128,1));
        addParam(choiceParam("riff_art","Riff Art",{"Finger","Pick","Slap","Pop","Mute"},0));
        addParam(intParam("local_bpm","Local BPM",30,300,120,"BPM"));
        auto mode=choiceParam("riff_play","Playback",{"Stop","Preview","Sync"},0);mode.automatable=false;addParam(mode);
        addParam(boolParam("riff_loop","Loop",true));
        auto gen=boolParam("riff_new","Generate",false);gen.automatable=false;addParam(gen);
        auto ex=boolParam("riff_export","Export MIDI",false);ex.automatable=false;addParam(ex);
        auto st=choiceParam("export_status","MIDI Export",{"Ready","Saving","Saved","Error"},0);st.automatable=false;addParam(st);
        addParam(intParam("edit_bar","Edit Bar",1,16,1));
        addParam(intParam("edit_step","Edit Step",1,16,1));
        addParam(intParam("edit_pitch","MIDI Note",0,64,33));
        addParam(intParam("edit_velocity","Velocity",1,127,90));
        addParam(intParam("edit_gate","Gate",1,100,70,"%"));
        addParam(intParam("edit_shift","Offset",-24,94,0,"ticks"));
        addParam(choiceParam("edit_art","Step Art",{"Global","Finger","Pick","Slap","Pop","Mute"},0));
        for(auto pair:std::array<std::pair<const char*,const char*>,4>{{{"clear_bar","Clear Bar"},{"reset_bar","Reset Bar"},{"copy_bar","Copy Bar"},{"paste_bar","Paste Bar"}}}){auto q=boolParam(pair.first,pair.second,false);q.automatable=false;addParam(q);}
        addParam(boolParam("song_mode","Song Mode",false));
        for(int i=0;i<8;++i){auto id="song_"+std::to_string(i+1),n="Part "+std::to_string(i+1);addParam(choiceParam(id.c_str(),n.c_str(),{"--","Intro","Verse","Chorus","Bridge","Outro"},std::array<int,8>{1,2,3,2,3,5,0,0}[i]));}
        for(int i=0;i<16;++i){auto id="grid_"+std::to_string(i+1),n="Step "+std::to_string(i+1);auto q=choiceParam(id.c_str(),n.c_str(),{"Rest","Root","Third","Fifth","Seventh","Octave","Ghost","Passing"},0);q.automatable=false;addParam(q);}
        auto playpos=intParam("play_position","Playing Step",0,16,0);playpos.automatable=false;addParam(playpos);
        for(auto& e:edits)e.store(0);
        addProgram("Round Finger",{.75f,0,0,.52f,.2f,.65f,.65f,95,.3f,0,2,.1f,.12f,1,0,0,1,1,1,0,0,0,0});
        addProgram("Rock Pick",{.75f,1,1,.28f,.42f,.83f,.65f,80,.5f,0,2,.27f,.15f,2,1,2,1,1,1,0,0,0,0});
        addProgram("Funk Slap",{.72f,1,2,.3f,.33f,.92f,.65f,75,.7f,0,2,.05f,.12f,0,2,2,1,1,1,0,0,0,0});
        addProgram("Popping",{.72f,1,3,.44f,.42f,.84f,.65f,80,.6f,0,2,.08f,.3f,2,0,2,1,1,1,0,0,0,0});
        addProgram("Palm Mute",{.8f,0,4,.28f,.2f,.48f,.25f,45,.4f,0,2,.12f,.25f,1,1,-1,1,1,1,0,0,0,0});
        addProgram("Fretless Glide",{.75f,2,0,.55f,.13f,.64f,.8f,140,.22f,65,2,.05f,.2f,0,0,0,1,1,1,0,0,0,0});
    }
    void saveExtraState(std::vector<uint8_t>& out) override {
        out.insert(out.end(),{'J','G','R','1'});for(auto& x:edits){uint32_t v=x.load(std::memory_order_relaxed);for(int k=0;k<4;++k)out.push_back(uint8_t(v>>(8*k)));}
    }
    void loadExtraState(const uint8_t* d,size_t size) override {
        if(size!=4+4*jb::CELLS||std::memcmp(d,"JGR1",4))return;
        for(int i=0;i<jb::CELLS;++i){uint32_t x=0;for(int k=0;k<4;++k)x|=uint32_t(d[4+i*4+k])<<(8*k);edits[i].store(x,std::memory_order_relaxed);}
    }
    ~JerzyBass() override {workerStop.store(true,std::memory_order_release);if(worker.joinable())worker.join();}
    void prepare(double rate,int) override {if(!worker.joinable()){exportDir=mpc::contentFolder();try{worker=std::thread([this]{exportWorker();});}catch(...){exportState.store(4);}}sr=(float)std::clamp(rate,8000.,192000.);reset();if(!loadBank())std::fprintf(stderr,"Jerzy Bass: missing or invalid BassBank.bin\n");}
    void reset() override {voices={};repeat={};seed=1234567;bend={};lastPitch={};sustainPedal={};hasPitch={};clock=meterClock=0;meter=0;toneLP=cabLP=bassLP=highLP=dc=compEnv=ampLow=ampCab=0;master=get(Volume);riffReady=false;riffActive=false;riffFinished=false;riffInhibit=false;previousHost=false;oldMode=getInt(PlayMode);lastNew=getInt(NewRiff);lastExport=getInt(Export);expected=-1;phase=0;offTick=-1;editorReady=false;lastClear=getInt(ClearBar);lastReset=getInt(ResetBar);lastCopy=getInt(CopyBar);lastPaste=getInt(PasteBar);}
    void process(mpc::ProcessContext& ctx) override {
        for(int k=0;k<Count;++k)p[k]=get(k);
        double tickStep=prepareRiff(ctx);
        float brightness=std::min(1.f,p[Tone]+.35f*p[Morph]);
        float toneA=pole(450+10000*brightness*brightness,sr);
        float cabA=pole(p[Cab]==1?2200:4800,sr),lowA=pole(160,sr),highA=pole(1700,sr),dcA=pole(10,sr);
        float rel=std::exp(-3.f/(sr*p[Release]*.001f));
        float slideA=p[Slide]<=0?1:1-std::exp(-16/(sr*p[Slide]*.001f));
        float low=std::pow(10.f,p[Low]/20),high=std::pow(10.f,p[High]/20);
        float gainA=pole(20,sr),compAttack=pole(22,sr),compRelease=pole(1.5f,sr),ampSplit=pole(145,sr);
        int ev=0;
        for(int i=0;i<ctx.numFrames;++i) {
            while(ev<ctx.numMidiEvents&&ctx.midi[ev].sampleOffset<=i)handle(ctx.midi[ev++]);
            stepRiff(tickStep);
            float x=0;
            for(auto& v:voices) {
                if(v.note<0)continue;
                if((clock&15)==0&&std::abs(v.base+bend[v.ch]*p[Bend]-v.pitch)>.0005f){v.pitch+=(v.base+bend[v.ch]*p[Bend]-v.pitch)*slideA;v.step=44100.f/sr*std::exp2((v.pitch-v.sample->tune)/12);v.resonator.tune(440.f*std::exp2((v.pitch-69.f)/12.f),sr,p[Position],p[Pickup],p[Sustain],v.velocity,v.art==4);}
                float z=read(v.sample,v.pos);v.pos+=v.step;
                v.lp+=v.bright*(z-v.lp);
                z=v.lp+.19f*v.resonator.process(v.lp);
                if(v.art==3)z=.74f*z+.26f*(read(v.sample,v.pos)-v.lp);
                float transient=read(v.noise,v.noisePos)*v.noiseGain;v.noisePos+=44100.f/sr;
                v.attack=std::min(1.f,v.attack+1/(sr*v.attackMs));
                float release=read(v.releaseSample,v.releasePos)*v.releaseGain;
                v.releasePos+=v.releaseRate;
                x+=(z*v.amp+transient)*v.env*v.attack+release;
                v.env*=v.damp;if(!v.held&&!v.pedal)v.env*=rel;
                ++v.age;
                if(((v.env<.00015f||v.pos>=v.sample->pcm.size())&&(!v.releaseSample||v.releasePos>=v.releaseSample->pcm.size()))||v.age>(int)(sr*30))v.note=-1;
            }
            clock=(clock+1)&15;
            toneLP+=toneA*(x-toneLP);x=toneLP;
            bassLP+=lowA*(x-bassLP);highLP+=highA*(x-highLP);x+=(low-1)*bassLP+(high-1)*(x-highLP);
            float absx=std::abs(x); compEnv+=(absx-compEnv)*(absx>compEnv?compAttack:compRelease);
            if(p[CompOn]){float over=std::max(1.f,compEnv/.035f),ratio=1.f+4.f*p[Comp];x*=std::pow(over,1.f/ratio-1.f);}
            float drive=std::min(1.f,p[Drive]+.28f*p[Morph]);
            ampLow+=ampSplit*(x-ampLow);
            float mid=x-ampLow,amp=ampLow+std::tanh(mid*(1+drive*4.f))/(1+.8f*drive);
            // Parallel DI preserves the fundamental; the amp/cab branch colors the attack.
            ampCab+=cabA*(amp-ampCab);cabLP+=cabA*(ampCab-cabLP);
            if(p[AmpOn])x=.42f*x+.58f*(p[CabOn]&&p[Cab]!=0?cabLP:amp);
            else if(p[CabOn]&&p[Cab]!=0)x=.70f*x+.30f*cabLP;
            dc+=dcA*(x-dc);x-=dc;
            master+=gainA*(p[Volume]-master);
            x=std::clamp(x*master,-.98f,.98f);
            meter=std::max(std::abs(x),meter*.9997f);
            for(int c=0;c<ctx.numOutputs;++c)ctx.outputs[c][i]=x;
        }
        meterClock+=ctx.numFrames;
        if(meterClock>=sr*.075f){meterClock=0;set(PeakL,meter);set(PeakR,meter);set(PlayPos,riffActive?1+(int(phase)/120)%16:0);}
    }
};
MPC_PLUGIN_ENTRY(JerzyBass)
