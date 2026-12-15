#pragma once

#include "PluginProcessor.h"
// UI components: #include "UI/<Component>/<Component>.h"

// The plugin window. Controls are linked to their parameter with an APVTS attachment, so the editor
// never talks to the effect itself: the processor sends the changes.
class LostWorldAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit LostWorldAudioProcessorEditor (LostWorldAudioProcessor&);
    ~LostWorldAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    static constexpr int kWidth  = 800;
    static constexpr int kHeight = 500;

    LostWorldAudioProcessor& processorRef;

    // Components here, each one's attachment AFTER it (so it is destroyed first)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LostWorldAudioProcessorEditor)
};
