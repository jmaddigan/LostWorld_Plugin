#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Params/ParamLayout.h"

LostWorldAudioProcessor::LostWorldAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", LostWorldParams::createLayout())
{
    // Connect each control to its parameter, and listen for changes to it
    for (size_t i = 0; i < controls.size(); i++)
    {
        const auto& info = LostWorldParams::kLostWorldParams[i];

        controls[i].info  = &info;
        controls[i].value = apvts.getRawParameterValue (info.juceParam);
        jassert (controls[i].value != nullptr);   // this id is missing from ParamLayout.cpp

        apvts.addParameterListener (info.juceParam, this);
    }
}

LostWorldAudioProcessor::~LostWorldAudioProcessor()
{
    for (auto& control : controls)
        apvts.removeParameterListener (control.info->juceParam, this);
}

// ================================================================================================
// Parameters
// ================================================================================================

// Can be called on any thread, so it only raises the flag: the value is sent in processBlock
void LostWorldAudioProcessor::parameterChanged (const juce::String& parameterID, float)
{
    for (auto& control : controls)
        if (parameterID == control.info->juceParam)
            control.changed = true;

    anyControlChanged = true;     // set AFTER the control's flag, so processBlock never misses it
}

void LostWorldAudioProcessor::markAllChanged()
{
    for (auto& control : controls)
        control.changed = true;

    anyControlChanged = true;
}

void LostWorldAudioProcessor::sendChangedParams()
{
    if (! anyControlChanged.exchange (false))
        return;

    for (auto& control : controls)
    {
        // Clears the flag BEFORE reading the value: a change while sending is sent next block
        if (! control.changed.exchange (false))
            continue;

        const auto& info  = *control.info;
        const float value = control.value->load();
        MODULE_ERROR ret  = MODULE_ERROR {};

        if (info.wire == LostWorldParams::Wire::F32)
        {
            float data = value;
            ret = lostWorld.lostworld_Set (info.module, info.subModule, info.param, sizeof (data), &data);
        }
        else
        {
            auto data = static_cast<std::uint32_t> (juce::roundToInt (value));
            ret = lostWorld.lostworld_Set (info.module, info.subModule, info.param, sizeof (data), &data);
        }

        jassert (ret == MODULE_ERROR {});   // the effect refused this value: check its range against ParamLayout.cpp
        juce::ignoreUnused (ret);
    }
}

// ================================================================================================
// Audio
// ================================================================================================

void LostWorldAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const auto Fs      = static_cast<float> (sampleRate);
    const auto maxNspc = static_cast<size_t> (samplesPerBlock);

    // insert lib here: lostworld_DeInit (tear down any previous instance before its memory is replaced)
    const size_t memSize = LostWorld::lostWorld_GetBufferSize (Fs, maxNspc);
    lostWorldMemory.allocate (memSize, true);

    const auto ret = lostWorld.lostworld_Init (Fs, maxNspc, lostWorldMemory.getData(), memSize);
    jassert (ret == MODULE_ERROR {});   // 0 = NO_ERROR (the name is a macro in <windows.h>)
    juce::ignoreUnused (ret);
    // insert function here: setLatencySamples, if the effect has latency

    // The effect starts at its own defaults: send every control's value on the first block
    markAllChanged();
}

void LostWorldAudioProcessor::releaseResources()
{
    // insert lib here: lostworld_DeInit
    // insert function here: free the effect memory
}

void LostWorldAudioProcessor::reset()
{
    // insert lib here: lostworld_Reset
}

bool LostWorldAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    return mainOut == layouts.getMainInputChannelSet();
}

void LostWorldAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    sendChangedParams();

    // In place on the buffer's channels. At most the maxNspc given to lostworld_Init per call:
    // a host may send a bigger block than prepareToPlay promised, so split it.
    const int nbChannels = juce::jmin (buffer.getNumChannels(), static_cast<int> (LostWorld::LOSTWORLD_NB_CHANNELS_MAX));
    const int maxNspc    = juce::jmax (1, getBlockSize());   // samplesPerBlock from prepareToPlay

    for (int i = 0; i < buffer.getNumSamples(); i += maxNspc)
    {
        const int nspc = juce::jmin (maxNspc, buffer.getNumSamples() - i);

        float* channels[LostWorld::LOSTWORLD_NB_CHANNELS_MAX] = {};
        for (int ch = 0; ch < nbChannels; ++ch)
            channels[ch] = buffer.getWritePointer (ch, i);

        const auto ret = lostWorld.lostworld_Process (channels, channels, static_cast<size_t> (nspc), static_cast<size_t> (nbChannels));
        jassert (ret == MODULE_ERROR {});
        juce::ignoreUnused (ret);
    }
}

// ================================================================================================
// Editor and state
// ================================================================================================

juce::AudioProcessorEditor* LostWorldAudioProcessor::createEditor()
{
    return new LostWorldAudioProcessorEditor (*this);
}

void LostWorldAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void LostWorldAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// Entry point used by the JUCE plugin wrappers
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LostWorldAudioProcessor();
}
