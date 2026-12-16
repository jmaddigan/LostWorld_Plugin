#pragma once

// Which plugin parameter goes to which lostworld_Set(ModuleID, ParamID).
//
// To add a parameter:
//   1. its id in JuceParam (below)
//   2. its row in kLostWorldParams (below)
//   3. its range and default in createLayout() (ParamLayout.cpp)

#include <cstddef>
#include <cstdint>

#include "LostWorldParam.h"    // modules/LostWorld: the ModuleID / ParamID enums

namespace LostWorldParams
{
    namespace Mod = LostWorldModuleNS;     // ModuleIDs
    namespace Fx  = LostWorldParamNS;      // LOSTWORLD's ParamIDs

    // ---- JUCE parameter ids ----
    // Saved in sessions and used for host automation: NEVER rename one after a release.
    namespace JuceParam
    {
        inline constexpr const char* enable = "enable";
    }

    // ---- Parameter -> lostworld_Set ----
    // The 4-byte type lostworld_Set expects for the param
    enum class Wire : std::uint8_t { F32, U32 };

    struct LostWorldParam
    {
        const char*   juceParam;  // JuceParam:: above
        std::uint16_t module;     // ModuleID (Mod::)
        std::uint16_t param;      // that module's ParamID
        Wire          wire;
    };

    inline constexpr LostWorldParam kLostWorldParams[] =
    {
        // juceParam           module        param         wire
        { JuceParam::enable,   Mod::LOSTWORLD,  Fx::ENABLE,   Wire::U32 },
    };

    inline constexpr std::size_t kNumLostWorldParams = sizeof (kLostWorldParams) / sizeof (kLostWorldParams[0]);
}
