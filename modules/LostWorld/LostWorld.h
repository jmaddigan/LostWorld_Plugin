#ifndef LOSTWORLD_H
#define LOSTWORLD_H

#include <cstddef>
#include <cstdint>

#include "Utils.h"
#include "LostWorldParam.h"
#include "Gain.h"
#include "DelayLine.h"

// The main effect: holds the refcode modules (modules/Refcode) and runs them in order.
// Include this BEFORE <JuceHeader.h>: Utils.h defines MODULE_ERROR::NO_ERROR, and <windows.h>
// has a NO_ERROR macro that would break that enum if it came first.
class LostWorld {

    public:

    static constexpr size_t LOSTWORLD_NB_CHANNELS_MAX = 2u;

    // Bytes of the caller-owned block for lostworld_Init (0 while no module needs a buffer).
    // maxNspc: the most samples per channel the caller will pass to one lostworld_Process call.
    static size_t lostWorld_GetBufferSize(float Fs, size_t maxNspc);

    LostWorld() = default;
    ~LostWorld() = default;
    LostWorld(const LostWorld&) = delete;
    LostWorld& operator=(const LostWorld&) = delete;

    // pMem / memSize: the block, at least REFCODE_LostWorld_GetBufferSize(Fs, maxNspc) bytes (nullptr if 0).
    // Every parameter starts at its default.
    MODULE_ERROR lostworld_Init(float Fs, size_t maxNspc, void* pMem, size_t memSize);
    // Clears what the signal left behind and changes no setting
    MODULE_ERROR lostworld_Reset();
    // Afterwards the caller may free the block; the effect needs a new lostworld_Init
    MODULE_ERROR lostworld_DeInit();
    MODULE_ERROR lostworld_Set(uint16_t ModuleID, uint16_t subModuleID, uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR lostworld_Get(uint16_t ModuleID, uint16_t subModuleID, uint16_t ParamID, size_t data_length, void* data);
    // ppIn / ppOut: one buffer per channel, may be the same (in place). nspc: 0 .. maxNspc. nbChannels: 1 or 2
    MODULE_ERROR lostworld_Process(float **ppIn, float **ppOut, size_t nspc, size_t nbChannels);

    private:

    MODULE_ERROR lostworld_do_set(uint16_t ModuleID, uint16_t subModuleID, uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR lostworldParam_set(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR delayParam_set(uint16_t subModuleID, uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR set_enable(size_t data_length, void* data);
    MODULE_ERROR set_mix(size_t data_length, void* data);
    MODULE_ERROR headroomParam_set(uint16_t ParamID, size_t data_length, void* data);

    MODULE_ERROR lostworld_do_get(uint16_t ModuleID, uint16_t subModuleID, uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR lostworldParam_get(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR delayParam_get(uint16_t subModuleID, uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR get_enable(size_t data_length, void* data);
    MODULE_ERROR get_mix(size_t data_length, void* data);

    uint32_t enable        = 0;
    // uint32_t m_initialised = 0; // 1 after a successful lostworld_Init
    size_t   m_maxNspc     = 0;

    // ---- Wet / dry ----
    static constexpr float MIX_SMOOTHING_MS = 5.0f;   // time constant of the mix smoothing

    float  m_mix        = 1.0f;   // MIX as set
    float  m_mixCurrent = 0.0f;   // the mix in force: glides to m_mix (or 0 while disabled), per sample
    float  m_mixAlpha   = 0.0f;   // stepResponse's alpha (share of the old value kept), from MIX_SMOOTHING_MS
    float* m_dry[LOSTWORLD_NB_CHANNELS_MAX] = {};   // the input before HEADROOM, maxNspc samples per channel

    // ---- Modules: one instance per channel for the mono ones ----
    Gain m_headroom[LOSTWORLD_NB_CHANNELS_MAX];
    Delay m_delay[LOSTWORLD_NB_CHANNELS_MAX];
};

#endif //LOSTWORLD_H
