#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

//==============================================================================
float RX47AudioProcessor::timeKnobToMs (float x)
{
    // 20 ms .. 1500 ms, exponential like a real BBD clock pot
    return 20.0f * std::pow (75.0f, juce::jlimit (0.0f, 1.0f, x));
}

const juce::StringArray& RX47AudioProcessor::syncDivisionNames()
{
    static const juce::StringArray names { "1/32", "1/16T", "1/16", "1/16D", "1/8T", "1/8", "1/8D",
                                           "1/4T", "1/4", "1/4D", "1/2T", "1/2", "1/2D", "1/1" };
    return names;
}

float RX47AudioProcessor::syncDivisionBeats (int i)
{
    static const float beats[] = { 0.125f, 0.25f * 2.0f / 3.0f, 0.25f, 0.375f, 1.0f / 3.0f, 0.5f, 0.75f,
                                   2.0f / 3.0f, 1.0f, 1.5f, 4.0f / 3.0f, 2.0f, 3.0f, 4.0f };
    return beats[juce::jlimit (0, 13, i)];
}

int RX47AudioProcessor::timeKnobToDivision (float x)
{
    return juce::jlimit (0, 13, (int) std::round (juce::jlimit (0.0f, 1.0f, x) * 13.0f));
}

//==============================================================================
APVTS::ParameterLayout RX47AudioProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto pct = [] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + " %"; };

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::time, 1 }, "Time",
        NormalisableRange<float> (0.0f, 1.0f), 0.6f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return String (roundToInt (timeKnobToMs (v))) + " ms"; })));

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::sync, 1 }, "Tempo Sync", false));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::feedback, 1 }, "Regeneration",
        NormalisableRange<float> (0.0f, 1.1f), 0.45f,
        AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::tone, 1 }, "Tone",
        NormalisableRange<float> (600.0f, 12000.0f, 0.0f, 0.35f), 3200.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String ((int) v) + " Hz"; })));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::mod, 1 }, "Wow & Flutter",
        NormalisableRange<float> (0.0f, 1.0f), 0.25f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::age, 1 }, "Age",
        NormalisableRange<float> (0.0f, 1.0f), 0.3f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::mix, 1 }, "Mix",
        NormalisableRange<float> (0.0f, 1.0f), 0.35f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::pingpong, 1 }, "Ping-Pong", false));

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::chorusOn, 1 }, "Chorus On", false));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::chRate, 1 }, "Chorus Rate",
        NormalisableRange<float> (0.1f, 6.0f, 0.0f, 0.5f), 0.7f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 2) + " Hz"; })));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::chDepth, 1 }, "Chorus Depth",
        NormalisableRange<float> (0.0f, 1.0f), 0.5f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::chMix, 1 }, "Chorus Mix",
        NormalisableRange<float> (0.0f, 1.0f), 0.5f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::satOn, 1 }, "Saturation On", false));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::drive, 1 }, "Drive",
        NormalisableRange<float> (0.0f, 1.0f), 0.35f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::output, 1 }, "Output",
        NormalisableRange<float> (-24.0f, 12.0f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));

    return { p.begin(), p.end() };
}

//==============================================================================
RX47AudioProcessor::RX47AudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "RX47", createLayout())
{
    pTime    = apvts.getRawParameterValue (ParamIDs::time);
    pSync    = apvts.getRawParameterValue (ParamIDs::sync);
    pFb      = apvts.getRawParameterValue (ParamIDs::feedback);
    pTone    = apvts.getRawParameterValue (ParamIDs::tone);
    pMod     = apvts.getRawParameterValue (ParamIDs::mod);
    pAge     = apvts.getRawParameterValue (ParamIDs::age);
    pMix     = apvts.getRawParameterValue (ParamIDs::mix);
    pPing    = apvts.getRawParameterValue (ParamIDs::pingpong);
    pChOn    = apvts.getRawParameterValue (ParamIDs::chorusOn);
    pChRate  = apvts.getRawParameterValue (ParamIDs::chRate);
    pChDepth = apvts.getRawParameterValue (ParamIDs::chDepth);
    pChMix   = apvts.getRawParameterValue (ParamIDs::chMix);
    pSatOn   = apvts.getRawParameterValue (ParamIDs::satOn);
    pDrive   = apvts.getRawParameterValue (ParamIDs::drive);
    pOut     = apvts.getRawParameterValue (ParamIDs::output);
}

bool RX47AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return in == out || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo());
}

