#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <vector>
#include <array>

//==============================================================================
// Small helpers
//==============================================================================
namespace rx47
{
    // One-pole lowpass (6 dB/oct) – cheap, warm, analog-ish
    struct OnePoleLP
    {
        float a = 0.0f, z = 0.0f;
        void setCutoff (float hz, double sr)
        {
            hz = juce::jlimit (10.0f, (float) (sr * 0.45), hz);
            a = std::exp (-juce::MathConstants<float>::twoPi * hz / (float) sr);
        }
        float process (float x) { z = x + a * (z - x); return z; }
        void reset() { z = 0.0f; }
    };

    // One-pole highpass
    struct OnePoleHP
    {
        OnePoleLP lp;
        void setCutoff (float hz, double sr) { lp.setCutoff (hz, sr); }
        float process (float x) { return x - lp.process (x); }
        void reset() { lp.reset(); }
    };

    // 2-pole state-variable lowpass (12 dB/oct) – the "BBD anti-alias filter" character
    struct SVFLowpass
    {
        float g = 0, k = 1.2f, ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0;
        void setCutoff (float hz, double sr, float q = 0.62f)
        {
            hz = juce::jlimit (20.0f, (float) (sr * 0.45), hz);
            g = std::tan (juce::MathConstants<float>::pi * hz / (float) sr);
            k = 1.0f / q;
            a1 = 1.0f / (1.0f + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }
        float process (float v0)
        {
            const float v3 = v0 - ic2;
            const float v1 = a1 * ic1 + a2 * v3;
            const float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            return v2;
        }
        void reset() { ic1 = ic2 = 0.0f; }
    };

    // Fractional delay line with 4-point Hermite interpolation
    struct DelayLine
    {
        std::vector<float> buf;
        int size = 0, writePos = 0;

        void prepare (int maxSamples)
        {
            size = juce::nextPowerOfTwo (maxSamples + 8);
            buf.assign ((size_t) size, 0.0f);
            writePos = 0;
        }
        void reset() { std::fill (buf.begin(), buf.end(), 0.0f); writePos = 0; }

        void push (float x)
        {
            buf[(size_t) writePos] = x;
            writePos = (writePos + 1) & (size - 1);
        }

        // delay in samples, measured from the most recently pushed sample
        float read (float delaySamples) const
        {
            delaySamples = juce::jlimit (1.0f, (float) (size - 4), delaySamples);
            const float readPos = (float) writePos - 1.0f - delaySamples;
            const float fl = std::floor (readPos);
            const float t = readPos - fl;
            const int mask = size - 1;
            const int i1 = ((int) fl) & mask;
            const int i0 = (i1 - 1) & mask;
            const int i2 = (i1 + 1) & mask;
            const int i3 = (i1 + 2) & mask;
            const float y0 = buf[(size_t) i0], y1 = buf[(size_t) i1], y2 = buf[(size_t) i2], y3 = buf[(size_t) i3];
            const float c0 = y1;
            const float c1 = 0.5f * (y2 - y0);
            const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
            const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
            return ((c3 * t + c2) * t + c1) * t + c0;
        }
    };

