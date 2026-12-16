#ifndef LOSTWORLD_PARAM_H
#define LOSTWORLD_PARAM_H

// The ModuleID / ParamID numbers lostworld_Set / lostworld_Get take (LostWorld.h).
//
//   float db = -6.0f;
//   fx.lostworld_Set(REFCODE_lostworldModule::GAIN, REFCODE_gainParam::GAIN, sizeof(db), &db);
//
// ModuleID LOSTWORLD takes REFCODE_lostworldParam (below); every other module takes the ParamIDs of the
// refcode module it runs, from that module's *Params.h.

#include <cstdint>

#include "GainParams.h"   // REFCODE_gainParam - GAIN

// Every stage of the effect a ModuleID can address
namespace LostWorldModuleNS {
    enum REFCODE_lostworldModule : uint16_t {
        LOSTWORLD = 0,
        HEADROOM,
        DELAY,
    };
}
using LostWorldModuleNS::REFCODE_lostworldModule;

// Parameters of the effect itself (ModuleID LOSTWORLD)
namespace LostWorldParamNS {
    enum REFCODE_lostworldParam : uint16_t {
        ENABLE = 0      // uint32_t 0/1: the effect on/off (off = dry input to output)
    };
}
using LostWorldParamNS::REFCODE_lostworldParam;

#endif //LOSTWORLD_PARAM_H
