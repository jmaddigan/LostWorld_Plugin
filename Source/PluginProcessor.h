#pragma once

// insert lib here: #include "Effect.h" (modules/Effect) - keep it BEFORE JuceHeader.h, see Effect.h
#include "Params/ParamTable.h"

#include <array>
#include <atomic>

#include <JuceHeader.h>

class LostWorldAudioProcessor : public juce::AudioProcessor,
                                private juce::AudioProcessorValueTreeState::Listener
{
public:
    LostWorldAudioProcessor();
    ~LostWorldAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return JucePlugin_WantsMidiInput; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    // insert function here: effect memory block, e.g. juce::HeapBlock<std::uint8_t> (declare it BEFORE the effect)
    // insert lib here: Effect instance

    // ---- Sending parameter changes to the effect ----
    //
    //   parameter --(parameterChanged)--> changed = true
    //   processBlock: for every control with changed == true -> effect_Set(ModuleID, ParamID, value)

    // One per row of kEffectParams (Params/ParamTable.h)
    struct EffectControl
    {
        const LostWorldParams::EffectParam* info = nullptr;   // ModuleID, ParamID, type
        std::atomic<float>* value = nullptr;                  // the parameter's current value
        std::atomic<bool>   changed { true };                 // true = send it on the next block
    };

    std::array<EffectControl, LostWorldParams::kNumEffectParams> controls;
    std::atomic<bool> anyControlChanged { true };             // processBlock checks only this when nothing moved

    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void sendChangedParams();    // in processBlock
    void markAllChanged();       // after the effect's init: send every control on the next block

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LostWorldAudioProcessor)
};
