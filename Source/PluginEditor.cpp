#include "PluginEditor.h"

LostWorldAudioProcessorEditor::LostWorldAudioProcessorEditor (LostWorldAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    juce::ignoreUnused (processorRef);   // remove once it's used (processorRef.apvts for the attachments)

    // addAndMakeVisible (component), then create its attachment

    setSize (kWidth, kHeight);           // last: it calls resized()
}

LostWorldAudioProcessorEditor::~LostWorldAudioProcessorEditor()
{
}

void LostWorldAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
}

void LostWorldAudioProcessorEditor::resized()
{
    // Position the components here
}
