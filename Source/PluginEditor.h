// Tobo Cassette MTR: the panel. Copyright (C) 2026 Tobokegao. Licensed under the GNU AGPL v3 or later.
// One input strip of a 1990s cassette multitrack seen from straight above, rendered from a 3D model
// (gui/blender/strip_b2.py, built into Assets/ by gui/blender/make_assets.py): the still panel, the knob caps
// turned in 61 steps, the slide switches in their three positions, the fader cap, and the lit meter and pressed keys.
// Everything is placed in panel units (the strip is 330 x 1240); one unit is Z pixels.
#pragma once
#include "PluginProcessor.h"

// a knob: its cap and pointer from a strip of rendered turns
class CapLook : public juce::LookAndFeel_V4
{
public:
    explicit CapLook (const char* colour);
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
private:
    juce::Image strip;
    int frames = 61;
};

// the fader: its cap drawn where the value puts it on the printed scale (not linear: the scale is not)
class FaderControl : public juce::Component
{
public:
    FaderControl (juce::RangedAudioParameter&, float& zoom);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    static float yOfDb (float db);          // panel units
    static float dbOfY (float y);
private:
    void set (float db);
    juce::RangedAudioParameter& prm;
    juce::ParameterAttachment att;
    float& Z;
    float value = 0.0f, grabY = 0.0f, grabDb = 0.0f;
    juce::Image cap;
};

// a three-way slide switch or a key: the panel draws it; this only takes the mouse
class Spot : public juce::Component
{
public:
    std::function<void (const juce::MouseEvent&)> onDown, onUp, onDrag, onDouble;
    void mouseDown (const juce::MouseEvent& e) override { if (onDown) onDown (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (onUp) onUp (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (onDrag) onDrag (e); }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (onDouble) onDouble (e); }
};

// the page about the plug-in, laid over the panel; a click anywhere puts it away
class StripAbout : public juce::Component
{
public:
    float zoom = StripProcessor::UI_DEFAULT;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
};

class StripEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit StripEditor (StripProcessor&);
    ~StripEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;        // right click on the panel: its size
    void setZoom (float scale);
    float largestScale() const;
    // for tests: press a key (0..3 = rec -, rec +, play -, play +; 4 = bypass) or a switch position (sw 0/1, pos 0..2)
    void pressKey (int k);
    void pickSwitch (int sw, int pos);
    void tick() { timerCallback(); }
    void showAbout() { about.setVisible (true); about.toFront (false); }

private:
    void timerCallback() override;
    void setParam (const char* id, float plain);
    float getParam (const char* id) const;
    int switchPos (int sw) const;
    void stepCal (int k, float step);

    StripProcessor& proc;
    float Z = StripProcessor::UI_DEFAULT;
    CapLook looks[5] { CapLook ("red"), CapLook ("green"), CapLook ("white"), CapLook ("blue"), CapLook ("orange") };
    juce::Slider knob[10];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> knobAtt[10];
    std::unique_ptr<FaderControl> fader;
    Spot sw[2], key[5];
    StripAbout about;
    juce::Image base, columnOn, switches;
    int held = -1, holdTicks = 0;           // the key being held (repeats after a moment)
    float heldStep = 0.1f;
    float level[2] { -100.0f, -100.0f };    // meter, dB, falling
    int shownSw[2] { -1, -1 };
    float shownCal[2] { 99.0f, 99.0f };
    bool shownBypass = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StripEditor)
};
