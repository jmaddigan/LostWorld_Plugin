#include "PluginEditor.h"

namespace Id = LostWorldParams::JuceParam;

LostWorldAudioProcessorEditor::LostWorldAudioProcessorEditor (LostWorldAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p),
      enableAttachment       (p.apvts, Id::enable,            enableButton),
      headroomAttachment     (p.apvts, Id::headroom,          headroomSlider),
      mixAttachment          (p.apvts, Id::mix,               mixSlider),
      timeAttachment         (p.apvts, Id::delayTime,         timeKnob),
      feedbackAttachment     (p.apvts, Id::delayFeedback,     feedbackKnob),
      smoothingAttachment    (p.apvts, Id::delaySmoothing,    smoothingKnob),
      delayEnableAttachment  (p.apvts, Id::delayEnable,       delayEnableButton),
      degradeInputAttachment (p.apvts, Id::delayDegradeInput, degradeInputButton)
{
    juce::ignoreUnused (processorRef);             // kept for later (meters, presets...)

    // ---- Header ----
    enableButton.setClickingTogglesState (true);   // stays on / off, like a switch
    enableButton.setColour (juce::TextButton::buttonOnColourId, juce::Colours::seagreen);   // so "on" is visible
    addAndMakeVisible (enableButton);

    headroomSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    headroomSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 20);
    headroomSlider.setTextValueSuffix (" dB");
    addAndMakeVisible (headroomSlider);

    headroomLabel.setText ("Headroom", juce::dontSendNotification);
    headroomLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (headroomLabel);

    mixSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    mixSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 60, 20);   // "%" comes from the parameter's text
    addAndMakeVisible (mixSlider);

    mixLabel.setText ("Mix", juce::dontSendNotification);
    mixLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (mixLabel);

    // ---- Delay ----
    setupKnob (timeKnob,      timeLabel,      "Time",      " ms");
    setupKnob (feedbackKnob,  feedbackLabel,  "Feedback",  "");
    setupKnob (smoothingKnob, smoothingLabel, "Smoothing", "");

    addAndMakeVisible (delayEnableButton);
    addAndMakeVisible (degradeInputButton);

    // ---- Degeneration: empty until the stages do something ----

    setSize (kWidth, kHeight);           // last: it calls resized()
}

LostWorldAudioProcessorEditor::~LostWorldAudioProcessorEditor()
{
}

void LostWorldAudioProcessorEditor::setupKnob (juce::Slider& knob, juce::Label& label, const juce::String& name, const juce::String& suffix)
{
    knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    knob.setTextValueSuffix (suffix);
    addAndMakeVisible (knob);

    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}

void LostWorldAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);

    // The three panels
    g.setColour (juce::Colours::darkgrey);
    g.drawRoundedRectangle (headerPanel.toFloat(),       6.0f, 1.0f);
    g.drawRoundedRectangle (delayPanel.toFloat(),        6.0f, 1.0f);
    g.drawRoundedRectangle (degenerationPanel.toFloat(), 6.0f, 1.0f);

    // Titles
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (24.0f));
    g.drawText ("LostWorld", headerPanel.reduced (15, 0), juce::Justification::centredLeft);

    g.setFont (juce::FontOptions (18.0f));
    g.drawText ("Delay",        delayPanel.reduced (15).removeFromTop (30),        juce::Justification::centredLeft);
    g.drawText ("Degeneration", degenerationPanel.reduced (15).removeFromTop (30), juce::Justification::centredLeft);
}

void LostWorldAudioProcessorEditor::resized()
{
    constexpr int labelHeight = 20;
    constexpr int knobSize    = 100;

    // Header across the top, then the delay (left) and degeneration (right) panels below it
    auto area = getLocalBounds().reduced (10);
    headerPanel = area.removeFromTop (60);
    area.removeFromTop (10);
    delayPanel        = area.removeFromLeft (area.getWidth() / 2).withTrimmedRight (5);
    degenerationPanel = area.withTrimmedLeft (5);

    // ---- Header: title (drawn in paint) | headroom | mix | enable ----
    auto header = headerPanel.reduced (15, 15);
    enableButton.setBounds (header.removeFromRight (90));
    header.removeFromRight (30);
    mixSlider.setBounds (header.removeFromRight (180));
    mixLabel.setBounds  (header.removeFromRight (40));
    header.removeFromRight (20);
    headroomSlider.setBounds (header.removeFromRight (200));
    headroomLabel.setBounds  (header.removeFromRight (80));

    // ---- Delay: three knobs side by side, the switches below ----
    auto delay = delayPanel.reduced (15);
    delay.removeFromTop (45);   // the "Delay" title, drawn in paint

    auto knobRow = delay.removeFromTop (labelHeight + knobSize);
    const int column = knobRow.getWidth() / 3;

    juce::Slider* knobs[]  = { &timeKnob,  &feedbackKnob,  &smoothingKnob };
    juce::Label*  labels[] = { &timeLabel, &feedbackLabel, &smoothingLabel };

    for (int i = 0; i < 3; ++i)
    {
        auto cell = knobRow.removeFromLeft (column);
        labels[i]->setBounds (cell.removeFromTop (labelHeight));
        knobs[i]->setBounds (cell);
    }

    delay.removeFromTop (20);
    auto switchRow = delay.removeFromTop (30);
    delayEnableButton.setBounds  (switchRow.removeFromLeft (120));
    degradeInputButton.setBounds (switchRow.removeFromLeft (150));
}
