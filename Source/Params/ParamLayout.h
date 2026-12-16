#pragma once

#include "ParamTable.h"
#include <JuceHeader.h>

namespace LostWorldParams
{
    // Every plugin parameter, with its range and default, in the units lostworld_Set takes
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
}
