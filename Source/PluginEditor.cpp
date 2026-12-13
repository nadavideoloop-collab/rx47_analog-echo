#include "PluginEditor.h"

using namespace juce;

namespace
{
    constexpr float deg (float d) { return d * MathConstants<float>::pi / 180.0f; }

    // knob value (0..1) -> dial position for the ms scale
    float msToKnob (float ms) { return std::log (ms / 20.0f) / std::log (75.0f); }

    void drawArcLine (Graphics& g, Point<float> pivot, float radius, float a0, float a1, float thickness)
    {
        Path p;
        p.addCentredArc (pivot.x, pivot.y, radius, radius, 0.0f, a0, a1, true);
        g.strokePath (p, PathStrokeType (thickness));
    }

    void drawAgedPaper (Graphics& g, Rectangle<float> r, Colour base, uint32 seed)
    {
        const auto c = r.getCentre();
        g.setGradientFill (ColourGradient (base.brighter (0.06f), c.x, c.y - r.getHeight() * 0.2f,
                                           base.darker (0.18f).withMultipliedSaturation (1.3f), c.x, r.getBottom() + r.getHeight() * 0.25f, true));
        g.fillEllipse (r);
        Random rnd ((int64) seed);
        for (int i = 0; i < 14; ++i)
        {
            const float s = r.getWidth() * (0.08f + 0.25f * rnd.nextFloat());
            auto e = Rectangle<float> (s, s * (0.6f + 0.6f * rnd.nextFloat()))
                        .withCentre ({ r.getX() + r.getWidth() * rnd.nextFloat(), r.getY() + r.getHeight() * rnd.nextFloat() });
            g.setGradientFill (ColourGradient (Colour (0xff8a6a30).withAlpha (0.06f + 0.05f * rnd.nextFloat()), e.getCentreX(), e.getCentreY(),
                                               Colour (0xff8a6a30).withAlpha (0.0f), e.getRight(), e.getCentreY(), true));
            g.fillEllipse (e);
        }
    }

    void drawGlass (Graphics& g, Rectangle<float> r)
    {
        // inner shadow of the bezel onto the face
        for (int i = 0; i < 6; ++i)
        {
            g.setColour (Colours::black.withAlpha (0.12f - 0.018f * (float) i));
            g.drawEllipse (r.reduced ((float) i * 1.2f), 2.0f);
        }
        // reflections
        Path glare;
        glare.addCentredArc (r.getCentreX(), r.getCentreY(), r.getWidth() * 0.43f, r.getHeight() * 0.43f, 0.0f, deg (-80.0f), deg (-10.0f), true);
        glare.addCentredArc (r.getCentreX(), r.getCentreY(), r.getWidth() * 0.36f, r.getHeight() * 0.36f, 0.0f, deg (-10.0f), deg (-80.0f), false);
        glare.closeSubPath();
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.28f), r.getX(), r.getY(),
                                           Colours::white.withAlpha (0.02f), r.getCentreX(), r.getCentreY(), false));
        g.fillPath (glare);
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.10f), r.getRight(), r.getBottom(),
                                           Colours::white.withAlpha (0.0f), r.getCentreX(), r.getCentreY(), false));
        g.fillEllipse (r.reduced (r.getWidth() * 0.05f));
    }

    void drawNeedle (Graphics& g, Point<float> pivot, float length, float angle, float width, Colour col)
    {
        auto tip = pivot.getPointOnCircumference (length, angle);
        Path n;
        auto perp = angle + MathConstants<float>::halfPi;
        auto b1 = pivot.getPointOnCircumference (width, perp);
        auto b2 = pivot.getPointOnCircumference (-width, perp);
        n.startNewSubPath (b1);
        n.lineTo (tip.getPointOnCircumference (width * 0.12f, perp));
        n.lineTo (tip.getPointOnCircumference (-width * 0.12f, perp));
        n.lineTo (b2);
        n.closeSubPath();
        g.setColour (Colours::black.withAlpha (0.22f));
        g.fillPath (n, AffineTransform::translation (2.5f, 3.0f));
        g.setColour (col);
        g.fillPath (n);
    }
}

//==============================================================================
// DelayDial – the big "frequency" dial, calibrated in milliseconds / note values
//==============================================================================
void DelayDial::setState (float knobPos, bool syncOn)
{
    target = knobPos;
    if (needle < 0.0f) needle = knobPos;
    const float prev = needle;
    needle += (target - needle) * 0.25f;
    if (std::abs (needle - prev) > 0.0002f || syncOn != sync)
    {
        sync = syncOn;
        repaint();
    }
}

