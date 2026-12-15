#include "ParamLayout.h"

namespace LostWorldParams
{
juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // ParameterID version: 1 for the first release; a parameter added after a release takes the next one
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { JuceParam::enable, 1 }, "Enable", true));

    return layout;
}
} // namespace LostWorldParams
