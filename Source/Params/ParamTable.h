#pragma once

// Which plugin parameter goes to which effect_Set(ModuleID, ParamID).
//
// To add a parameter:
//   1. its id in JuceParam (below)
//   2. its row in kEffectParams (below)
//   3. its range and default in createLayout() (ParamLayout.cpp)

#include <cstddef>
#include <cstdint>

#include "EffectParam.h"    // modules/Effect: the ModuleID / ParamID enums

namespace LostWorldParams
{
    namespace Mod = EffectModuleNS;     // ModuleIDs
    namespace Fx  = EffectParamNS;      // EFFECT's ParamIDs

    // ---- JUCE parameter ids ----
    // Saved in sessions and used for host automation: NEVER rename one after a release.
    namespace JuceParam
    {
        inline constexpr const char* enable = "enable";
    }

    // ---- Parameter -> effect_Set ----
    // The 4-byte type effect_Set expects for the param
    enum class Wire : std::uint8_t { F32, U32 };

    struct EffectParam
    {
        const char*   juceParam;  // JuceParam:: above
        std::uint16_t module;     // ModuleID (Mod::)
        std::uint16_t param;      // that module's ParamID
        Wire          wire;
    };

    inline constexpr EffectParam kEffectParams[] =
    {
        // juceParam           module        param         wire
        { JuceParam::enable,   Mod::EFFECT,  Fx::ENABLE,   Wire::U32 },
    };

    inline constexpr std::size_t kNumEffectParams = sizeof (kEffectParams) / sizeof (kEffectParams[0]);
}