    // Smooth soft clipper used inside the feedback loop (BBD / op-amp style)
    inline float softClip (float x)
    {
        // rational tanh approximation, smooth and cheap
        if (x > 3.0f)  return 1.0f;
        if (x < -3.0f) return -1.0f;
        const float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    // Tiny fast PRNG for hiss / flutter jitter
    struct Noise
    {
        uint32_t s = 22222u;
        float next() { s = s * 1664525u + 1013904223u; return (float) (int32_t) s * (1.0f / 2147483648.0f); }
    };

    //==========================================================================
    // Analog (BBD-style) stereo delay
    //==========================================================================
    class AnalogDelay
    {
    public:
        struct Params
        {
            float timeMs = 350.0f;   // target delay time
            float feedback = 0.4f;   // 0 .. 1.1  (above 1 = runaway, softly limited)
            float toneHz = 3500.0f;  // feedback-loop lowpass
            float mod = 0.2f;        // wow & flutter 0..1
            float age = 0.3f;        // BBD wear: darker, hissier, grittier 0..1
            bool pingPong = false;
        };

        void prepare (double sampleRate, float maxDelayMs)
        {
            sr = sampleRate;
            const int maxSamps = (int) std::ceil (sr * (maxDelayMs + 60.0f) / 1000.0);
            for (auto& d : lines) d.prepare (maxSamps);
            // smoothing of the delay time: ~ 120 ms -> "tape-like" pitch glide when turning TIME
            timeSmoothCoef = (float) std::exp (-1.0 / (0.12 * sr));
            reset();
        }

        void reset()
        {
            for (auto& d : lines) d.reset();
            for (auto& f : loopLP) f.reset();
            for (auto& f : loopHP) f.reset();
            for (auto& f : bbdLP) f.reset();
            for (auto& f : fbState) f = 0.0f;
            currentDelay = -1.0f;
            wowPhase = flutterPhase = 0.0f;
            jitter = 0.0f;
        }

        void setParams (const Params& p)
        {
            params = p;
            // Age darkens the BBD filter and the loop
            const float ageDark = 1.0f - 0.55f * p.age;
            for (auto& f : loopLP) f.setCutoff (p.toneHz * ageDark, sr);
            for (auto& f : loopHP) f.setCutoff (60.0f + 120.0f * p.age, sr);
            // longer delay -> lower BBD clock -> darker (that's how real bucket brigades behave)
            const float clockDark = juce::jmap (juce::jlimit (0.0f, 1.0f, p.timeMs / 1200.0f), 1.0f, 0.55f);
            for (auto& f : bbdLP) f.setCutoff (9000.0f * clockDark * ageDark, sr, 0.7f);
        }

        // in/out are stereo sample frames, out receives the WET signal only
        void processFrame (float inL, float inR, float& wetL, float& wetR)
        {
            const float target = params.timeMs * 0.001f * (float) sr;
            if (currentDelay < 0.0f) currentDelay = target;
            currentDelay = target + timeSmoothCoef * (currentDelay - target);

            // wow (slow) + flutter (fast) + random drift
            const float invSr = 1.0f / (float) sr;
            wowPhase += 0.55f * invSr;      if (wowPhase >= 1.0f) wowPhase -= 1.0f;
            flutterPhase += 6.3f * invSr;   if (flutterPhase >= 1.0f) flutterPhase -= 1.0f;
            jitter += 0.0008f * (noise.next() - jitter);

            const float modMs = params.mod * (2.2f * std::sin (juce::MathConstants<float>::twoPi * wowPhase)
                                            + 0.35f * std::sin (juce::MathConstants<float>::twoPi * flutterPhase)
                                            + 40.0f * jitter);
            const float modSamps = modMs * 0.001f * (float) sr;

            // slight stereo offset of the modulation for width
            const float dL = currentDelay + modSamps;
            const float dR = currentDelay + modSamps * 0.85f + 0.0007f * (float) sr * params.mod;

            float rL = lines[0].read (dL);
            float rR = lines[1].read (dR);

            // BBD output reconstruction filter
            rL = bbdLP[0].process (rL);
            rR = bbdLP[1].process (rR);

            // hiss from worn BBD chips
            const float hiss = params.age * 0.0025f;
            rL += hiss * noise.next();
            rR += hiss * noise.next();

            wetL = rL;
            wetR = rR;

            // feedback conditioning: tone LP -> HP -> soft saturation
            const float grit = 1.0f + 1.5f * params.age;
            float fbL = softClip (loopHP[0].process (loopLP[0].process (rL)) * grit) / grit;
            float fbR = softClip (loopHP[1].process (loopLP[1].process (rR)) * grit) / grit;
            fbL *= params.feedback;
            fbR *= params.feedback;

            // input compander-ish softness
            const float inGain = 0.9f;
            if (params.pingPong)
            {
                const float mono = 0.5f * (inL + inR) * inGain;
                lines[0].push (softClip (mono + fbR));
                lines[1].push (softClip (fbL));
            }
            else
            {
                lines[0].push (softClip (inL * inGain + fbL));
                lines[1].push (softClip (inR * inGain + fbR));
            }
        }

        float getCurrentDelayMs() const { return currentDelay < 0.0f ? params.timeMs : currentDelay * 1000.0f / (float) sr; }

    private:
        double sr = 44100.0;
        Params params;
        std::array<DelayLine, 2> lines;
        std::array<OnePoleLP, 2> loopLP;
        std::array<OnePoleHP, 2> loopHP;
        std::array<SVFLowpass, 2> bbdLP;
        std::array<float, 2> fbState { 0.0f, 0.0f };
        float currentDelay = -1.0f, timeSmoothCoef = 0.999f;
        float wowPhase = 0.0f, flutterPhase = 0.0f, jitter = 0.0f;
        Noise noise;
    };

    //==========================================================================
    // Vintage stereo chorus (BBD-ensemble style, two LFOs in quadrature)
    //==========================================================================
    class VintageChorus
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate;
            for (auto& d : lines) d.prepare ((int) (sr * 0.05));
            for (auto& f : tone) f.setCutoff (7000.0f, sr, 0.7f);
            reset();
        }
        void reset()
        {
            for (auto& d : lines) d.reset();
            for (auto& f : tone) f.reset();
            phase = 0.0f;
        }
        void setParams (float rateHz, float depth01, float mix01)
        {
            rate = rateHz; depth = depth01; mix = mix01;
        }
        void processFrame (float& l, float& r)
        {
            phase += rate / (float) sr;
            if (phase >= 1.0f) phase -= 1.0f;
            // triangle-ish (smoothed) LFOs like a classic analog chorus
            auto tri = [] (float p) { float t = 4.0f * std::abs (p - std::floor (p + 0.5f)) - 1.0f; return t * (1.5f - 0.5f * t * t); };
            const float lfoL = tri (phase);
            const float lfoR = tri (phase + 0.25f);

            const float baseMs = 7.0f, depthMs = 0.3f + 5.5f * depth;
            const float dL = (baseMs + depthMs * 0.5f * (1.0f + lfoL)) * 0.001f * (float) sr;
            const float dR = (baseMs + depthMs * 0.5f * (1.0f + lfoR)) * 0.001f * (float) sr;

            lines[0].push (l);
            lines[1].push (r);
            const float wL = tone[0].process (lines[0].read (dL));
            const float wR = tone[1].process (lines[1].read (dR));

            const float dry = std::cos (mix * juce::MathConstants<float>::halfPi * 0.9f);
            const float wet = std::sin (mix * juce::MathConstants<float>::halfPi * 0.9f);
            l = l * dry + wL * wet;
            r = r * dry + wR * wet;
        }
    private:
        double sr = 44100.0;
        std::array<DelayLine, 2> lines;
        std::array<SVFLowpass, 2> tone;
        float phase = 0.0f, rate = 0.8f, depth = 0.5f, mix = 0.5f;
    };

