#pragma once
#include <JuceHeader.h>
#include "DattorroPlate.h"

// Simple Plate - EMT 140-style plate reverb (Dattorro-type tank).
// Algorithm reference: J. Dattorro, "Effect Design, Part 1: Reverberator
// and Other Filters", JAES Vol. 45, Issue 9, pp. 660-684, September 1997.
// Original implementation from the published topology (see DattorroPlate.h).
// Parameters (APVTS):
//  bypass    bool, false=ON. ~40 ms crossfade, DSP always runs so the
//            tank state never goes stale.
//  preDelay  0..200 ms, default 20. Lagrange-interpolated, smoothed.
//  decay     0.3..6.0 s (true log range), default 2.0. Main control;
//            the EMT damper-pad equivalent.
//  damping   2000..16000 Hz (log), default 8000. Tank feedback lowpass:
//            high frequencies decay faster; longer decays darken.
//  lowCut    20..500 Hz (log), default 80. Input highpass.
//  highCut   4000..20000 Hz (log), default 18000. Wet output lowpass.
//  bassDecay 0.5..1.5 x, default 1.0. Low-band decay-time multiplier.
//  width     0..100 %, default 100. Wet stereo width (mid/side).
//  mix       0..100 %, default 30.
//  output    -24..+12 dB, default 0.
//  preset    choice Init/Vocal Plate/Snare Plate/Long Plate/Dark Vintage.
//            Changing it sets the listed parameters (lastPreset pattern,
//            never applied on state load). Init resets all parameters.
class SimplePlateAudioProcessor final : public juce::AudioProcessor
{
public:
    SimplePlateAudioProcessor();
    ~SimplePlateAudioProcessor() override;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::AudioProcessorValueTreeState& getValueTreeState() { return apvts; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static constexpr const char* bypassParameterID    = "bypass";
    static constexpr const char* preDelayParameterID  = "preDelay";
    static constexpr const char* decayParameterID     = "decay";
    static constexpr const char* dampingParameterID   = "damping";
    static constexpr const char* lowCutParameterID    = "lowCut";
    static constexpr const char* highCutParameterID   = "highCut";
    static constexpr const char* bassDecayParameterID = "bassDecay";
    static constexpr const char* widthParameterID     = "width";
    static constexpr const char* mixParameterID       = "mix";
    static constexpr const char* outputParameterID    = "output";
    static constexpr const char* presetParameterID    = "preset";
private:
    void applyPresetIfChanged();
    void setParameterValue (const char* parameterID, float plainValue);
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float>* bypassParameter = nullptr;
    std::atomic<float>* preDelayParameter = nullptr;
    std::atomic<float>* decayParameter = nullptr;
    std::atomic<float>* dampingParameter = nullptr;
    std::atomic<float>* lowCutParameter = nullptr;
    std::atomic<float>* highCutParameter = nullptr;
    std::atomic<float>* bassDecayParameter = nullptr;
    std::atomic<float>* widthParameter = nullptr;
    std::atomic<float>* mixParameter = nullptr;
    std::atomic<float>* outputParameter = nullptr;
    std::atomic<float>* presetParameter = nullptr;
    int lastPreset = -1;

    DattorroPlate plate;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> preDelayLine;
    juce::dsp::StateVariableTPTFilter<float> lowCutFilterL, lowCutFilterR;
    juce::dsp::StateVariableTPTFilter<float> highCutFilterL, highCutFilterR;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedPreDelayMs;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedDecay, smoothedDamping, smoothedBassDecay;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedLowCut, smoothedHighCut;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedWidth, smoothedMix, smoothedOutputGain, smoothedBypassGain;
    double currentSampleRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimplePlateAudioProcessor)
};
