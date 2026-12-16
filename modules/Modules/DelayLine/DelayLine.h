#ifndef DELAY_H
#define DELAY_H

#include <cstddef>
#include <cstdint>

#include "conversionFN.h"
#include "DelayLineParams.h"
#include "utils.h"
#include "Soften.h"
#include "Drift.h"
#include "Blur.h"
#include "Fade.h"
#include "Grit.h"

class Delay {

    public:

    // Fs: the sample rate that will be passed to delay_Init. The delay line, (Fs + 1) * MAX_DELAY_SECONDS
    // floats, is the module's buffer block: GetBufferSize is the size of the block to pass to
    // delay_Init, GetMemSize is that plus the instance.
    static size_t delay_GetBufferSize(float Fs);
    static size_t delay_GetMemSize(float Fs);
    static size_t delay_GetScratchSize();  // temporary working bytes during Process (shared between modules)

    // Fs: sample rate in Hz. pMem / memSize: the delay line's block, at least GetBufferSize(Fs) bytes,
    // float-aligned.
    MODULE_ERROR delay_Init(float Fs, void* pMem, size_t memSize);
    MODULE_ERROR delay_Set(uint16_t SubModuleID, uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR delay_Get(uint16_t SubModuleID, uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR delay_Process(float *pIn, float *pOut, size_t nspc);

    private:

    MODULE_ERROR delay_do_set(uint16_t SubModuleID, uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR delayLineParam_set(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR set_enable(size_t data_length, void* data);
    MODULE_ERROR set_delay_ms(size_t data_length, void* data);
    MODULE_ERROR set_delay_samples(size_t data_length, void* data);
    MODULE_ERROR set_feedback(size_t data_length, void* data);
    MODULE_ERROR set_alpha(size_t data_length, void* data);
    MODULE_ERROR set_degenerate_input(size_t data_length, void* data);

    MODULE_ERROR delay_do_get(uint16_t SubModuleID, uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR delayLineParam_get(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR get_enable(size_t data_length, void* data);
    MODULE_ERROR get_delay_ms(size_t data_length, void* data);
    MODULE_ERROR get_delay_samples(size_t data_length, void* data);
    MODULE_ERROR get_feedback(size_t data_length, void* data);
    MODULE_ERROR get_alpha(size_t data_length, void* data);
    MODULE_ERROR get_degenerate_input(size_t data_length, void* data);

    float delay_Degenerate(float x);   // runs one sample through each enabled degeneration stage, in order

    float maxDelaySamples() const;  // the longest delay the line allows: m_bufferLength - DELAY_LINE_GUARD_SAMPLES

    uint32_t enable                            = 0;
    float delaySamples                         = 0.0f;
    float currentDelaySamples                  = 0.0f;
    float alpha                                = 0.999f;
    float feedback                             = 0.7f;
    uint32_t degenerateInput                   = 0;         // 0 = all repeats, 1 = live input and all repeats

    float m_sampleRate                     = 48000.0f;
    float* delayBuffer                     = nullptr;   // the ring buffer: caller-owned block given to delay_Init
    size_t m_bufferLength                  = 0;         // its length in samples
    size_t writeIndex                      = 0;

    Soften m_soften;
    Drift  m_drift;
    Blur   m_blur;
    Fade   m_fade;
    Grit   m_grit;
};

#endif //DELAY_H
