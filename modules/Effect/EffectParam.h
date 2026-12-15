#ifndef EFFECT_PARAM_H
#define EFFECT_PARAM_H

// The ModuleID / ParamID numbers effect_Set / effect_Get take (Effect.h).
//
//   float db = -6.0f;
//   fx.effect_Set(REFCODE_effectModule::GAIN, REFCODE_gainParam::GAIN, sizeof(db), &db);
//
// ModuleID EFFECT takes REFCODE_effectParam (below); every other module takes the ParamIDs of the
// refcode module it runs, from that module's *Params.h.

#include <cstdint>

#include "GainParams.h"   // REFCODE_gainParam - GAIN

// Every stage of the effect a ModuleID can address
namespace EffectModuleNS {
    enum REFCODE_effectModule : uint16_t {
        EFFECT = 0,     // REFCODE_effectParam: ENABLE
        GAIN            // REFCODE_gainParam: GAIN (dB), ALPHA (ms), SMOOTHING_TYPE. Its ENABLE follows EFFECT's
    };
}
using EffectModuleNS::REFCODE_effectModule;

// Parameters of the effect itself (ModuleID EFFECT)
namespace EffectParamNS {
    enum REFCODE_effectParam : uint16_t {
        ENABLE = 0      // uint32_t 0/1: the effect on/off (off = dry input to output)
    };
}
using EffectParamNS::REFCODE_effectParam;

#endif //EFFECT_PARAM_H
