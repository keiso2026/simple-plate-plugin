#include "PluginProcessor.h"
#include "PluginEditor.h"

// Layout (window 640x360, padding 16 -> inner 608x328, y 16..344):
//   title            y 16..46   (30)
//   gap 6
//   preset row       y 52..80   (28): Preset label 56 + combo 200 left,
//                        ON toggle 76 right
//   gap 10
//   row A            y 90..240  (150): Decay column 200 wide on the left,
//                        then Mix / Output / Width, 3 x 132 wide
//                        (each: label 20 + slider 130)
//   gap 6
//   row B            y 246..344 (98): Pre-Delay / Damping / Bass Decay /
//                        Low Cut / High Cut, 5 x 121 wide (5*121 = 605 <= 608;
//                        each: label 18 + slider 80)
//   version label    y 345..359, right-aligned, below the content area,
//                        so it can never overlap a knob.
SimplePlateAudioProcessorEditor::SimplePlateAudioProcessorEditor (SimplePlateAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto& apvts = audioProcessor.getValueTreeState();

    titleLabel.setText ("Simple Plate", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::whitesmoke);
    titleLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (titleLabel);

    presetLabel.setText ("Preset", juce::dontSendNotification);
    presetLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);
    presetBox.addItem ("Init", 1);
    presetBox.addItem ("Vocal Plate", 2);
    presetBox.addItem ("Snare Plate", 3);
    presetBox.addItem ("Long Plate", 4);
    presetBox.addItem ("Dark Vintage", 5);
    addAndMakeVisible (presetBox);
    presetAttachment = std::make_unique<ComboBoxAttachment> (apvts, SimplePlateAudioProcessor::presetParameterID, presetBox);

    powerToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    powerToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff4da3ff));
    const bool effectOn = apvts.getRawParameterValue (SimplePlateAudioProcessor::bypassParameterID)->load() < 0.5f;
    powerToggle.setToggleState (effectOn, juce::dontSendNotification);
    powerToggle.onClick = [this]
    {
        const bool on = powerToggle.getToggleState();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (SimplePlateAudioProcessor::bypassParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (on ? 0.0f : 1.0f));
            param->endChangeGesture();
        }
    };
    addAndMakeVisible (powerToggle);

    setupRotarySlider (decaySlider.slider, decaySlider.label, "Decay", 90, 20);
    setupRotarySlider (mixSlider.slider, mixSlider.label, "Mix", 84, 20);
    setupRotarySlider (outputSlider.slider, outputSlider.label, "Output", 84, 20);
    setupRotarySlider (widthSlider.slider, widthSlider.label, "Width", 84, 20);
    setupRotarySlider (preDelaySlider.slider, preDelaySlider.label, "Pre-Delay", 78, 16);
    setupRotarySlider (dampingSlider.slider, dampingSlider.label, "Damping", 78, 16);
    setupRotarySlider (bassDecaySlider.slider, bassDecaySlider.label, "Bass Decay", 78, 16);
    setupRotarySlider (lowCutSlider.slider, lowCutSlider.label, "Low Cut", 78, 16);
    setupRotarySlider (highCutSlider.slider, highCutSlider.label, "High Cut", 78, 16);

    decayAttachment     = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::decayParameterID, decaySlider.slider);
    mixAttachment       = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::mixParameterID, mixSlider.slider);
    outputAttachment    = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::outputParameterID, outputSlider.slider);
    widthAttachment     = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::widthParameterID, widthSlider.slider);
    preDelayAttachment  = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::preDelayParameterID, preDelaySlider.slider);
    dampingAttachment   = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::dampingParameterID, dampingSlider.slider);
    bassDecayAttachment = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::bassDecayParameterID, bassDecaySlider.slider);
    lowCutAttachment    = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::lowCutParameterID, lowCutSlider.slider);
    highCutAttachment   = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::highCutParameterID, highCutSlider.slider);

    // Version from the project definition (CMake project VERSION via
    // ProjectInfo), never hard-coded separately.
    versionLabel.setText ("v" + juce::String (ProjectInfo::versionString), juce::dontSendNotification);
    versionLabel.setFont (juce::FontOptions (11.0f));
    versionLabel.setJustificationType (juce::Justification::bottomRight);
    versionLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (versionLabel);

    setSize (640, 360);
    startTimerHz (10);
}
SimplePlateAudioProcessorEditor::~SimplePlateAudioProcessorEditor() { stopTimer(); }

void SimplePlateAudioProcessorEditor::setupRotarySlider (juce::Slider& slider, juce::Label& label,
                                                         const juce::String& name, int textBoxWidth, int textBoxHeight)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, textBoxWidth, textBoxHeight);
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff4da3ff));
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
    slider.setColour (juce::Slider::thumbColourId, juce::Colours::whitesmoke);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::lightgrey);
    addAndMakeVisible (slider);
    label.setText (name, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}

void SimplePlateAudioProcessorEditor::timerCallback()
{
    const bool effectOn = audioProcessor.getValueTreeState()
        .getRawParameterValue (SimplePlateAudioProcessor::bypassParameterID)->load() < 0.5f;
    if (powerToggle.getToggleState() != effectOn)
        powerToggle.setToggleState (effectOn, juce::dontSendNotification);
}

void SimplePlateAudioProcessorEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff202024)); }

void SimplePlateAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16); // 608 x 328, y 16..344

    titleLabel.setBounds (area.removeFromTop (30));
    area.removeFromTop (6);

    auto presetRow = area.removeFromTop (28);
    powerToggle.setBounds (presetRow.removeFromRight (76));
    presetLabel.setBounds (presetRow.removeFromLeft (56));
    presetRow.removeFromLeft (6);
    presetBox.setBounds (presetRow.removeFromLeft (200));
    area.removeFromTop (10);

    // Row A (150 high): Decay 200 wide, then 3 knobs across the remaining 396.
    auto rowA = area.removeFromTop (150);
    {
        auto column = rowA.removeFromLeft (200);
        decaySlider.label.setBounds (column.removeFromTop (20));
        decaySlider.slider.setBounds (column.removeFromTop (130));
    }
    rowA.removeFromLeft (12);
    const int knobWidthA = rowA.getWidth() / 3; // 396 / 3 = 132
    for (auto* item : { &mixSlider, &outputSlider, &widthSlider })
    {
        auto column = rowA.removeFromLeft (knobWidthA);
        item->label.setBounds (column.removeFromTop (20));
        item->slider.setBounds (column.removeFromTop (130));
    }
    area.removeFromTop (6);

    // Row B (98 high): 5 knobs across the full width.
    auto rowB = area.removeFromTop (98);
    const int knobWidthB = rowB.getWidth() / 5; // 608 / 5 = 121 (605 used)
    for (auto* item : { &preDelaySlider, &dampingSlider, &bassDecaySlider, &lowCutSlider, &highCutSlider })
    {
        auto column = rowB.removeFromLeft (knobWidthB);
        item->label.setBounds (column.removeFromTop (18));
        item->slider.setBounds (column.removeFromTop (80));
    }

    // Bottom-right strip below the content area (content ends at y 344).
    versionLabel.setBounds (getWidth() - 8 - 70, getHeight() - 16, 70, 14);
}
