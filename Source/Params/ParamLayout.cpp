#include "ParamLayout.h"

namespace LostWorldParams
{
juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // ParameterID version: 1 for the first release; a parameter added after a release takes the next one
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { JuceParam::enable, 1 }, "Enable", true));

    // Headroom: dB of gain before the delay
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { JuceParam::headroom, 1 }, "Headroom",
                                                             juce::NormalisableRange<float> (-24.0f, 0.0f, 0.1f), 0.0f));

    // Mix: 0 = the dry input (before the headroom), 1 = the effect only. Sent as 0..1, shown as %
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { JuceParam::mix, 1 }, "Mix",
                                                             juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.0f,
                                                             juce::AudioParameterFloatAttributes()
                                                                 .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
                                                                 .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() / 100.0f; })));

    // Delay line
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { JuceParam::delayEnable, 1 }, "Delay On", true));

    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { JuceParam::delayTime, 1 }, "Delay Time",
                                                             juce::NormalisableRange<float> (1.0f, 4000.0f, 1.0f, 0.3f), 400.0f));   // ms, skewed: more travel for short times

    // Kept below 0.9: the cubic interpolation can gain up to ~1.09, so more could run away
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { JuceParam::delayFeedback, 1 }, "Feedback",
                                                             juce::NormalisableRange<float> (0.0f, 0.9f, 0.01f), 0.4f));

    // How slowly a delay time change glides (the delay's ALPHA): higher = slower, like tape
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { JuceParam::delaySmoothing, 1 }, "Time Smoothing",
                                                             juce::NormalisableRange<float> (0.9f, 0.9999f, 0.0001f), 0.999f));

    // Off = the repeats are degenerated, on = the live input too
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { JuceParam::delayDegradeInput, 1 }, "Degrade Input", false));

    return layout;
}
} // namespace LostWorldParams
