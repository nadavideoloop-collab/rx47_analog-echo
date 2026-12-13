#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "EchoDSP.h"

namespace ParamIDs
{
    inline constexpr const char* time      = "time";
    inline constexpr const char* sync      = "sync";
    inline constexpr const char* feedback  = "feedback";
    inline constexpr const char* tone      = "tone";
    inline constexpr const char* mod       = "mod";
    inline constexpr const char* age       = "age";
    inline constexpr const char* mix       = "mix";
    inline constexpr const char* pingpong  = "pingpong";
    inline constexpr const char* chorusOn  = "chorusOn";
    inline constexpr const char* chRate    = "chorusRate";
    inline constexpr const char* chDepth   = "chorusDepth";
    inline constexpr const char* chMix     = "chorusMix";
    inline constexpr const char* satOn     = "satOn";
    inline constexpr const char* drive     = "drive";
    inline constexpr const char* output    = "output";
}

class RX47AudioProcessor : public juce::AudioProcessor
{
public:
    RX47AudioProcessor();
    ~RX47AudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "RX-47 Analog Echo"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Time knob helpers (shared with the UI)
    static float timeKnobToMs (float norm01);
    static const juce::StringArray& syncDivisionNames();
    static float syncDivisionBeats (int index);
    static int  timeKnobToDivision (float norm01);

    juce::AudioProcessorValueTreeState apvts;

    // metering (read by the UI thread)
    std::atomic<float> inputLevel { 0.0f }, outputLevel { 0.0f }, echoLevel { 0.0f };
    std::atomic<float> displayDelayMs { 350.0f };

private:
    rx47::AnalogDelay delay;
    rx47::VintageChorus chorus;
    rx47::TubeSaturator saturator;

    juce::SmoothedValue<float> mixSm, outSm, fbSm, driveSm;
    double sr = 44100.0;
    float inEnv = 0, outEnv = 0, echoEnv = 0;

    std::atomic<float>* pTime{}; std::atomic<float>* pSync{}; std::atomic<float>* pFb{};
    std::atomic<float>* pTone{}; std::atomic<float>* pMod{}; std::atomic<float>* pAge{};
    std::atomic<float>* pMix{}; std::atomic<float>* pPing{}; std::atomic<float>* pChOn{};
    std::atomic<float>* pChRate{}; std::atomic<float>* pChDepth{}; std::atomic<float>* pChMix{};
    std::atomic<float>* pSatOn{}; std::atomic<float>* pDrive{}; std::atomic<float>* pOut{};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RX47AudioProcessor)
};