void DelayDial::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const float R = r.getWidth() * 0.5f;
    const auto c = r.getCentre();
    const Point<float> pivot (c.x, c.y + 0.45f * R);
    const float a0 = deg (-41.0f), a1 = deg (41.0f);

    Path face; face.addEllipse (r);
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (face);
        drawAgedPaper (g, r, RadioColours::dialPaper, 47);

        auto band = [&] (float rad, float alpha)
        {
            g.setColour (RadioColours::dialInk.withAlpha (alpha));
            drawArcLine (g, pivot, rad, a0 - deg (2.0f), a1 + deg (2.0f), 1.0f);
            drawArcLine (g, pivot, rad - 9.0f, a0 - deg (2.0f), a1 + deg (2.0f), 1.0f);
        };
        auto tick = [&] (float rad, float pos, float len, float alpha, float th)
        {
            const float a = jmap (pos, a0, a1);
            g.setColour (RadioColours::dialInk.withAlpha (alpha));
            g.drawLine (Line<float> (pivot.getPointOnCircumference (rad, a), pivot.getPointOnCircumference (rad - len, a)), th);
        };
        auto label = [&] (float rad, float pos, const String& t, float alpha, float fh)
        {
            const float a = jmap (pos, a0, a1);
            auto p = pivot.getPointOnCircumference (rad, a);
            g.setColour (RadioColours::dialInk.withAlpha (alpha));
            g.setFont (RadioLookAndFeel::labelFont (fh, 0.0f));
            g.drawText (t, Rectangle<float> (34.0f, 12.0f).withCentre (p), Justification::centred, false);
        };

        // --- band A: milliseconds (free running)
        const float rA = 1.10f * R;
        const float alphaA = sync ? 0.35f : 1.0f;
        band (rA, alphaA);
        for (float ms : { 20.f, 25.f, 30.f, 40.f, 50.f, 60.f, 70.f, 80.f, 90.f, 100.f, 125.f, 150.f, 175.f, 200.f, 250.f, 300.f,
                          350.f, 400.f, 450.f, 500.f, 600.f, 700.f, 800.f, 900.f, 1000.f, 1250.f, 1500.f })
            tick (rA, msToKnob (ms), 4.0f, alphaA, 0.7f);
        for (float ms : { 20.f, 50.f, 100.f, 200.f, 300.f, 500.f, 1000.f, 1500.f })
        {
            tick (rA, msToKnob (ms), 9.0f, alphaA, 1.2f);
            label (rA + 7.0f, msToKnob (ms), String ((int) ms), alphaA, 9.5f);
        }

        // --- band B: tempo-sync note values
        const float rB = 0.86f * R;
        const float alphaB = sync ? 1.0f : 0.35f;
        band (rB, alphaB);
        for (int i = 0; i < 14; ++i)
            tick (rB, (float) i / 13.0f, (i == 0 || i == 2 || i == 5 || i == 8 || i == 11 || i == 13) ? 9.0f : 5.0f, alphaB, 1.0f);
        const std::pair<int, const char*> notes[] = { { 0, "1/32" }, { 2, "1/16" }, { 5, "1/8" }, { 8, "1/4" }, { 11, "1/2" }, { 13, "1/1" } };
        for (auto& n : notes)
            label (rB - 16.0f, (float) n.first / 13.0f, n.second, alphaB, 9.0f);

        // printed legends
        g.setColour (RadioColours::dialInk.withAlpha (0.85f));
        g.setFont (RadioLookAndFeel::labelFont (8.5f, 0.15f));
        g.drawText (sync ? "NOTE VALUE" : "MILLISECONDS", Rectangle<float> (100.0f, 11.0f).withCentre ({ c.x, c.y + 0.03f * R }), Justification::centred, false);
        g.setFont (RadioLookAndFeel::labelFont (7.0f, 0.2f));
        g.drawText ("ECHO RANGE", Rectangle<float> (100.0f, 9.0f).withCentre ({ c.x, c.y + 0.15f * R }), Justification::centred, false);

        // needle
        const float na = jmap (jlimit (0.0f, 1.0f, needle), a0, a1);
        drawNeedle (g, pivot, 1.24f * R, na, 2.6f, Colour (0xff14130f));

        // pivot hub
        g.setColour (Colour (0xff1a1916));
        g.fillEllipse (Rectangle<float> (0.30f * R, 0.30f * R).withCentre (pivot));
        g.setColour (Colours::white.withAlpha (0.15f));
        g.drawEllipse (Rectangle<float> (0.30f * R, 0.30f * R).withCentre (pivot), 1.0f);
    }
    drawGlass (g, r);
}

//==============================================================================
// VU meter
//==============================================================================
void VUMeter::setLevel (float peak)
{
    // 0 VU = -12 dBFS ; scale is linear in voltage like a real VU
    targetPos = jlimit (0.0f, 1.1f, peak * 3.981f / 1.4125f);
    const float prev = pos;
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 4; ++i)
    {
        const float acc = 70.0f * (targetPos - pos) - 13.0f * vel;
        vel += acc * dt;
        pos += vel * dt;
    }
    pos = jlimit (-0.02f, 1.12f, pos);
    if (std::abs (pos - prev) > 0.0005f) repaint();
}

