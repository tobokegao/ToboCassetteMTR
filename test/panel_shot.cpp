// Tobo Cassette MTR: draws the panel to PNG files without a host or a screen. Copyright (C) 2026 Tobokegao. Licensed under the GNU AGPL v3 or later.
// usage: PanelShot <output folder>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <iostream>

static void save (juce::Component& e, const juce::File& f)
{
    auto img = e.createComponentSnapshot (e.getLocalBounds(), true, 1.0f);
    f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat().writeImageToStream (img, os);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File out (argc > 1 ? juce::String (argv[1]) : juce::String ("panel_shots"));
    out.createDirectory();
    StripProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 512);
    p.prepareToPlay (48000.0, 512);
    auto set = [&p] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };

    for (float sc : { 0.5f, 0.6f, 0.75f, 1.5f })
    {
        p.uiScale = sc;
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
        save (*e, out.getChildFile ("panel_default_" + juce::String ((int) (sc * 100)) + ".png"));
    }
    // knobs at their ends and between, switches in other positions, calibration, fader, a signal on the meter
    set ("hiss", 10); set ("hum", 2.5f); set ("eq_high", -15); set ("eq_mid", 15); set ("eq_mid_freq", 900);
    set ("eq_low", 6); set ("ref_level", -30); set ("output", 12); set ("wow", 0); set ("trim", 49.6f);
    set ("fader", -10); set ("rec_cal", 1.5f); set ("pb_cal", -0.7f);
    set ("tape", 1); set ("speed", 1); set ("nr", 2);
    {
        juce::AudioBuffer<float> b (2, 512);
        juce::MidiBuffer m;
        for (int k = 0; k < 40; ++k)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float s = 0.25f * std::sin (0.07f * (float) (k * 512 + i));
                b.setSample (0, i, s); b.setSample (1, i, s * 0.3f);
            }
            p.processBlock (b, m);
        }
    }
    p.uiScale = 1.0f;
    std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
    auto* ed = static_cast<StripEditor*> (e.get());
    ed->tick();                 // the meter takes the level, as its timer would
    ed->pressKey (4);           // bypass on
    save (*e, out.getChildFile ("panel_moved_100.png"));
    std::cout << "bypass " << p.apvts.getRawParameterValue ("bypass")->load()
              << ", rec cal " << p.apvts.getRawParameterValue ("rec_cal")->load() << std::endl;
    ed->pickSwitch (0, 1); ed->pickSwitch (1, 0);
    std::cout << "tape " << p.apvts.getRawParameterValue ("tape")->load() << ", nr " << p.apvts.getRawParameterValue ("nr")->load() << std::endl;
    ed->pressKey (1);           // rec cal +0.1
    std::cout << "rec cal after + : " << p.apvts.getRawParameterValue ("rec_cal")->load() << std::endl;

    {
        p.uiScale = 1.0f;
        std::unique_ptr<juce::AudioProcessorEditor> e3 (p.createEditor());
        static_cast<StripEditor*> (e3.get())->showAbout();
        save (*e3, out.getChildFile ("panel_about_100.png"));
    }
    for (float sc : { 0.5f, 0.6f, 0.75f, 1.5f })
    {
        p.uiScale = sc;
        std::unique_ptr<juce::AudioProcessorEditor> e2 (p.createEditor());
        juce::Image img (juce::Image::ARGB, e2->getWidth(), e2->getHeight(), true);
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        for (int n = 0; n < 20; ++n) { juce::Graphics g (img); e2->paintEntireComponent (g, true); }
        std::cout << "one drawing of the panel at " << (int) (sc * 100) << " %: " << (juce::Time::getMillisecondCounterHiRes() - t0) / 20.0 << " ms" << std::endl;
    }
    return 0;
}
