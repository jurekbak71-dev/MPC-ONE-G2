#pragma once
#include "Engine.hpp"
namespace jerzy {
inline void factoryPattern(Engine& e) {
 for(auto& t:e.sequencer.track)t=Sequencer::Track{};
 for(unsigned s=0;s<16;s+=4)e.sequencer.track[0].pattern[s].on=true;
 for(unsigned s:{4u,12u})e.sequencer.track[1].pattern[s].on=true;
 for(unsigned s=0;s<16;s+=2)e.sequencer.track[4].pattern[s]={true,.45f,1.f};
 e.sequencer.track[5].pattern[14]={true,.55f,1.f};
}
}
