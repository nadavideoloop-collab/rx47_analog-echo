#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace RadioColours
{
    const juce::Colour panel      { 0xff767b6e };   // grey-green crackle enamel
    const juce::Colour panelDark  { 0xff5d6256 };
    const juce::Colour frame      { 0xff3a3a36 };
    const juce::Colour ink        { 0xffece7d6 };   // silk-screen cream lettering
    const juce::Colour dialPaper  { 0xffeee7d2 };
    const juce::Colour dialInk    { 0xff1d1b17 };
    const juce::Colour bakelite   { 0xff121212 };
    const juce::Colour amber      { 0xffffb648 };
    const juce::Colour needleRed  { 0xffa8321f };
}

class RadioLookAndFeel : public juce::LookAndFeel_V4
{
public:
    RadioLookAndFeel();

    static juce::Font labelFont (float height, float tracking = 0.06f);
    static juce::Typeface::Ptr getTypeface();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;

    // popup value bubble while dragging a knob
    juce::Font getSliderPopupFont (juce::Slider&) override { return labelFont (15.0f, 0.02f); }
    int getSliderPopupPlacement (juce::Slider&) override { return juce::BubbleComponent::above; }
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>& tip,
                     const juce::Rectangle<float>& body) override;

    // knob drawing, usable without a slider
    static void drawBakeliteKnob (juce::Graphics&, juce::Point<float> c, float r, float angle, bool large);
    static void drawScaleRing (juce::Graphics&, juce::Point<float> c, float innerR, float outerR,
                               float startAngle, float endAngle, int numLabels, bool small);
    static void drawScrew (juce::Graphics&, juce::Point<float> c, float r, float slotAngle);
};
