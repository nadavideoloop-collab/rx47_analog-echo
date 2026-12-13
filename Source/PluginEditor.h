#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "RadioLookAndFeel.h"

//==============================================================================
// Meter / dial components (all drawn in code – no bitmaps)
//==============================================================================
class DelayDial : public juce::Component
{
public:
    void setState (float knobPos, bool syncOn);
    void paint (juce::Graphics&) override;
private:
    float needle = -1.0f, target = 0.6f;
    bool sync = false;
};

class VUMeter : public juce::Component
{
public:
    void setLevel (float linearPeak);
    void paint (juce::Graphics&) override;
private:
    float pos = 0.0f, vel = 0.0f, targetPos = 0.0f;
};

class RoundMeter : public juce::Component
{
public:
    void setLevel (float linearPeak);
    void paint (juce::Graphics&) override;
private:
    float pos = 0.0f;
};

class TimeWindow : public juce::Component
{
public:
    void setText (const juce::String& t) { if (t != text) { text = t; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    juce::String text;
};

class PilotLamp : public juce::Component
{
public:
    void setGlow (float g);
    void paint (juce::Graphics&) override;
private:
    float glow = 0.0f;
};

//==============================================================================
// Knob that only reacts to clicks inside its circle (so neighbours can overlap)
class RoundSlider : public juce::Slider
{
public:
    bool hitTest (int x, int y) override
    {
        const auto c = getLocalBounds().toFloat().getCentre();
        const float r = (float) juce::jmin (getWidth(), getHeight()) * 0.5f;
        return c.getDistanceFrom ({ (float) x, (float) y }) <= r * 0.92f;
    }
};

//==============================================================================
class RadioPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1000, H = 580;

    explicit RadioPanel (RX47AudioProcessor&);
    ~RadioPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override {}

private:
    void timerCallback() override;
    void renderBackground (juce::Graphics&);
    void setupKnob (juce::Slider&, const char* paramID, const char* style, juce::Point<int> centre, int size);
    void setupToggle (juce::ToggleButton&, const char* paramID, juce::Point<int> centre);

    RX47AudioProcessor& proc;
    RadioLookAndFeel lnf;

    RoundSlider timeK, fbK, toneK, modK, ageK, mixK, chRateK, chDepthK, chMixK, driveK, outK;
    juce::ToggleButton syncT, pingT, chorusT, satT;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAtt;

    DelayDial dial;
    VUMeter vu;
    RoundMeter inMeter;
    TimeWindow timeWindow;
    PilotLamp lamp;

    juce::Image bgCache;
    float bgScale = 0.0f;
};

//==============================================================================
class RX47AudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit RX47AudioProcessorEditor (RX47AudioProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff2a2a27)); }

    RadioPanel& getPanel() { return panel; }

private:
    RadioPanel panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RX47AudioProcessorEditor)
};