    //==========================================================================
    // Tube-style asymmetric saturation (runs 2x oversampled)
    //==========================================================================
    class TubeSaturator
    {
    public:
        void prepare (double sampleRate, int maxBlock, int numChannels)
        {
            oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
                (size_t) numChannels, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
            oversampler->initProcessing ((size_t) maxBlock);
            for (auto& f : dcBlock) f.setCutoff (10.0f, sampleRate * 2.0);
            for (auto& f : warmth) f.setCutoff (12000.0f, sampleRate * 2.0, 0.6f);
            reset();
        }
        void reset()
        {
            if (oversampler) oversampler->reset();
            for (auto& f : dcBlock) f.reset();
            for (auto& f : warmth) f.reset();
        }
        float getLatency() const { return oversampler ? oversampler->getLatencyInSamples() : 0.0f; }

        // drive 0..1
        void process (juce::AudioBuffer<float>& buffer, float drive01)
        {
            juce::dsp::AudioBlock<float> block (buffer);
            auto up = oversampler->processSamplesUp (block);

            const float driveGain = juce::Decibels::decibelsToGain (drive01 * 24.0f);
            const float bias = 0.18f;                               // asymmetry -> even harmonics
            const float biasOut = std::tanh (bias);
            // rough loudness compensation so turning DRIVE doesn't just get louder
            const float makeup = 1.0f / (0.6f + 0.4f * std::sqrt (driveGain));

            for (size_t ch = 0; ch < up.getNumChannels(); ++ch)
            {
                auto* d = up.getChannelPointer (ch);
                auto& dc = dcBlock[juce::jmin ((size_t) 1, ch)];
                auto& lp = warmth[juce::jmin ((size_t) 1, ch)];
                for (size_t i = 0; i < up.getNumSamples(); ++i)
                {
                    const float x = d[i] * driveGain;
                    float y = std::tanh (x + bias) - biasOut;        // triode-ish curve
                    y = dc.process (y);
                    y = lp.process (y);
                    d[i] = y * makeup;
                }
            }
            oversampler->processSamplesDown (block);
        }
    private:
        std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
        std::array<OnePoleHP, 2> dcBlock;
        std::array<SVFLowpass, 2> warmth;
    };
}
