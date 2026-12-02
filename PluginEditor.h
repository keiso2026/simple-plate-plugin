#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class SimplePlateAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SimplePlateAudioProcessorEditor (SimplePlateAudioProcessor& processor);
    ~SimplePlateAudioProcessorEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;
private:
    void timerCallback() override;
    void setupRotarySlider (juce::Slider& slider, juce::Label& label,
                            const juce::String& name, int textBoxWidth, int textBoxHeight);
    SimplePlateAudioProcessor& audioProcessor;
    juce::Label titleLabel, presetLabel, versionLabel;
    juce::ComboBox presetBox;
    juce::ToggleButton powerToggle { "ON" };
    struct SliderWithLabel { juce::Slider slider; juce::Label label; };
    SliderWithLabel decaySlider, preDelaySlider, dampingSlider, bassDecaySlider,
                    lowCutSlider, highCutSlider, widthSlider, mixSlider, outputSlider;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SliderAttachment> decayAttachment, preDelayAttachment, dampingAttachment,
                                      bassDecayAttachment, lowCutAttachment, highCutAttachment,
                                      widthAttachment, mixAttachment, outputAttachment;
    std::unique_ptr<ComboBoxAttachment> presetAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimplePlateAudioProcessorEditor)
};