void VUMeter::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const float R = r.getWidth() * 0.5f;
    const auto c = r.getCentre();
    const Point<float> pivot (c.x, c.y + 0.62f * R);
    const float a0 = deg (-42.0f), a1 = deg (42.0f);
    auto vuToPos = [] (float db) { return std::pow (10.0f, db / 20.0f) / 1.4125f; };

    Path face; face.addEllipse (r);
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (face);
        drawAgedPaper (g, r, Colour (0xffe9e3cf), 91);

        // grey lower half like the photo's meter
        g.setColour (Colour (0xff8f9189).withAlpha (0.8f));
        Path lower;
        lower.addCentredArc (pivot.x, pivot.y, 0.70f * R, 0.70f * R, 0.0f, deg (-90.0f), deg (90.0f), true);
        lower.lineTo (r.getRight(), r.getBottom());
        lower.lineTo (r.getX(), r.getBottom());
        lower.closeSubPath();
        g.fillPath (lower);

        const float rad = 1.12f * R;
        // red zone
        g.setColour (RadioColours::needleRed.withAlpha (0.9f));
        {
            Path red;
            const float ra = jmap (vuToPos (0.0f), a0, a1);
            red.addCentredArc (pivot.x, pivot.y, rad - 3.0f, rad - 3.0f, 0.0f, ra, a1, true);
            g.strokePath (red, PathStrokeType (6.0f));
        }
        g.setColour (RadioColours::dialInk);
        drawArcLine (g, pivot, rad, a0, a1, 1.1f);

        g.setFont (RadioLookAndFeel::labelFont (9.5f, 0.0f));
        for (float db : { -20.f, -10.f, -7.f, -5.f, -3.f, -2.f, -1.f, 0.f, 1.f, 2.f, 3.f })
        {
            const float a = jmap (vuToPos (db), a0, a1);
            const int idb = roundToInt (db);
            const bool major = (idb == -20 || idb == -10 || idb == -7 || idb == -5 || idb == -3 || idb == 0 || idb == 3);
            g.setColour (db > 0.0f ? RadioColours::needleRed : RadioColours::dialInk);
            g.drawLine (Line<float> (pivot.getPointOnCircumference (rad, a), pivot.getPointOnCircumference (rad + (major ? 7.0f : 4.0f), a)), 1.1f);
            if (major)
                g.drawText (db > 0 ? "+" + String ((int) db) : String ((int) db),
                            Rectangle<float> (24.0f, 11.0f).withCentre (pivot.getPointOnCircumference (rad + 15.0f, a)), Justification::centred, false);
        }
        // percent scale under the arc
        g.setColour (RadioColours::dialInk.withAlpha (0.7f));
        drawArcLine (g, pivot, rad - 12.0f, a0, jmap (1.0f, a0, a1), 0.8f);
        g.setFont (RadioLookAndFeel::labelFont (7.0f, 0.0f));
        for (int p = 0; p <= 100; p += 20)
        {
            const float a = jmap ((float) p / 100.0f, a0, a1);
            g.drawLine (Line<float> (pivot.getPointOnCircumference (rad - 12.0f, a), pivot.getPointOnCircumference (rad - 16.0f, a)), 0.8f);
            g.drawText (String (p), Rectangle<float> (20.0f, 9.0f).withCentre (pivot.getPointOnCircumference (rad - 22.0f, a)), Justification::centred, false);
        }

        g.setColour (RadioColours::dialInk);
        g.setFont (RadioLookAndFeel::labelFont (16.0f, 0.1f));
        g.drawText ("VU", Rectangle<float> (60.0f, 18.0f).withCentre ({ c.x, c.y + -0.06f * R }), Justification::centred, false);
        g.setFont (RadioLookAndFeel::labelFont (7.5f, 0.25f));
        g.drawText ("OUTPUT LEVEL", Rectangle<float> (100.0f, 10.0f).withCentre ({ c.x, c.y + 0.14f * R }), Justification::centred, false);

        drawNeedle (g, pivot, 1.25f * R, jmap (pos, a0, a1), 1.4f, Colour (0xff141310));
        g.setColour (Colour (0xff2a2925));
        g.fillEllipse (Rectangle<float> (0.22f * R, 0.22f * R).withCentre (pivot));
    }
    drawGlass (g, r);
}

//==============================================================================
// Small round input meter
//==============================================================================
void RoundMeter::setLevel (float peak)
{
    const float db = Decibels::gainToDecibels (peak, -60.0f);
    const float t = jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    const float prev = pos;
    pos += (t - pos) * (t > pos ? 0.45f : 0.12f);
    if (std::abs (pos - prev) > 0.001f) repaint();
}

