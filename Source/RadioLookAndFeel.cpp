#include "RadioLookAndFeel.h"
#include "BinaryData.h"

using namespace juce;

Typeface::Ptr RadioLookAndFeel::getTypeface()
{
    static Typeface::Ptr tf = Typeface::createSystemTypefaceFor (BinaryData::Oswald_ttf, BinaryData::Oswald_ttfSize);
    return tf;
}

Font RadioLookAndFeel::labelFont (float height, float tracking)
{
    return Font (FontOptions (getTypeface()).withHeight (height).withKerningFactor (tracking));
}

RadioLookAndFeel::RadioLookAndFeel()
{
    setDefaultSansSerifTypeface (getTypeface());
    setColour (TooltipWindow::backgroundColourId, RadioColours::dialPaper);
    setColour (TooltipWindow::textColourId, RadioColours::dialInk);
}

//==============================================================================
void RadioLookAndFeel::drawScrew (Graphics& g, Point<float> c, float r, float slotAngle)
{
    // recess shadow
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillEllipse (Rectangle<float> (r * 2.3f, r * 2.3f).withCentre (c.translated (0.6f, 1.0f)));
    // head
    ColourGradient head (Colour (0xffb9b9b0), c.x - r * 0.6f, c.y - r * 0.7f,
                         Colour (0xff4a4a44), c.x + r * 0.8f, c.y + r * 0.9f, true);
    g.setGradientFill (head);
    g.fillEllipse (Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
    g.setColour (Colour (0xff2a2a26).withAlpha (0.8f));
    g.drawEllipse (Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c), 0.7f);
    // slot
    Line<float> slot (c.getPointOnCircumference (r * 0.82f, slotAngle),
                      c.getPointOnCircumference (r * 0.82f, slotAngle + MathConstants<float>::pi));
    g.setColour (Colour (0xff1e1e1b));
    g.drawLine (slot, r * 0.32f);
    g.setColour (Colours::white.withAlpha (0.18f));
    g.drawLine (Line<float> (slot.getStart().translated (0.0f, 0.6f), slot.getEnd().translated (0.0f, 0.6f)), 0.4f);
}

//==============================================================================
void RadioLookAndFeel::drawScaleRing (Graphics& g, Point<float> c, float innerR, float outerR,
                                      float startAngle, float endAngle, int numLabels, bool small)
{
    // dark engraved dial plate
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillEllipse (Rectangle<float> (outerR * 2.0f + 3.0f, outerR * 2.0f + 3.0f).withCentre (c.translated (0.8f, 1.6f)));
    ColourGradient plate (Colour (0xff2b2c28), c.x, c.y - outerR, Colour (0xff161714), c.x, c.y + outerR, false);
    g.setGradientFill (plate);
    g.fillEllipse (Rectangle<float> (outerR * 2.0f, outerR * 2.0f).withCentre (c));

    // white outline
    g.setColour (RadioColours::ink.withAlpha (0.92f));
    g.drawEllipse (Rectangle<float> ((outerR - 1.6f) * 2.0f, (outerR - 1.6f) * 2.0f).withCentre (c), small ? 1.0f : 1.4f);

    const int numMajor = numLabels - 1;
    const int minorPerMajor = small ? 1 : 5;
    const int totalTicks = numMajor * minorPerMajor;

    for (int i = 0; i <= totalTicks; ++i)
    {
        const float a = jmap ((float) i, 0.0f, (float) totalTicks, startAngle, endAngle);
        const bool major = (i % minorPerMajor) == 0;
        const float r1 = outerR - 2.5f;
        const float r2 = r1 - (major ? (small ? 3.5f : 5.0f) : 2.6f);
        g.setColour (RadioColours::ink.withAlpha (major ? 0.95f : 0.7f));
        g.drawLine (Line<float> (c.getPointOnCircumference (r1, a), c.getPointOnCircumference (r2, a)), major ? 1.1f : 0.7f);
    }

    const float labelR = small ? (innerR + outerR) * 0.5f - 0.5f : outerR - 13.0f;
    const float fh = small ? 8.5f : 10.5f;
    g.setFont (labelFont (fh, 0.0f));
    for (int i = 0; i < numLabels; ++i)
    {
        const float a = jmap ((float) i, 0.0f, (float) numMajor, startAngle, endAngle);
        auto p = c.getPointOnCircumference (labelR, a);
        g.setColour (RadioColours::ink);
        g.drawText (String (i), Rectangle<float> (16.0f, 12.0f).withCentre (p), Justification::centred, false);
    }
}

