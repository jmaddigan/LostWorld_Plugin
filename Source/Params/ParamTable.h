#pragma once

// Which plugin parameter goes to which lostworld_Set(ModuleID, SubModuleID, ParamID).
//
// To add a parameter:
//   1. its id in JuceParam (below)
//   2. its row in kLostWorldParams (below)
//   3. its range and default in createLayout() (ParamLayout.cpp)

#include <cstddef>
#include <cstdint>

#include "LostWorldParam.h"    // modules/LostWorld: the ModuleID / ParamID enums
#include "DelayLineParams.h"   // modules/Modules/DelayLine: the delay's SubModuleIDs / ParamIDs

namespace LostWorldParams
{
    namespace Mod   = LostWorldModuleNS;   // ModuleIDs
    namespace Fx    = LostWorldParamNS;    // LOSTWORLD's ParamIDs
    namespace Gain  = GainParamNS;         // HEADROOM's ParamIDs
    namespace DSub  = DelaySubModuleNS;    // DELAY's SubModuleIDs
    namespace Delay = DelayParamNS;        // DELAY_LINE's ParamIDs

    inline constexpr std::uint16_t kNoSub = 0;   // modules without sub-modules ignore it

    // ---- JUCE parameter ids ----
    // Saved in sessions and used for host automation: NEVER rename one after a release.
    namespace JuceParam
    {
        inline constexpr const char* enable = "enable";

        inline constexpr const char* headroom = "headroom";
        inline constexpr const char* mix      = "mix";

        inline constexpr const char* delayEnable       = "delayEnable";
        inline constexpr const char* delayTime         = "delayTime";
        inline constexpr const char* delayFeedback     = "delayFeedback";
        inline constexpr const char* delaySmoothing    = "delaySmoothing";
        inline constexpr const char* delayDegradeInput = "delayDegradeInput";
    }

    // ---- Parameter -> lostworld_Set ----
    // The 4-byte type lostworld_Set expects for the param
    enum class Wire : std::uint8_t { F32, U32 };

    struct LostWorldParam
    {
        const char*   juceParam;  // JuceParam:: above
        std::uint16_t module;     // ModuleID (Mod::)
        std::uint16_t subModule;  // that module's SubModuleID (kNoSub if it has none)
        std::uint16_t param;      // that (sub-)module's ParamID
        Wire          wire;
    };

    inline constexpr LostWorldParam kLostWorldParams[] =
    {
        // juceParam                     module          subModule         param                     wire
        { JuceParam::enable,             Mod::LOSTWORLD, kNoSub,           Fx::ENABLE,               Wire::U32 },
        { JuceParam::mix,                Mod::LOSTWORLD, kNoSub,           Fx::MIX,                  Wire::F32 },
        { JuceParam::headroom,           Mod::HEADROOM,  kNoSub,           Gain::GAIN,               Wire::F32 },   // dB

        { JuceParam::delayEnable,        Mod::DELAY,     DSub::DELAY_LINE, Delay::ENABLE,            Wire::U32 },
        { JuceParam::delayTime,          Mod::DELAY,     DSub::DELAY_LINE, Delay::DELAY_MS,          Wire::F32 },
        { JuceParam::delayFeedback,      Mod::DELAY,     DSub::DELAY_LINE, Delay::FEEDBACK,          Wire::F32 },
        { JuceParam::delaySmoothing,     Mod::DELAY,     DSub::DELAY_LINE, Delay::ALPHA,             Wire::F32 },
        { JuceParam::delayDegradeInput,  Mod::DELAY,     DSub::DELAY_LINE, Delay::DEGENERATE_INPUT,  Wire::U32 },
    };

    inline constexpr std::size_t kNumLostWorldParams = sizeof (kLostWorldParams) / sizeof (kLostWorldParams[0]);
}
