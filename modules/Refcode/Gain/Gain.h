#ifndef GAIN_H
#define GAIN_H

#include <cstddef>
#include <cstdint>
#include <math.h>

#include "Utils.h"
#include "conversionFN.h"
#include "GainParams.h"



class Gain {

    public:

    static size_t REFCODE_Gain_GetMemSize();      // persistent bytes needed for one instance
    static size_t REFCODE_Gain_GetScratchSize();  // temporary working bytes needed during Process (shared between modules)

    // Fs: sample rate in Hz. pMem / memSize: the module's buffer block (Gain needs none: pass nullptr, 0).
    REFCODE_ERROR gain_Init(float Fs, void* pMem, size_t memSize);
    // Settles the smoothing on the gain now in force (no ramp from an old value) and changes no setting.
    REFCODE_ERROR gain_Reset();
    REFCODE_ERROR gain_Set(uint16_t ParamID, size_t data_length, void* data);
    REFCODE_ERROR gain_Get(uint16_t ParamID, size_t data_length, void* data);
    REFCODE_ERROR gain_Process(float *pIn, float *pOut, size_t nspc);

    private:

    REFCODE_ERROR gain_do_set(uint16_t ParamID, size_t data_length, void* data);
    REFCODE_ERROR set_enable(size_t data_length, void* data);
    REFCODE_ERROR set_gain(size_t data_length, void* data);
    REFCODE_ERROR set_alpha(size_t data_length, void* data);
    REFCODE_ERROR set_smoothingType(size_t data_length, void* data);

    REFCODE_ERROR gain_do_get(uint16_t ParamID, size_t data_length, void* data);
    REFCODE_ERROR get_enable(size_t data_length, void* data);
    REFCODE_ERROR get_gain(size_t data_length, void* data);
    REFCODE_ERROR get_alpha(size_t data_length, void* data);
    REFCODE_ERROR get_smoothingType(size_t data_length, void* data);
    REFCODE_ERROR get_stepResponse(size_t data_length, void* data);

    static constexpr float GAIN_MIN_DB  = -96.0f;
    static constexpr float GAIN_MAX_DB  =  12.0f;

    uint32_t enable  = 0;
    float m_gain     = 1.0f;   // linear gain (dB converted on set/get)
    float y_1        = 0.0f;
    static constexpr float GAIN_ALPHA_DEFAULT_MS = 5.0f;

    float m_sampleRate = 48000.0f;
    float alpha      = 0.004158f; // per-sample smoothing coeff; smoothing time = 5 ms (recomputed for Fs in gain_Init)
    GainSmoothingType smoothingType = GainSmoothingType::GAIN_DB_RAMP_SMOOTHING;
};

#endif //GAIN_H
