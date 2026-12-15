#ifndef EFFECT_H
#define EFFECT_H

#include <cstddef>
#include <cstdint>

#include "Utils.h"
#include "EffectParam.h"
#include "Gain.h"

// The main effect: holds the refcode modules (modules/Refcode) and runs them in order.
// Include this BEFORE <JuceHeader.h>: Utils.h defines REFCODE_ERROR::NO_ERROR, and <windows.h>
// has a NO_ERROR macro that would break that enum if it came first.
class Effect {

    public:

    static constexpr size_t EFFECT_NB_CHANNELS_MAX = 2u;

    // Bytes of the caller-owned block for effect_Init (0 while no module needs a buffer).
    // maxNspc: the most samples per channel the caller will pass to one effect_Process call.
    static size_t REFCODE_Effect_GetBufferSize(float Fs, size_t maxNspc);

    Effect() = default;
    ~Effect() = default;
    Effect(const Effect&) = delete;
    Effect& operator=(const Effect&) = delete;

    // pMem / memSize: the block, at least REFCODE_Effect_GetBufferSize(Fs, maxNspc) bytes (nullptr if 0).
    // Every parameter starts at its default.
    REFCODE_ERROR effect_Init(float Fs, size_t maxNspc, void* pMem, size_t memSize);
    // Clears what the signal left behind and changes no setting
    REFCODE_ERROR effect_Reset();
    // Afterwards the caller may free the block; the effect needs a new effect_Init
    REFCODE_ERROR effect_DeInit();
    REFCODE_ERROR effect_Set(uint16_t ModuleID, uint16_t ParamID, size_t data_length, void* data);
    REFCODE_ERROR effect_Get(uint16_t ModuleID, uint16_t ParamID, size_t data_length, void* data);
    // ppIn / ppOut: one buffer per channel, may be the same (in place). nspc: 0 .. maxNspc. nbChannels: 1 or 2
    REFCODE_ERROR effect_Process(float **ppIn, float **ppOut, size_t nspc, size_t nbChannels);

    private:

    REFCODE_ERROR effect_do_set(uint16_t ModuleID, uint16_t ParamID, size_t data_length, void* data);
    REFCODE_ERROR effectParam_set(uint16_t ParamID, size_t data_length, void* data);
    REFCODE_ERROR gainParam_set(uint16_t ParamID, size_t data_length, void* data);
    REFCODE_ERROR set_enable(size_t data_length, void* data);

    REFCODE_ERROR effect_do_get(uint16_t ModuleID, uint16_t ParamID, size_t data_length, void* data);
    REFCODE_ERROR effectParam_get(uint16_t ParamID, size_t data_length, void* data);
    REFCODE_ERROR gainParam_get(uint16_t ParamID, size_t data_length, void* data);
    REFCODE_ERROR get_enable(size_t data_length, void* data);

    uint32_t enable        = 0;
    uint32_t m_initialised = 0;   // 1 after a successful effect_Init
    size_t   m_maxNspc     = 0;

    // ---- Modules: one instance per channel for the mono ones ----
    Gain m_gain[EFFECT_NB_CHANNELS_MAX];
};

#endif //EFFECT_H