void RoundMeter::paint (Graphics& g)
{
    auto outer = getLocalBounds().toFloat().reduced (1.0f);
    // black bakelite bezel
    g.setGradientFill (ColourGradient (Colour (0xff3a3a37), outer.getX(), outer.getY(), Colour (0xff050505), outer.getRight(), outer.getBottom(), false));
    g.fillEllipse (outer);
    auto r = outer.reduced (outer.getWidth() * 0.10f);
    const float R = r.getWidth() * 0.5f;
    const auto c = r.getCentre();
    const Point<float> pivot (c.x, c.y + 0.35f * R);
    const float a0 = deg (-50.0f), a1 = deg (50.0f);

    Path face; face.addEllipse (r);
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (face);
        drawAgedPaper (g, r, Colour (0xfff2efe6), 5);
        const float rad = 0.95f * R;
        g.setColour (RadioColours::dialInk);
        drawArcLine (g, pivot, rad, a0, a1, 1.0f);
        g.setFont (RadioLookAndFeel::labelFont (7.0f, 0.0f));
        const char* lab[] = { "-48", "-36", "-24", "-12", "0" };
        for (int i = 0; i <= 20; ++i)
        {
            const float a = jmap ((float) i / 20.0f, a0, a1);
            const bool major = i % 5 == 0;
            g.setColour (i >= 18 ? RadioColours::needleRed : RadioColours::dialInk);
            g.drawLine (Line<float> (pivot.getPointOnCircumference (rad, a), pivot.getPointOnCircumference (rad + (major ? 5.0f : 2.5f), a)), major ? 1.0f : 0.6f);
            if (major)
                g.drawText (lab[i / 5], Rectangle<float> (18.0f, 8.0f).withCentre (pivot.getPointOnCircumference (rad - 7.0f, a)), Justification::centred, false);
        }
        g.setColour (RadioColours::dialInk);
        g.setFont (RadioLookAndFeel::labelFont (6.5f, 0.25f));
        g.drawText ("INPUT  dB", Rectangle<float> (60.0f, 8.0f).withCentre ({ c.x, c.y + 0.62f * R }), Justification::centred, false);
        drawNeedle (g, pivot, 1.0f * R, jmap (pos, a0, a1), 1.0f, Colour (0xff141310));
        g.setColour (Colour (0xff1c1b18));
        g.fillEllipse (Rectangle<float> (0.18f * R, 0.18f * R).withCentre (pivot));
    }
    drawGlass (g, r);
}

//==============================================================================
void TimeWindow::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    // backlit celluloid window
    g.setGradientFill (ColourGradient (Colour (0xfff7e6b8), r.getCentreX(), r.getCentreY(),
                                       Colour (0xffc8a868), r.getX(), r.getY(), true));
    g.fillRect (r);
    g.setColour (RadioColours::dialInk);
    g.setFont (RadioLookAndFeel::labelFont (r.getHeight() * 0.55f, 0.06f));
    g.drawText (text, r, Justification::centred, false);
    // inner shadow
    for (int i = 0; i < 4; ++i)
    {
        g.setColour (Colours::black.withAlpha (0.25f - 0.06f * (float) i));
        g.drawRect (r.reduced ((float) i), 1.0f);
    }
    g.setColour (Colours::white.withAlpha (0.12f));
    g.fillRect (r.withHeight (r.getHeight() * 0.35f).reduced (3.0f, 0.0f).translated (0.0f, 3.0f));
}

//==============================================================================
void PilotLamp::setGlow (float gl)
{
    gl = jlimit (0.0f, 1.0f, gl);
    const float prev = glow;
    glow += (gl - glow) * (gl > glow ? 0.6f : 0.15f);
    if (std::abs (glow - prev) > 0.005f) repaint();
}

void PilotLamp::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const auto c = b.getCentre();
    const float r = b.getWidth() * 0.22f;
    const float intensity = 0.3f + 0.7f * glow;

    // halo
    g.setGradientFill (ColourGradient (RadioColours::amber.withAlpha (0.45f * intensity), c.x, c.y,
                                       RadioColours::amber.withAlpha (0.0f), c.x + b.getWidth() * 0.5f, c.y, true));
    g.fillEllipse (b);
    // chrome bezel
    g.setGradientFill (ColourGradient (Colour (0xffdedcd2), c.x - r, c.y - r, Colour (0xff3b3a35), c.x + r, c.y + r * 1.2f, false));
    g.fillEllipse (Rectangle<float> (r * 2.7f, r * 2.7f).withCentre (c));
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawEllipse (Rectangle<float> (r * 2.7f, r * 2.7f).withCentre (c), 1.0f);
    // jewel
    const auto hot = RadioColours::amber.interpolatedWith (Colour (0xfffff3d0), 0.6f * glow);
    g.setGradientFill (ColourGradient (hot, c.x - r * 0.25f, c.y - r * 0.25f,
                                       Colour (0xff5a2a05).interpolatedWith (RadioColours::amber, 0.4f * intensity), c.x + r, c.y + r, true));
    g.fillEllipse (Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
    // facets
    g.setColour (Colours::white.withAlpha (0.12f));
    for (int i = 0; i < 8; ++i)
    {
        const float a = MathConstants<float>::twoPi * (float) i / 8.0f;
        g.drawLine (Line<float> (c, c.getPointOnCircumference (r * 0.95f, a)), 0.6f);
    }
    g.setColour (Colours::white.withAlpha (0.7f));
    g.fillEllipse (Rectangle<float> (r * 0.5f, r * 0.4f).withCentre (c.translated (-r * 0.35f, -r * 0.4f)));
}