void RX47AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    delay.prepare (sampleRate, 4000.0f);
    chorus.prepare (sampleRate);
    saturator.prepare (sampleRate, samplesPerBlock, 2);

    for (auto* s : { &mixSm, &outSm, &fbSm, &driveSm })
        s->reset (sampleRate, 0.03);
    mixSm.setCurrentAndTargetValue (pMix->load());
    outSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOut->load()));
    fbSm.setCurrentAndTargetValue (pFb->load());
    driveSm.setCurrentAndTargetValue (pDrive->load());
    inEnv = outEnv = echoEnv = 0.0f;
}

void RX47AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();

    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, n);
    // mono in -> stereo out: duplicate
    if (numIn == 1 && numOut > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    // ---- delay time (free or tempo-synced)
    float timeMs = timeKnobToMs (pTime->load());
    if (pSync->load() > 0.5f)
    {
        double bpm = 120.0;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto b = pos->getBpm())
                    bpm = *b;
        bpm = juce::jlimit (20.0, 400.0, bpm);
        timeMs = (float) (60000.0 / bpm) * syncDivisionBeats (timeKnobToDivision (pTime->load()));
    }
    timeMs = juce::jlimit (5.0f, 3950.0f, timeMs);

    rx47::AnalogDelay::Params dp;
    dp.timeMs   = timeMs;
    dp.toneHz   = pTone->load();
    dp.mod      = pMod->load();
    dp.age      = pAge->load();
    dp.pingPong = pPing->load() > 0.5f;

    mixSm.setTargetValue (pMix->load());
    fbSm.setTargetValue (pFb->load());
    outSm.setTargetValue (juce::Decibels::decibelsToGain (pOut->load()));
    driveSm.setTargetValue (pDrive->load());

    const bool chorusOn = pChOn->load() > 0.5f;
    chorus.setParams (pChRate->load(), pChDepth->load(), pChMix->load());

    float* L = buffer.getWritePointer (0);
    float* R = numOut > 1 ? buffer.getWritePointer (1) : nullptr;

    const float envRel = std::exp (-1.0f / (0.25f * (float) sr));
    float peakIn = 0, peakEcho = 0;

    // ---- per-sample: delay + chorus
    for (int i = 0; i < n; ++i)
    {
        if ((i & 31) == 0)
        {
            dp.feedback = fbSm.getNextValue();
            fbSm.skip (31);
            delay.setParams (dp);
        }

        const float inL = L[i];
        const float inR = R ? R[i] : inL;

        float wetL, wetR;
        delay.processFrame (inL, inR, wetL, wetR);

        const float m = mixSm.getNextValue();
        const float dryG = std::cos (m * juce::MathConstants<float>::halfPi);
        const float wetG = std::sin (m * juce::MathConstants<float>::halfPi) * 1.15f;

        float oL = inL * dryG + wetL * wetG;
        float oR = inR * dryG + wetR * wetG;

        if (chorusOn)
            chorus.processFrame (oL, oR);

        L[i] = oL;
        if (R) R[i] = oR;

        peakIn   = juce::jmax (peakIn, std::abs (inL), std::abs (inR));
        peakEcho = juce::jmax (peakEcho, std::abs (wetL), std::abs (wetR));
    }

    // ---- saturation (oversampled, block based)
    if (pSatOn->load() > 0.5f)
    {
        driveSm.skip (n);
        saturator.process (buffer, driveSm.getCurrentValue());
    }
    else
    {
        driveSm.skip (n);
    }

    // ---- output gain + metering
    float peakOut = 0;
    for (int i = 0; i < n; ++i)
    {
        const float g = outSm.getNextValue();
        L[i] *= g;
        if (R) R[i] *= g;
        peakOut = juce::jmax (peakOut, std::abs (L[i]), R ? std::abs (R[i]) : 0.0f);
    }

    const float blockRel = std::pow (envRel, (float) n);
    inEnv   = juce::jmax (peakIn,   inEnv   * blockRel);
    outEnv  = juce::jmax (peakOut,  outEnv  * blockRel);
    echoEnv = juce::jmax (peakEcho, echoEnv * blockRel);
    inputLevel.store (inEnv);
    outputLevel.store (outEnv);
    echoLevel.store (echoEnv);
    displayDelayMs.store (timeMs);
}

//==============================================================================
juce::AudioProcessorEditor* RX47AudioProcessor::createEditor()
{
    return new RX47AudioProcessorEditor (*this);
}

void RX47AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void RX47AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef RX47_TEST_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RX47AudioProcessor();
}
#endif
