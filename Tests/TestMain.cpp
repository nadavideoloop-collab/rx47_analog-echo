// Offline test: runs the DSP through several settings and renders the UI to PNG.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

static void setParam (RX47AudioProcessor& p, const char* id, float plainValue)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (plainValue));
}

static bool runAudio (RX47AudioProcessor& p, const String& name, double sr, int block, float seconds)
{
    p.prepareToPlay (sr, block);
    AudioBuffer<float> buf (2, block);
    MidiBuffer midi;
    const int total = (int) (sr * seconds);
    double peak = 0, energyLate = 0; bool finite = true;
    int64 t0 = Time::getHighResolutionTicks();
    for (int pos = 0; pos < total; pos += block)
    {
        buf.clear();
        for (int i = 0; i < block; ++i)
        {
            const int n = pos + i;
            // 200 ms burst of a 220 Hz tone at the start, then silence (to hear the echoes)
            float x = n < (int) (sr * 0.2) ? 0.5f * std::sin (2.0 * MathConstants<double>::pi * 220.0 * n / sr) : 0.0f;
            buf.setSample (0, i, x);
            buf.setSample (1, i, x * 0.8f);
        }
        p.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < block; ++i)
            {
                const float v = buf.getSample (ch, i);
                if (! std::isfinite (v)) finite = false;
                peak = jmax (peak, (double) std::abs (v));
                if (pos + i > (int) (sr * 0.5)) energyLate += v * v;
            }
    }
    const double secs = Time::highResolutionTicksToSeconds (Time::getHighResolutionTicks() - t0);
    std::printf ("%-28s sr=%6.0f finite=%d peak=%.3f echoEnergy=%.2f  cpu=%.1f%% realtime\n",
                 name.toRawUTF8(), sr, finite, peak, energyLate, 100.0 * secs / seconds);
    return finite && peak < 4.0;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    bool ok = true;

    {
        RX47AudioProcessor p;
        ok &= runAudio (p, "default", 48000, 512, 4.0f);
        setParam (p, ParamIDs::feedback, 1.1f); setParam (p, ParamIDs::time, 0.0f);
        ok &= runAudio (p, "runaway feedback, short", 44100, 256, 6.0f);
        setParam (p, ParamIDs::pingpong, 1.0f); setParam (p, ParamIDs::chorusOn, 1.0f); setParam (p, ParamIDs::satOn, 1.0f);
        setParam (p, ParamIDs::drive, 1.0f); setParam (p, ParamIDs::time, 1.0f); setParam (p, ParamIDs::age, 1.0f);
        ok &= runAudio (p, "all on, max", 96000, 1024, 4.0f);
        setParam (p, ParamIDs::sync, 1.0f); setParam (p, ParamIDs::feedback, 0.5f);
        ok &= runAudio (p, "sync 1/1 (no playhead)", 192000, 64, 4.0f);
        setParam (p, ParamIDs::satOn, 0.0f); setParam (p, ParamIDs::chorusOn, 0.0f); setParam (p, ParamIDs::sync, 0.0f);
        setParam (p, ParamIDs::time, 0.6f); setParam (p, ParamIDs::mix, 1.0f);
        ok &= runAudio (p, "wet only", 44100, 13, 3.0f);

        // state save/restore
        MemoryBlock mb; p.getStateInformation (mb);
        RX47AudioProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool stateOk = q.apvts.getRawParameterValue (ParamIDs::mix)->load() > 0.99f;
        std::printf ("state restore: %s\n", stateOk ? "ok" : "FAIL");
        ok &= stateOk;
    }

    // ---- UI snapshot
    {
        RX47AudioProcessor p;
        setParam (p, ParamIDs::chorusOn, 1.0f);
        setParam (p, ParamIDs::satOn, 1.0f);
        p.prepareToPlay (48000, 512);
        // feed some signal so meters move
        AudioBuffer<float> buf (2, 512); MidiBuffer midi;
        for (int b = 0; b < 30; ++b)
        {
            for (int i = 0; i < 512; ++i) { float x = 0.18f * std::sin (0.05f * (b * 512 + i)); buf.setSample (0, i, x); buf.setSample (1, i, x); }
            p.processBlock (buf, midi);
        }
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
        auto& panel = dynamic_cast<RX47AudioProcessorEditor&> (*ed).getPanel();
        // let the meter ballistics settle
        for (int i = 0; i < 40; ++i) { p.processBlock (buf, midi); MessageManager::getInstance()->runDispatchLoopUntil (35); }

        for (float scale : { 1.0f, 2.0f })
        {
            auto img = panel.createComponentSnapshot (panel.getLocalBounds(), true, scale);
            File out = File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? String (argv[1]) : String ("ui"))
                         .withFileExtension ("").getFullPathName() + (scale > 1.5f ? "@2x.png" : ".png");
            out.deleteFile();
            FileOutputStream fos (out);
            PNGImageFormat().writeImageToStream (img, fos);
            std::printf ("wrote %s (%dx%d)\n", out.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
        }
    }

    std::printf (ok ? "ALL OK\n" : "FAILED\n");
    return ok ? 0 : 1;
}
