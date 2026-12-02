#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Dattorro-type plate reverb, scaled from the paper's 29761 Hz
// reference rate. Algorithm reference:
//   J. Dattorro, "Effect Design, Part 1: Reverberator and Other Filters",
//   Journal of the Audio Engineering Society, Vol. 45, Issue 9,
//   pp. 660-684, September 1997.
// This is an original implementation written from the published topology;
// no text, figures or code from the paper are reproduced.
//
// Structure:
//   input -> one-pole lowpass -> 4 series diffusion allpasses
//         -> cross-coupled tank:
//              branch A: modulated AP(672) -> delay(4453) -> static AP(1800)
//                        -> delay(3720) -> damping/bass feedback filter -+
//              branch B: modulated AP(908) -> delay(4217) -> static AP(2656)
//                        -> delay(3163) -> damping/bass feedback filter -+
//            each branch's feedback output feeds the OTHER branch's input,
//            together with the diffused input signal.
//   Stereo outputs are sums of taps on the four tank delays (decorrelated
//   offsets per side), which is what makes the plate dense from the start.
//
// Decay sets the per-loop feedback gain of each branch from its own loop
// length so the -60 dB time matches the requested seconds. Damping is a
// one-pole lowpass in each feedback path (high frequencies decay faster,
// and longer decays darken naturally). Bass Decay scales the -60 dB time
// of the low band (< ~250 Hz) only. Modulation is internal only and very
// small (a few samples of excursion at sub-audio LFO rates), well below
// audible pitch movement, as on the hardware there is no modulation knob.
class DattorroPlate
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate > 0.0 ? sampleRate : 44100.0;
        const double scale = fs / 29761.0;
        auto scaled = [scale] (double baseSamples)
        {
            return std::max (1, (int) std::lround (baseSamples * scale));
        };

        inAP1.prepare (scaled (142));
        inAP2.prepare (scaled (107));
        inAP3.prepare (scaled (379));
        inAP4.prepare (scaled (277));

        modAPA.prepare (scaled (672));
        delayA1.prepare (scaled (4453));
        apA.prepare (scaled (1800));
        delayA2.prepare (scaled (3720));

        modAPB.prepare (scaled (908));
        delayB1.prepare (scaled (4217));
        apB.prepare (scaled (2656));
        delayB2.prepare (scaled (3163));

        loopSamplesA = scaled (672 + 4453 + 1800 + 3720);
        loopSamplesB = scaled (908 + 4217 + 2656 + 3163);

        modDepthSamples = (float) (3.0 * scale);
        reset();
        updateParameters (decaySeconds, dampingHz, bassDecay);
    }

    void reset()
    {
        inAP1.reset(); inAP2.reset(); inAP3.reset(); inAP4.reset();
        modAPA.reset(); delayA1.reset(); apA.reset(); delayA2.reset();
        modAPB.reset(); delayB1.reset(); apB.reset(); delayB2.reset();
        inputLpState = 0.0f;
        dampStateA = dampStateB = 0.0f;
        bassStateA = bassStateB = 0.0f;
        feedbackA = feedbackB = 0.0f;
        lfoPhaseA = 0.0f;
        lfoPhaseB = 0.25f; // quarter-cycle offset between branches
    }

    // Called once per block from the processor (values already smoothed).
    void updateParameters (float newDecaySeconds, float newDampingHz, float newBassDecay)
    {
        decaySeconds = std::clamp (newDecaySeconds, 0.3f, 6.0f);
        dampingHz    = std::clamp (newDampingHz, 2000.0f, 16000.0f);
        bassDecay    = std::clamp (newBassDecay, 0.5f, 1.5f);

        const double loopTimeA = loopSamplesA / fs;
        const double loopTimeB = loopSamplesB / fs;
        gainA     = loopGain (loopTimeA, decaySeconds);
        gainB     = loopGain (loopTimeB, decaySeconds);
        gainBassA = loopGain (loopTimeA, decaySeconds * bassDecay);
        gainBassB = loopGain (loopTimeB, decaySeconds * bassDecay);

        dampCoeff = 1.0f - std::exp (-2.0f * pi * dampingHz / (float) fs);
        bassCoeff = 1.0f - std::exp (-2.0f * pi * 250.0f / (float) fs);
        // Gentle fixed input lowpass (~10 kHz at the reference rate).
        inputLpCoeff = 1.0f - std::exp (-2.0f * pi * 10000.0f / (float) fs);
    }

    // One sample of the (mono-summed) input in, stereo wet out.
    inline void process (float input, float& outL, float& outR)
    {
        // Input bandwidth limiting + diffusion.
        inputLpState += inputLpCoeff * (input - inputLpState);
        float diffused = inputLpState;
        diffused = inAP1.process (diffused, 0.75f);
        diffused = inAP2.process (diffused, 0.75f);
        diffused = inAP3.process (diffused, 0.625f);
        diffused = inAP4.process (diffused, 0.625f);

        // Stereo taps from the current tank delay contents.
        outL = tapsLeft();
        outR = tapsRight();

        // Advance LFOs (sub-audio, tiny excursion: no audible pitch shift).
        lfoPhaseA += 0.13f / (float) fs;
        if (lfoPhaseA >= 1.0f) lfoPhaseA -= 1.0f;
        lfoPhaseB += 0.19f / (float) fs;
        if (lfoPhaseB >= 1.0f) lfoPhaseB -= 1.0f;
        const float modA = modDepthSamples * std::sin (2.0f * pi * lfoPhaseA);
        const float modB = modDepthSamples * std::sin (2.0f * pi * lfoPhaseB);

        // Branch A (fed by branch B's feedback from the previous sample).
        float a = modAPA.processModulated (diffused + feedbackB, 0.7f, modA);
        a = delayA1.process (a);
        a = apA.process (a, 0.5f);
        a = delayA2.process (a);
        feedbackA = feedbackFilter (a, dampStateA, bassStateA, gainA, gainBassA);

        // Branch B (fed by branch A's fresh feedback, as in the paper's
        // cross-coupled tank).
        float b = modAPB.processModulated (diffused + feedbackA, 0.7f, modB);
        b = delayB1.process (b);
        b = apB.process (b, 0.5f);
        b = delayB2.process (b);
        feedbackB = feedbackFilter (b, dampStateB, bassStateB, gainB, gainBassB);
    }