//==============================================================================
void RadioLookAndFeel::drawBakeliteKnob (Graphics& g, Point<float> c, float r, float angle, bool large)
{
    const float flangeR = r;
    const float bodyR   = large ? r * 0.80f : r * 0.86f;
    const float capR    = large ? r * 0.66f : r * 0.70f;

    // soft drop shadow
    {
        Path sh; sh.addEllipse (Rectangle<float> (flangeR * 2.0f, flangeR * 2.0f).withCentre (c));
        DropShadow (Colours::black.withAlpha (0.65f), (int) (r * 0.35f), { (int) (r * 0.08f), (int) (r * 0.16f) }).drawForPath (g, sh);
    }

    // flange / skirt
    {
        ColourGradient fl (Colour (0xff3a3a38), c.x - flangeR * 0.7f, c.y - flangeR * 0.8f,
                           Colour (0xff050505), c.x + flangeR * 0.6f, c.y + flangeR * 0.9f, false);
        g.setGradientFill (fl);
        g.fillEllipse (Rectangle<float> (flangeR * 2.0f, flangeR * 2.0f).withCentre (c));
        g.setColour (Colours::white.withAlpha (0.10f));
        g.drawEllipse (Rectangle<float> (flangeR * 2.0f - 1.0f, flangeR * 2.0f - 1.0f).withCentre (c), 1.0f);
    }

    // fluting / grip ridges on the body
    {
        ColourGradient body (Colour (0xff2e2e2c), c.x - bodyR * 0.6f, c.y - bodyR * 0.8f,
                             Colour (0xff080808), c.x + bodyR * 0.5f, c.y + bodyR * 0.9f, false);
        g.setGradientFill (body);
        g.fillEllipse (Rectangle<float> (bodyR * 2.0f, bodyR * 2.0f).withCentre (c));

        const int ridges = large ? 36 : 24;
        for (int i = 0; i < ridges; ++i)
        {
            const float a = angle + MathConstants<float>::twoPi * (float) i / (float) ridges;
            const float lit = 0.5f + 0.5f * std::cos (a + MathConstants<float>::pi * 0.75f);
            g.setColour (Colours::white.withAlpha (0.03f + 0.09f * lit));
            g.drawLine (Line<float> (c.getPointOnCircumference (capR + 1.0f, a), c.getPointOnCircumference (bodyR - 0.8f, a)), large ? 1.3f : 1.0f);
        }
    }

    // domed top cap
    {
        g.setColour (Colours::black.withAlpha (0.6f));
        g.drawEllipse (Rectangle<float> (capR * 2.0f + 1.5f, capR * 2.0f + 1.5f).withCentre (c), 1.5f);
        ColourGradient cap (Colour (0xff474745), c.x - capR * 0.45f, c.y - capR * 0.55f,
                            Colour (0xff0b0b0b), c.x + capR * 0.7f, c.y + capR * 0.9f, true);
        g.setGradientFill (cap);
        g.fillEllipse (Rectangle<float> (capR * 2.0f, capR * 2.0f).withCentre (c));
        // specular highlight
        ColourGradient spec (Colours::white.withAlpha (0.22f), c.x - capR * 0.35f, c.y - capR * 0.45f,
                             Colours::white.withAlpha (0.0f), c.x - capR * 0.35f + capR * 0.7f, c.y - capR * 0.45f + capR * 0.7f, true);
        g.setGradientFill (spec);
        g.fillEllipse (Rectangle<float> (capR * 1.5f, capR * 1.2f).withCentre (c.translated (-capR * 0.22f, -capR * 0.3f)));
    }

    // pointer line on the skirt
    {
        const auto p1 = c.getPointOnCircumference (bodyR * 0.98f, angle);
        const auto p2 = c.getPointOnCircumference (flangeR * 0.97f, angle);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawLine (Line<float> (p1, p2).withLengthenedEnd (0.0f), large ? 4.2f : 3.4f);
        g.setColour (RadioColours::ink);
        g.drawLine (Line<float> (p1, p2), large ? 2.6f : 2.0f);
        // engraved dot on the cap
        auto d = c.getPointOnCircumference (capR * 0.72f, angle);
        g.setColour (RadioColours::ink.withAlpha (0.85f));
        g.fillEllipse (Rectangle<float> (large ? 4.0f : 3.0f, large ? 4.0f : 3.0f).withCentre (d));
    }
}