//==============================================================================
// RadioPanel
//==============================================================================
RadioPanel::RadioPanel (RX47AudioProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    setSize (W, H);

    setupKnob (modK,    ParamIDs::mod,      "normal", { 172, 292 }, 116);
    setupKnob (toneK,   ParamIDs::tone,     "normal", { 172, 438 }, 116);
    setupKnob (ageK,    ParamIDs::age,      "small",  { 256, 398 }, 60);
    setupKnob (timeK,   ParamIDs::time,     "big",    { 360, 452 }, 172);
    setupKnob (mixK,    ParamIDs::mix,      "normal", { 503, 448 }, 112);
    setupKnob (fbK,     ParamIDs::feedback, "big",    { 646, 452 }, 172);
    setupKnob (driveK,  ParamIDs::drive,    "normal", { 834, 292 }, 116);
    setupKnob (outK,    ParamIDs::output,   "normal", { 834, 438 }, 116);
    setupKnob (chRateK, ParamIDs::chRate,   "small",  { 790, 128 }, 62);
    setupKnob (chDepthK,ParamIDs::chDepth,  "small",  { 852, 128 }, 62);
    setupKnob (chMixK,  ParamIDs::chMix,    "small",  { 914, 128 }, 62);

    setupToggle (syncT,   ParamIDs::sync,     { 112, 512 });
    setupToggle (pingT,   ParamIDs::pingpong, { 250, 512 });
    setupToggle (chorusT, ParamIDs::chorusOn, { 762, 512 });
    setupToggle (satT,    ParamIDs::satOn,    { 908, 512 });

    // TIME knob popup shows the note value when synced
    timeK.textFromValueFunction = [this] (double v)
    {
        if (proc.apvts.getRawParameterValue (ParamIDs::sync)->load() > 0.5f)
            return RX47AudioProcessor::syncDivisionNames()[RX47AudioProcessor::timeKnobToDivision ((float) v)];
        return String (roundToInt (RX47AudioProcessor::timeKnobToMs ((float) v))) + " ms";
    };

    dial.setBounds (Rectangle<int> (168, 168).withCentre ({ 360, 176 }));
    vu.setBounds   (Rectangle<int> (168, 168).withCentre ({ 646, 176 }));
    inMeter.setBounds (Rectangle<int> (104, 104).withCentre ({ 172, 148 }));
    timeWindow.setBounds (468, 280, 70, 34);
    lamp.setBounds (Rectangle<int> (60, 60).withCentre ({ 742, 412 }));
    for (Component* c : { (Component*) &dial, (Component*) &vu, (Component*) &inMeter, (Component*) &timeWindow, (Component*) &lamp })
    {
        c->setInterceptsMouseClicks (false, false);
        addAndMakeVisible (c);
    }
    lamp.toBack();

    startTimerHz (30);
    timerCallback();
}

RadioPanel::~RadioPanel()
{
    stopTimer();
    for (auto* c : getChildren()) c->setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void RadioPanel::setupKnob (Slider& s, const char* id, const char* style, Point<int> centre, int size)
{
    s.setSliderStyle (Slider::RotaryVerticalDrag);
    s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (deg (225.0f), deg (495.0f), true);
    s.setMouseDragSensitivity (220);
    s.setVelocityBasedMode (false);
    s.getProperties().set ("knobStyle", style);
    s.setPopupDisplayEnabled (true, true, this, 900);
    s.setBounds (Rectangle<int> (size, size).withCentre (centre));
    addAndMakeVisible (s);
    sliderAtt.push_back (std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, s));
    if (auto* prm = proc.apvts.getParameter (id))
        s.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
}

void RadioPanel::setupToggle (ToggleButton& b, const char* id, Point<int> centre)
{
    b.setBounds (Rectangle<int> (34, 34).withCentre (centre));
    b.setMouseCursor (MouseCursor::PointingHandCursor);
    addAndMakeVisible (b);
    buttonAtt.push_back (std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, b));
}

void RadioPanel::timerCallback()
{
    const bool sync = proc.apvts.getRawParameterValue (ParamIDs::sync)->load() > 0.5f;
    const float tpos = proc.apvts.getRawParameterValue (ParamIDs::time)->load();
    dial.setState (tpos, sync);
    vu.setLevel (proc.outputLevel.load());
    inMeter.setLevel (proc.inputLevel.load());
    lamp.setGlow (proc.echoLevel.load() * 5.0f);

    String t;
    if (sync)
        t = RX47AudioProcessor::syncDivisionNames()[RX47AudioProcessor::timeKnobToDivision (tpos)];
    else
        t = String (roundToInt (RX47AudioProcessor::timeKnobToMs (tpos)));
    timeWindow.setText (t);
}

//==============================================================================
void RadioPanel::paint (Graphics& g)
{
    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    if (bgCache.isNull() || std::abs (scale - bgScale) > 0.01f)
    {
        bgScale = scale;
        bgCache = Image (Image::RGB, roundToInt (W * scale), roundToInt (H * scale), true);
        Graphics bg (bgCache);
        bg.addTransform (AffineTransform::scale (scale));
        renderBackground (bg);
    }
    g.drawImage (bgCache, getLocalBounds().toFloat());
}

