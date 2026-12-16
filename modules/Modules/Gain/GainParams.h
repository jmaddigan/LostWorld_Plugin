#ifndef GAINPARAMS_H
#define GAINPARAMS_H

#include <cstdint>

// Namespaced (with the enum name re-exposed below via `using`) - see
// BiquadParams.h's note; keeps this enum's bare enumerators from colliding
// at global scope with another module's identically-named ones.
namespace GainParamNS {
    enum REFCODE_gainParam : uint16_t {
        ENABLE = 0,
        GAIN,
        ALPHA,
        SMOOTHING_TYPE
    };
}
using GainParamNS::REFCODE_gainParam;

enum class GainSmoothingType : int16_t
{
  GAIN_NO_SMOOTHING = 0,      /**< No smoothing */
  GAIN_DB_RAMP_SMOOTHING,     /**< gain ramp with fixed time */
  GAIN_NB_SMOOTHING_TYPES
};


#endif //GAINPARAMS_H
