// Headless DSP sanity test for Simple Plate.
// Renders an impulse through the processor at several Decay settings and
// checks: output is finite, peak is bounded (no runaway feedback), the
// -60 dB tail time grows with Decay and is in a plausible range, stereo
// channels differ (decorrelated taps), and bypass passes dry through.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
void setParam (SimplePlateAudioProcessor& proc, const char* id, float plainValue)
{
    if (auto* param = proc.getValueTreeState().getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

struct RenderResult
{
    double peak = 0.0;
    double tailMinus60dB = -1.0; // seconds after impulse, -1 = never reached
    double stereoDiffRms = 0.0;
    double outputRms = 0.0; // RMS of the output over the whole render
    bool finite = true;
};

RenderResult renderImpulse (float decaySeconds, bool bypass)
{
    SimplePlateAudioProcessor proc;
    proc.prepareToPlay (48000.0, 512);
    setParam (proc, SimplePlateAudioProcessor::mixParameterID, 100.0f);
    setParam (proc, SimplePlateAudioProcessor::preDelayParameterID, 0.0f);
    setParam (proc, SimplePlateAudioProcessor::decayParameterID, decaySeconds);
    if (bypass)
        setParam (proc, SimplePlateAudioProcessor::bypassParameterID, 1.0f);

    const int blockSize = 512;
    const double seconds = 10.0;
    const int numBlocks = (int) (seconds * 48000.0 / blockSize);
    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;

    std::vector<double> windowRms; // per 50 ms
    const int windowBlocks = (int) (0.05 * 48000.0 / blockSize); // ~4.7 -> use sample count instead
    juce::ignoreUnused (windowBlocks);
    double windowSum = 0.0;
    int windowCount = 0;
    const int windowSamples = 2400; // 50 ms at 48 kHz
    int sampleInWindow = 0;

    RenderResult result;
    double diffSum = 0.0;
    double outSum = 0.0;
    long long totalSamples = 0;
    bool impulseDone = false;

    for (int b = 0; b < numBlocks; ++b)
    {
        buffer.clear();
        if (! impulseDone && b >= 10) // 5120 samples of silence first (~107 ms)
        {
            buffer.setSample (0, 0, 1.0f);
            buffer.setSample (1, 0, 1.0f);
            impulseDone = true;
        }
        proc.processBlock (buffer, midi);
        for (int n = 0; n < blockSize; ++n)
        {
            const float l = buffer.getSample (0, n);
            const float r = buffer.getSample (1, n);
            if (! std::isfinite (l) || ! std::isfinite (r)) result.finite = false;
            result.peak = std::max (result.peak, (double) std::max (std::abs (l), std::abs (r)));
            const double e = 0.5 * ((double) l * l + (double) r * r);
            windowSum += e;
            outSum += e;
            diffSum += (double) (l - r) * (l - r);
            ++totalSamples;
            if (++sampleInWindow >= windowSamples)
            {
                windowRms.push_back (std::sqrt (windowSum / windowSamples));
                windowSum = 0.0;
                sampleInWindow = 0;
                ++windowCount;
            }
        }
    }
    result.stereoDiffRms = std::sqrt (diffSum / (double) std::max<long long> (1, totalSamples));
    result.outputRms = std::sqrt (outSum / (double) std::max<long long> (1, totalSamples));

    // Peak window RMS, then first window after it that falls below -60 dB.
    double peakRms = 0.0;
    int peakIdx = 0;
    for (int i = 0; i < (int) windowRms.size(); ++i)
        if (windowRms[(size_t) i] > peakRms) { peakRms = windowRms[(size_t) i]; peakIdx = i; }
    const double threshold = peakRms * 0.001; // -60 dB
    for (int i = peakIdx + 1; i < (int) windowRms.size(); ++i)
    {
        if (windowRms[(size_t) i] < threshold)
        {
            // Window i starts at impulse time + (i - 10 blocks worth)...
            // Windows are counted from render start; impulse was in block 10
            // (~0.107 s in), i.e. around window 2. Report relative to the
            // peak window, which is good enough for a sanity check.
            result.tailMinus60dB = (i - peakIdx) * 0.05;
            break;
        }
    }
    proc.releaseResources();
    return result;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    int failures = 0;
    auto check = [&failures] (bool ok, const char* what)
    {
        std::printf ("%s: %s\n", ok ? "PASS" : "FAIL", what);
        if (! ok) ++failures;
    };

    auto shortDecay = renderImpulse (0.5f, false);
    std::printf ("Decay 0.5s: peak=%.3f tail-60dB=%.2fs diffRMS=%.4f finite=%d\n",
                 shortDecay.peak, shortDecay.tailMinus60dB, shortDecay.stereoDiffRms, (int) shortDecay.finite);
    auto midDecay = renderImpulse (2.0f, false);
    std::printf ("Decay 2.0s: peak=%.3f tail-60dB=%.2fs diffRMS=%.4f outRMS=%.4f diff/out=%.2f finite=%d\n",
                 midDecay.peak, midDecay.tailMinus60dB, midDecay.stereoDiffRms, midDecay.outputRms,
                 midDecay.outputRms > 0.0 ? midDecay.stereoDiffRms / midDecay.outputRms : 0.0,
                 (int) midDecay.finite);
    auto longDecay = renderImpulse (4.0f, false);
    std::printf ("Decay 4.0s: peak=%.3f tail-60dB=%.2fs diffRMS=%.4f finite=%d\n",
                 longDecay.peak, longDecay.tailMinus60dB, longDecay.stereoDiffRms, (int) longDecay.finite);

    check (shortDecay.finite && midDecay.finite && longDecay.finite, "all samples finite (no NaN/inf)");
    check (shortDecay.peak > 0.01 && shortDecay.peak < 4.0, "short decay peak audible and bounded");
    check (midDecay.peak > 0.01 && midDecay.peak < 4.0, "mid decay peak audible and bounded");
    check (longDecay.peak > 0.01 && longDecay.peak < 4.0, "long decay peak audible and bounded");
    check (shortDecay.tailMinus60dB > 0.1 && shortDecay.tailMinus60dB < 1.5, "Decay 0.5 tail roughly 0.5 s");
    check (midDecay.tailMinus60dB > 1.0 && midDecay.tailMinus60dB < 3.5, "Decay 2.0 tail roughly 2 s");
    check (longDecay.tailMinus60dB > 2.5 && longDecay.tailMinus60dB < 7.0, "Decay 4.0 tail roughly 4 s");
    check (shortDecay.tailMinus60dB < midDecay.tailMinus60dB
           && midDecay.tailMinus60dB < longDecay.tailMinus60dB, "tail length follows Decay");
    // Decorrelation is judged relative to the output level: for two
    // uncorrelated equal-power channels diffRMS / channelRMS is ~1.41,
    // for identical (mono) channels it is 0. An absolute threshold is
    // meaningless here because the wet level of a single-sample impulse
    // is low and most of the render is silence.
    check (midDecay.outputRms > 0.0 && midDecay.stereoDiffRms > 0.5 * midDecay.outputRms,
           "stereo output decorrelated (diff RMS > 0.5 x output RMS)");

    auto bypassed = renderImpulse (2.0f, true);
    std::printf ("Bypass: peak=%.3f tail-60dB=%.2fs\n", bypassed.peak, bypassed.tailMinus60dB);
    check (bypassed.finite && bypassed.peak > 0.9 && bypassed.peak < 1.1, "bypass passes the dry impulse at unity");
    check (bypassed.tailMinus60dB >= 0.0 && bypassed.tailMinus60dB < 0.3, "bypass has no reverb tail");

    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d TEST(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