void RadioPanel::renderBackground (Graphics& g)
{
    Random rnd (1947);
    const Rectangle<float> all (0, 0, (float) W, (float) H);
    const Rectangle<float> panel = all.reduced (30.0f);

    // ---------------- outer cabinet frame (worn, rusty steel)
    g.setGradientFill (ColourGradient (Colour (0xff4a4943), 0, 0, Colour (0xff262522), 0, (float) H, false));
    g.fillRect (all);
    for (int i = 0; i < 900; ++i)
    {
        Point<float> p (rnd.nextFloat() * W, rnd.nextFloat() * H);
        if (panel.reduced (-2.0f).contains (p)) continue;
        const float s = 1.0f + rnd.nextFloat() * 9.0f;
        const bool rust = rnd.nextFloat() < 0.45f;
        g.setColour ((rust ? Colour (0xff7a4524) : (rnd.nextBool() ? Colours::black : Colour (0xff77766c)))
                       .withAlpha (rust ? 0.12f + 0.25f * rnd.nextFloat() : 0.08f + 0.1f * rnd.nextFloat()));
        g.fillEllipse (p.x, p.y, s, s * (0.5f + rnd.nextFloat()));
    }
    // frame bevel
    g.setColour (Colours::white.withAlpha (0.10f));
    g.drawRect (all.reduced (2.0f), 2.0f);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawRect (all, 2.0f);

    // ---------------- front panel (grey-green wrinkle paint)
    {
        Path sh; sh.addRectangle (panel);
        DropShadow (Colours::black.withAlpha (0.8f), 10, { 0, 2 }).drawForPath (g, sh);
    }
    g.setGradientFill (ColourGradient (RadioColours::panel.brighter (0.05f), panel.getX(), panel.getY(),
                                       RadioColours::panelDark, panel.getRight(), panel.getBottom(), false));
    g.fillRect (panel);
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (panel.toNearestInt());

        // crackle / wrinkle texture
        for (int i = 0; i < 14000; ++i)
        {
            const float x = panel.getX() + rnd.nextFloat() * panel.getWidth();
            const float y = panel.getY() + rnd.nextFloat() * panel.getHeight();
            const float s = 0.6f + rnd.nextFloat() * 1.6f;
            g.setColour ((rnd.nextBool() ? Colours::black : Colours::white).withAlpha (0.035f + 0.05f * rnd.nextFloat()));
            g.fillRect (x, y, s, s);
        }
        // grime & wear blotches
        for (int i = 0; i < 70; ++i)
        {
            const float s = 20.0f + rnd.nextFloat() * 140.0f;
            const Point<float> p (panel.getX() + rnd.nextFloat() * panel.getWidth(), panel.getY() + rnd.nextFloat() * panel.getHeight());
            const bool dark = rnd.nextFloat() < 0.7f;
            const Colour col = dark ? Colour (0xff2c2a22) : Colour (0xffb7b8a6);
            g.setGradientFill (ColourGradient (col.withAlpha (dark ? 0.10f : 0.07f), p.x, p.y, col.withAlpha (0.0f), p.x + s * 0.5f, p.y, true));
            g.fillEllipse (Rectangle<float> (s, s * (0.5f + rnd.nextFloat() * 0.8f)).withCentre (p));
        }
        // rust spots near the edges
        for (int i = 0; i < 120; ++i)
        {
            const bool side = rnd.nextBool();
            float x = side ? (rnd.nextBool() ? panel.getX() + rnd.nextFloat() * 40.0f : panel.getRight() - rnd.nextFloat() * 40.0f)
                           : panel.getX() + rnd.nextFloat() * panel.getWidth();
            float y = side ? panel.getY() + rnd.nextFloat() * panel.getHeight()
                           : (rnd.nextBool() ? panel.getY() + rnd.nextFloat() * 30.0f : panel.getBottom() - rnd.nextFloat() * 30.0f);
            const float s = 1.0f + rnd.nextFloat() * 5.0f;
            g.setColour (Colour (0xff6e3f20).withAlpha (0.15f + 0.3f * rnd.nextFloat()));
            g.fillEllipse (x, y, s, s * 0.8f);
        }
        // edge vignette
        for (int i = 0; i < 18; ++i)
        {
            g.setColour (Colours::black.withAlpha (0.035f));
            g.drawRect (panel.reduced ((float) i * 1.5f), 3.0f);
        }
    }

    // ---------------- side keyhole slots
    for (auto p : { Point<float> (44, 220), Point<float> (44, 362), Point<float> (956, 220), Point<float> (956, 362) })
    {
        g.setColour (Colours::black.withAlpha (0.85f));
        g.fillRoundedRectangle (Rectangle<float> (16.0f, 7.0f).withCentre (p), 3.0f);
        g.fillEllipse (Rectangle<float> (9.0f, 9.0f).withCentre (p.translated (p.x < 500 ? 6.0f : -6.0f, 0)));
        g.setColour (Colours::white.withAlpha (0.12f));
        g.drawRoundedRectangle (Rectangle<float> (16.0f, 7.0f).withCentre (p).translated (0, 1), 3.0f, 0.6f);
    }

    // ---------------- meter windows (square bakelite bezels)
    auto drawWindow = [&] (Point<float> c)
    {
        auto sq = Rectangle<float> (196.0f, 194.0f).withCentre (c);
        Path p; p.addRoundedRectangle (sq, 7.0f);
        DropShadow (Colours::black.withAlpha (0.7f), 8, { 2, 4 }).drawForPath (g, p);
        g.setGradientFill (ColourGradient (Colour (0xff34352f), sq.getX(), sq.getY(), Colour (0xff0d0d0c), sq.getRight(), sq.getBottom(), false));
        g.fillPath (p);
        g.setColour (Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (sq.reduced (1.0f), 7.0f, 1.0f);
        // chamfer around the round opening
        auto hole = Rectangle<float> (182.0f, 182.0f).withCentre (c);
        g.setGradientFill (ColourGradient (Colour (0xff050505), hole.getX(), hole.getY(), Colour (0xff3e3e39), hole.getRight(), hole.getBottom(), false));
        g.fillEllipse (hole);
        g.setColour (Colour (0xff050505));
        g.fillEllipse (Rectangle<float> (172.0f, 172.0f).withCentre (c));
        // little rivets like the original
        RadioLookAndFeel::drawScrew (g, c.translated (-80.0f, 22.0f), 3.2f, 0.4f);
        RadioLookAndFeel::drawScrew (g, c.translated (80.0f, 22.0f), 3.2f, 1.2f);
    };
    drawWindow ({ 360, 176 });
    drawWindow ({ 646, 176 });

    // input meter bezel ring
    {
        auto rr = Rectangle<float> (112.0f, 112.0f).withCentre ({ 172, 148 });
        Path p; p.addEllipse (rr);
        DropShadow (Colours::black.withAlpha (0.7f), 7, { 2, 3 }).drawForPath (g, p);
        g.setColour (Colour (0xff111110));
        g.fillPath (p);
    }

    // time window frame (cream enamel bezel)
    {
        auto f = Rectangle<float> (468, 280, 70, 34).expanded (6.0f);
        Path p; p.addRoundedRectangle (f, 4.0f);
        DropShadow (Colours::black.withAlpha (0.6f), 5, { 1, 2 }).drawForPath (g, p);
        g.setGradientFill (ColourGradient (Colour (0xffe6dcc0), f.getX(), f.getY(), Colour (0xff9b8c66), f.getRight(), f.getBottom(), false));
        g.fillPath (p);
        g.setColour (Colours::black.withAlpha (0.4f));
        g.drawRoundedRectangle (f, 4.0f, 1.0f);
    }

    // ---------------- silk-screen lettering
    auto label = [&] (const String& t, float cx, float cy, float size = 13.0f, bool arrow = true)
    {
        g.setFont (RadioLookAndFeel::labelFont (size, 0.14f));
        g.setColour (RadioColours::ink.withAlpha (0.93f));
        g.drawText (t, Rectangle<float> (180.0f, size + 4.0f).withCentre ({ cx, cy }), Justification::centred, false);
        if (arrow)
        {
            Path tri;
            tri.addTriangle (cx - 2.5f, cy + size * 0.62f, cx + 2.5f, cy + size * 0.62f, cx, cy + size * 0.62f + 4.0f);
            g.fillPath (tri);
        }
    };

    label ("WOW & FLUTTER", 172, 220);
    label ("TONE", 172, 366);
    label ("AGE", 256, 354, 12.0f);
    label ("DELAY TIME", 360, 349);
    label ("MILLISECONDS", 503, 264, 11.0f, false);
    label ("ECHO MIX", 503, 382, 12.5f);
    label ("REGENERATION", 646, 349);
    label ("ECHO", 742, 374, 11.5f);
    label ("DRIVE", 834, 220);
    label ("OUTPUT", 834, 366);
    label ("RATE", 790, 170, 10.5f, false);
    label ("DEPTH", 852, 170, 10.5f, false);
    label ("MIX", 914, 170, 10.5f, false);

    // painted index marks around the two big knobs
    for (auto kc : { Point<float> (360, 452), Point<float> (646, 452) })
    {
        g.setColour (RadioColours::ink.withAlpha (0.85f));
        for (int i = 0; i <= 20; ++i)
        {
            const float a = jmap ((float) i, 0.0f, 20.0f, deg (225.0f), deg (495.0f));
            const bool major = i % 10 == 0;
            const bool mid = i % 2 == 0;
            g.drawLine (Line<float> (kc.getPointOnCircumference (78.0f, a), kc.getPointOnCircumference (major ? 87.0f : (mid ? 84.0f : 81.5f), a)),
                        major ? 1.6f : (mid ? 1.1f : 0.7f));
        }
    }

    // CHORUS bracket (like "FREQ. CONTROL")
    {
        g.setColour (RadioColours::ink.withAlpha (0.9f));
        g.setFont (RadioLookAndFeel::labelFont (11.5f, 0.2f));
        g.drawText ("CHORUS", Rectangle<float> (80.0f, 14.0f).withCentre ({ 852, 72 }), Justification::centred, false);
        g.drawLine (762, 72, 818, 72, 1.0f);
        g.drawLine (886, 72, 942, 72, 1.0f);
        g.drawLine (762, 72, 762, 80, 1.0f);
        g.drawLine (942, 72, 942, 80, 1.0f);
        g.drawLine (762, 184, 942, 184, 1.0f);
        g.drawLine (762, 184, 762, 176, 1.0f);
        g.drawLine (942, 184, 942, 176, 1.0f);
    }

    // toggle switch legends
    auto toggleLegend = [&] (float cx, const String& up, const String& down)
    {
        g.setFont (RadioLookAndFeel::labelFont (10.5f, 0.12f));
        g.setColour (RadioColours::ink.withAlpha (0.92f));
        g.drawText (up,   Rectangle<float> (90.0f, 12.0f).withCentre ({ cx, 487.0f }), Justification::centred, false);
        g.drawText (down, Rectangle<float> (90.0f, 12.0f).withCentre ({ cx, 537.0f }), Justification::centred, false);
    };
    toggleLegend (112, "SYNC", "FREE");
    toggleLegend (250, "PING-PONG", "STEREO");
    toggleLegend (762, "CHORUS", "OFF");
    toggleLegend (908, "SATURATE", "OFF");

    // decorative phone-jack style grommet between the left switches
    {
        const Point<float> c (181, 512);
        g.setGradientFill (ColourGradient (Colour (0xffbdbbb0), c.x - 8, c.y - 8, Colour (0xff4b4a44), c.x + 8, c.y + 8, false));
        g.fillEllipse (Rectangle<float> (20.0f, 20.0f).withCentre (c));
        g.setColour (Colour (0xff0a0a09));
        g.fillEllipse (Rectangle<float> (9.0f, 9.0f).withCentre (c));
        g.setColour (RadioColours::ink.withAlpha (0.9f));
        g.setFont (RadioLookAndFeel::labelFont (9.0f, 0.2f));
        g.drawText ("LINE", Rectangle<float> (60.0f, 10.0f).withCentre ({ c.x, 537.0f }), Justification::centred, false);
    }

    // ---------------- name plate (engraved brass/cream)
    {
        auto plate = Rectangle<float> (128.0f, 28.0f).withCentre ({ 503, 524 });
        Path p; p.addRoundedRectangle (plate, 2.0f);
        DropShadow (Colours::black.withAlpha (0.6f), 4, { 1, 2 }).drawForPath (g, p);
        g.setGradientFill (ColourGradient (Colour (0xffd9c79a), plate.getX(), plate.getY(), Colour (0xff8e7a4c), plate.getRight(), plate.getBottom(), false));
        g.fillPath (p);
        g.setColour (Colour (0xff3a2f1a));
        g.drawRoundedRectangle (plate.reduced (2.5f), 1.5f, 0.7f);
        g.setFont (RadioLookAndFeel::labelFont (12.5f, 0.18f));
        g.drawText ("RX-47", plate.withTrimmedBottom (11.0f).translated (0, 2.0f), Justification::centred, false);
        g.setFont (RadioLookAndFeel::labelFont (7.0f, 0.3f));
        g.drawText ("ANALOG ECHO RECEIVER", plate.withTrimmedTop (16.0f).translated (0, -2.0f), Justification::centred, false);
        RadioLookAndFeel::drawScrew (g, { plate.getX() + 6.0f, plate.getCentreY() }, 2.4f, 0.3f);
        RadioLookAndFeel::drawScrew (g, { plate.getRight() - 6.0f, plate.getCentreY() }, 2.4f, 1.9f);
    }

    // ---------------- panel screws
    const Point<float> screws[] = { { 54, 56 }, { 946, 56 }, { 54, 524 }, { 946, 524 },
                                    { 54, 290 }, { 946, 290 }, { 106, 92 },
                                    { 742, 278 }, { 446, 296 }, { 560, 296 } };
    for (auto& s : screws)
        RadioLookAndFeel::drawScrew (g, s, 6.0f, rnd.nextFloat() * MathConstants<float>::pi);
}

//==============================================================================
RX47AudioProcessorEditor::RX47AudioProcessorEditor (RX47AudioProcessor& p)
    : AudioProcessorEditor (&p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (RadioPanel::W * 6 / 10, RadioPanel::H * 6 / 10, RadioPanel::W * 2, RadioPanel::H * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) RadioPanel::W / (double) RadioPanel::H);
    setSize (RadioPanel::W, RadioPanel::H);
}

void RX47AudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / (float) RadioPanel::W;
    panel.setTransform (AffineTransform::scale (s));
}