//==============================================================================
void RadioLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, Slider& s)
{
    auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const auto c = bounds.getCentre();
    const float size = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 2.0f;
    const auto style = s.getProperties().getWithDefault ("knobStyle", "normal").toString();
    const float angle = startAngle + pos * (endAngle - startAngle);

    if (style == "big")
    {
        drawBakeliteKnob (g, c, size * 0.84f, angle, true);
    }
    else if (style == "small")
    {
        drawScaleRing (g, c, size * 0.62f, size, startAngle, endAngle, 5, true);
        drawBakeliteKnob (g, c, size * 0.62f, angle, false);
    }
    else
    {
        drawScaleRing (g, c, size * 0.70f, size, startAngle, endAngle, 11, false);
        drawBakeliteKnob (g, c, size * 0.68f, angle, false);
    }
}

//==============================================================================
void RadioLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool, bool down)
{
    // WW2-era bat-handle toggle switch, lever up = ON
    auto bounds = b.getLocalBounds().toFloat();
    const auto c = bounds.getCentre();
    const float r = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const bool on = b.getToggleState();

    // hex nut
    Path hex;
    hex.addPolygon (c, 6, r * 0.62f, MathConstants<float>::pi / 6.0f);
    DropShadow (Colours::black.withAlpha (0.6f), 4, { 1, 2 }).drawForPath (g, hex);
    g.setGradientFill (ColourGradient (Colour (0xffa6a59c), c.x - r * 0.4f, c.y - r * 0.5f,
                                       Colour (0xff3d3c37), c.x + r * 0.5f, c.y + r * 0.6f, false));
    g.fillPath (hex);
    g.setColour (Colours::black.withAlpha (0.5f));
    g.strokePath (hex, PathStrokeType (0.8f));

    // threaded bushing
    g.setGradientFill (ColourGradient (Colour (0xff8d8c84), c.x - r * 0.3f, c.y - r * 0.3f,
                                       Colour (0xff2c2b27), c.x + r * 0.3f, c.y + r * 0.35f, false));
    g.fillEllipse (Rectangle<float> (r * 0.66f, r * 0.66f).withCentre (c));
    g.setColour (Colours::black.withAlpha (0.8f));
    g.fillEllipse (Rectangle<float> (r * 0.34f, r * 0.34f).withCentre (c));

    // lever
    const float dir = on ? -1.0f : 1.0f;
    const float len = r * (down ? 0.82f : 0.92f);
    const Point<float> tip (c.x + r * 0.05f, c.y + dir * len);
    Path lever;
    lever.startNewSubPath (c.x - r * 0.12f, c.y);
    lever.lineTo (tip.x - r * 0.10f, tip.y);
    lever.lineTo (tip.x + r * 0.10f, tip.y);
    lever.lineTo (c.x + r * 0.12f, c.y);
    lever.closeSubPath();

    // lever shadow
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillPath (lever, AffineTransform::translation (r * 0.12f, r * 0.18f));
    g.setGradientFill (ColourGradient (Colour (0xffe4e3dc), c.x - r * 0.12f, c.y,
                                       Colour (0xff6b6a63), c.x + r * 0.14f, c.y, false));
    g.fillPath (lever);
    // ball tip
    g.setGradientFill (ColourGradient (Colour (0xfff2f1ea), tip.x - r * 0.08f, tip.y - r * 0.08f,
                                       Colour (0xff595851), tip.x + r * 0.12f, tip.y + r * 0.14f, true));
    g.fillEllipse (Rectangle<float> (r * 0.28f, r * 0.28f).withCentre (tip));
}

//==============================================================================
void RadioLookAndFeel::drawBubble (Graphics& g, BubbleComponent&, const Point<float>&, const Rectangle<float>& body)
{
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (body.translated (1.5f, 2.0f), 3.0f);
    g.setColour (RadioColours::dialPaper);
    g.fillRoundedRectangle (body, 3.0f);
    g.setColour (Colour (0xff6c5a3a));
    g.drawRoundedRectangle (body.reduced (0.5f), 3.0f, 1.0f);
}
