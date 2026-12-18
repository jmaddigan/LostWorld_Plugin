#ifndef DELAYLINEPARAMS_H
#define DELAYLINEPARAMS_H

#include <cstdint>

// Every sub-module of the delay a SubModuleID can address
namespace DelaySubModuleNS {
    enum DelaySubModule : uint16_t {
        DELAY_LINE = 0,     // DelayParam (below)
        SOFTEN,             // REFCODE_softenParam
        DRIFT,              // REFCODE_driftParam
        BLUR,               // REFCODE_blurParam
        FADE,               // REFCODE_fadeParam
        GRIT                // REFCODE_gritParam
    };
}
using DelaySubModuleNS::DelaySubModule;

// Namespaced (with the enum name re-exposed below via `using`) - see
// BiquadParams.h's note; keeps this enum's bare enumerators from colliding
// at global scope with another module's identically-named ones.
namespace DelayParamNS {
    enum DelayParam : uint16_t {
        ENABLE = 0,
        DELAY_MS,
        DELAY_SAMPLES,
        INTERPOLATION_TYPE,
        ALPHA,
        DEGENERATE_INPUT,   // uint32_t: 0 = all repeats degenerated, 1 = live input and all repeats
        FEEDBACK            // float 0 .. MAX_DELAY_FEEDBACK: the share of each repeat fed back
    };
}
using DelayParamNS::DelayParam;

// Sane bounds on the delay length, in samples.
// DELAY_SAMPLES only accepts whole numbers -- fractional-sample (interpolated)
// delays are reached via DELAY_MS, whose ms-to-samples conversion is free to
// land between two sample slots.
// The upper bound is the ring buffer's length minus DELAY_LINE_GUARD_SAMPLES, which depends on the
// sample rate given to delay_Init: MAX_DELAY_SECONDS * floor(Fs) samples (192000 at 48 kHz).
#define DELAY_SAMPLES_MIN_FLOAT 0.f

// Slots kept free between the oldest sample a read may touch and the write head. A delay equal to
// the buffer length would read back the sample just written (zero delay), and the cubic
// interpolator reads up to two taps past its integer read position, so the line keeps 4 spare slots.
#define DELAY_LINE_GUARD_SAMPLES 4u

// Sane bounds on the delay-time smoothing coefficient.
#define DELAY_ALPHA_MIN_FLOAT 0.0f
#define DELAY_ALPHA_MAX_FLOAT 1.0f

// Ring buffer size, in samples: (Fs + 1) * MAX_DELAY_SECONDS - the largest configurable delay
// length plus DELAY_LINE_GUARD_SAMPLES spare slots (see above). The buffer is the block
// handed to delay_Init; delay_GetBufferSize(Fs) gives its size.
#define MAX_DELAY_SECONDS   4

#define MAX_DELAY_FEEDBACK  1.f


enum class DELAY_INTERPOLATION_TYPE : std::uint32_t
{
    LINEAR = 0,
    CUBIC
};

#endif //DELAYLINEPARAMS_H