private:
    static constexpr float pi = 3.14159265358979323846f;

    static float loopGain (double loopTimeSeconds, double decaySeconds)
    {
        // Gain per loop pass for a -60 dB decay in decaySeconds.
        return (float) std::pow (10.0, -3.0 * loopTimeSeconds / decaySeconds);
    }

    // Damping lowpass, then low band gets the Bass Decay gain and the rest
    // gets the normal loop gain. With bassDecay == 1 this reduces to
    // damped signal * gain.
    float feedbackFilter (float x, float& dampState, float& bassState,
                          float gain, float gainBass) const
    {
        dampState += dampCoeff * (x - dampState);
        const float damped = dampState;
        bassState += bassCoeff * (damped - bassState);
        const float low  = bassState;
        const float high = damped - low;
        return low * gainBass + high * gain;
    }

    float tapsLeft() const
    {
        float acc = 0.0f;
        acc += 0.6f * delayA1.tap (0.06f);
        acc += 0.6f * delayA1.tap (0.62f);
        acc -= 0.6f * delayA2.tap (0.28f);
        acc += 0.6f * delayB1.tap (0.34f);
        acc -= 0.6f * delayB1.tap (0.86f);
        acc += 0.6f * delayB2.tap (0.52f);
        return acc * 0.30f;
    }

    float tapsRight() const
    {
        float acc = 0.0f;
        acc += 0.6f * delayB1.tap (0.06f);
        acc += 0.6f * delayB1.tap (0.62f);
        acc -= 0.6f * delayB2.tap (0.28f);
        acc += 0.6f * delayA1.tap (0.34f);
        acc -= 0.6f * delayA1.tap (0.86f);
        acc += 0.6f * delayA2.tap (0.52f);
        return acc * 0.30f;
    }

    // Circular-buffer delay line with integer and interpolated reads.
    struct DelayLine
    {
        void prepare (int lengthSamples)
        {
            len = std::max (1, lengthSamples);
            buffer.assign ((size_t) len + 4, 0.0f);
            writePos = 0;
        }
        void reset() { std::fill (buffer.begin(), buffer.end(), 0.0f); }
        int length() const { return len; }

        inline void push (float x)
        {
            buffer[(size_t) writePos] = x;
            writePos = (writePos + 1) % len;
        }
        // Sample delayed by d samples (d may be fractional; linear interp).
        inline float read (float d) const
        {
            const int d0 = (int) std::floor (d);
            const float frac = d - (float) d0;
            const float s0 = readInt (d0);
            if (frac <= 0.0f) return s0;
            return s0 + frac * (readInt (d0 + 1) - s0);
        }
        inline float readInt (int d) const
        {
            int idx = (writePos - 1 - d) % len;
            if (idx < 0) idx += len;
            return buffer[(size_t) idx];
        }
        // Tap at a fraction (0..1) of the full delay length.
        inline float tap (float fraction) const
        {
            return readInt ((int) ((float) len * fraction));
        }
        // Series delay element: returns input delayed by the full length.
        inline float process (float x)
        {
            const float out = readInt (len - 1);
            push (x);
            return out;
        }

        std::vector<float> buffer;
        int len = 1;
        int writePos = 0;
    };

    // Schroeder allpass built on one delay line:
    //   y[n] = g*x[n] + v[n-D],  v[n] = x[n] - g*y[n]
    // (H(z) = (g + z^-D) / (1 + g z^-D), an allpass for |g| < 1.)
    struct Allpass
    {
        void prepare (int lengthSamples) { line.prepare (lengthSamples); }
        void reset() { line.reset(); }
        inline float process (float x, float g)
        {
            const float delayed = line.readInt (line.length() - 1);
            const float y = g * x + delayed;
            line.push (x - g * y);
            return y;
        }
        inline float processModulated (float x, float g, float modSamples)
        {
            const float d = std::clamp ((float) line.length() - 1.0f + modSamples,
                                        1.0f, (float) line.length() - 1.0f);
            const float delayed = line.read (d);
            const float y = g * x + delayed;
            line.push (x - g * y);
            return y;
        }
        DelayLine line;
    };

    double fs = 44100.0;
    float decaySeconds = 2.0f, dampingHz = 8000.0f, bassDecay = 1.0f;
    float gainA = 0.5f, gainB = 0.5f, gainBassA = 0.5f, gainBassB = 0.5f;
    float dampCoeff = 0.5f, bassCoeff = 0.03f, inputLpCoeff = 0.8f;
    int loopSamplesA = 10645, loopSamplesB = 10944;
    float modDepthSamples = 3.0f;

    Allpass inAP1, inAP2, inAP3, inAP4;
    Allpass modAPA, apA, modAPB, apB;
    DelayLine delayA1, delayA2, delayB1, delayB2;

    float inputLpState = 0.0f;
    float dampStateA = 0.0f, dampStateB = 0.0f;
    float bassStateA = 0.0f, bassStateB = 0.0f;
    float feedbackA = 0.0f, feedbackB = 0.0f;
    float lfoPhaseA = 0.0f, lfoPhaseB = 0.25f;
};
