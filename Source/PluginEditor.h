#pragma once

#include "PluginProcessor.h"
// UI components: #include "UI/<Component>/<Component>.h"

// The plugin window. Controls are linked to their parameter with an APVTS attachment, so the editor
// never talks to the effect itself: the processor sends the changes.
//
//   +---------------------------------------------------------+
//   | LostWorld   Headroom [====o--]  Mix [====o--]  [Enable] |   header
//   +----------------------------+----------------------------+
//   | Delay                      | Degeneration               |
//   |   Time  Feedback Smoothing |   (empty for now: Soften,  |
//   |   [Delay On] [Degrade In]  |    Drift, Blur, Fade, Grit)|
//   +----------------------------+----------------------------+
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

    // Set in resized(), drawn in paint()
    juce::Rectangle<int> headerPanel, delayPanel, degenerationPanel;

    // A knob with its name above it
    void setupKnob (juce::Slider& knob, juce::Label& label, const juce::String& name, const juce::String& suffix);

    // ---- Header ----
    juce::TextButton enableButton { "Enable" };
    juce::Slider     headroomSlider;
    juce::Label      headroomLabel;
    juce::Slider     mixSlider;
    juce::Label      mixLabel;

    // ---- Delay ----
    juce::Slider timeKnob, feedbackKnob, smoothingKnob;
    juce::Label  timeLabel, feedbackLabel, smoothingLabel;

    juce::ToggleButton delayEnableButton  { "Delay On" };
    juce::ToggleButton degradeInputButton { "Degrade Input" };

    // ---- Attachments: AFTER the components, so they are destroyed first ----
    APVTS::ButtonAttachment enableAttachment;
    APVTS::SliderAttachment headroomAttachment, mixAttachment;
    APVTS::SliderAttachment timeAttachment, feedbackAttachment, smoothingAttachment;
    APVTS::ButtonAttachment delayEnableAttachment, degradeInputAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LostWorldAudioProcessorEditor)
};
