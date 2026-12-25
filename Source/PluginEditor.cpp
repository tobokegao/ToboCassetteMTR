// Tobo Cassette MTR: the panel. Copyright (C) 2026 Tobokegao. Licensed under the GNU AGPL v3 or later.
#include "PluginEditor.h"
#include "BinaryData.h"

#ifndef JucePlugin_VersionString          // the test programs are not built as plug-ins
 #define JucePlugin_VersionString "test"
#endif

namespace
{
const int UW = 330, UH = 1240;                 // the strip in units (the renders are 2 pixels to a unit)
const float PPU = 2.0f;
const float TRAVEL = 143.0f;                   // the knobs turn 143 degrees each way (to the end values)
const float KHALF = 36.0f;                     // half the side of a cap's picture

struct KnobPlace { const char* id; int colour; float x, y; };
// colours: 0 red, 1 green, 2 white, 3 blue, 4 orange (as in strip_b2.py)
const KnobPlace KNOBS[10] = {
    { "hiss", 0, 50, 100 },  { "hum", 1, 145, 100 },
    { "eq_high", 2, 50, 225 },
    { "eq_mid", 2, 50, 340 }, { "eq_mid_freq", 3, 145, 340 },
    { "eq_low", 2, 50, 455 },
    { "ref_level", 4, 50, 585 }, { "output", 2, 145, 585 },
    { "wow", 4, 50, 705 },   { "trim", 2, 145, 705 } };

// slide switches (TAPE, NR): centre of the slot; the lever moves 17 per position
const float SWX[2] = { 72.0f, 166.0f }, SWY = 835.0f;
// keys: rec -, rec +, play -, play +, bypass (centre, size)
const juce::Rectangle<float> KEYS[5] = { { 218, 764, 42, 22 }, { 270, 764, 42, 22 }, { 218, 904, 42, 22 }, { 270, 904, 42, 22 },
                                         { 223, 1016, 84, 28 } };
const juce::Point<float> COLUMN_ON (200.0f, 20.0f);   // where the lit/pressed patch was rendered from
const juce::Rectangle<float> READOUT[2] = { { 217, 718, 96, 24 }, { 217, 858, 96, 24 } };
const juce::Colour DIGITS (0xffff4a2e);

// the tape meter: 26 segments a column from the bottom, left and right; what each needs to light (dB re the tape's reference)
const float THRESH[26] = { -30, -27, -24, -21, -18, -15, -12, -10, -8, -7, -6, -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 10 };
const float SEGX[2] = { 228.0f, 272.0f }, SEGW = 30.0f, SEGH = 14.0f;
float segY (int k) { return 598.0f - 21.6f * (float) k; }

// a patch of `img` (2 px a unit, its corner at `origin` in units) laid on the same place of the panel
void patch (juce::Graphics& g, const juce::Image& img, juce::Point<float> origin, juce::Rectangle<float> units)
{
    const auto src = ((units - origin) * PPU).getSmallestIntegerContainer().getIntersection (img.getBounds());
    if (src.isEmpty()) return;
    const auto at = origin + src.getPosition().toFloat() / PPU;
    g.drawImageTransformed (img.getClippedImage (src), juce::AffineTransform::scale (1.0f / PPU).translated (at));
}

juce::Image asset (const char* name)
{
    int size = 0;
    if (auto* d = BinaryData::getNamedResource (name, size)) return juce::ImageCache::getFromMemory (d, size);
    return {};
}
}

// ------------------------------------------------------------------------------------------------ knob caps
CapLook::CapLook (const char* colour)
{
    const juce::String n = juce::String ("cap_") + colour + "_png";
    strip = asset (n.toRawUTF8());
    if (strip.isValid() && strip.getWidth() > 0) frames = juce::jmax (1, strip.getHeight() / strip.getWidth());
}

void CapLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider&)
{
    if (! strip.isValid()) return;
    const int side = strip.getWidth();
    // the nearest rendered turn, turned by what is left (under 2.4 degrees: too little for its light to look wrong)
    const float at = juce::jlimit (0.0f, 1.0f, std::isfinite (pos) ? pos : 0.5f) * (float) (frames - 1);
    const int i = juce::jlimit (0, frames - 1, (int) std::lround (at));
    const float rest = (at - (float) i) * juce::degreesToRadians (2.0f * TRAVEL / (float) (frames - 1));
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (strip.getClippedImage ({ 0, i * side, side, side }),
                            juce::AffineTransform::scale ((float) w / (float) side, (float) h / (float) side)
                                .rotated (rest, (float) w * 0.5f, (float) h * 0.5f).translated ((float) x, (float) y));
}

// ------------------------------------------------------------------------------------------------ fader
// the printed scale (strip_b2.py): +10, 0, -10, -20, -30 and -inf (the parameter's -60) at these heights
static const float FDB[6] = { 10, 0, -10, -20, -30, -60 };
static const float FY[6] = { 969, 1010, 1073, 1112, 1132, 1161 };
static const float FX = 78.0f, FTOP = 877.0f;                 // the component's left-top is (FX - 26, FTOP)

float FaderControl::yOfDb (float db)
{
    db = juce::jlimit (-60.0f, 10.0f, db);
    for (int k = 0; k < 5; ++k)
        if (db >= FDB[k + 1]) return FY[k] + (FY[k + 1] - FY[k]) * (FDB[k] - db) / (FDB[k] - FDB[k + 1]);
    return FY[5];
}

float FaderControl::dbOfY (float y)
{
    y = juce::jlimit (FY[0], FY[5], y);
    for (int k = 0; k < 5; ++k)
        if (y <= FY[k + 1]) return FDB[k] + (FDB[k + 1] - FDB[k]) * (y - FY[k]) / (FY[k + 1] - FY[k]);
    return FDB[5];
}

FaderControl::FaderControl (juce::RangedAudioParameter& p, float& zoom)
    : prm (p), att (p, [this] (float v) { value = v; repaint(); }), Z (zoom)
{
    cap = asset ("fader_cap_png");
    att.sendInitialUpdate();
}

void FaderControl::paint (juce::Graphics& g)
{
    if (! cap.isValid()) return;
    g.addTransform (juce::AffineTransform::scale (Z));
    const float cy = yOfDb (value) - FTOP;
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    // a soft shadow under the cap (the cap's picture has none: it was rendered on its own)
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (juce::Rectangle<float> (4.0f, cy - 44.0f + 3.0f, 44.0f, 88.0f), 3.0f);
    g.setOpacity (1.0f);                     // an image is drawn with the current colour's opacity
    g.drawImageTransformed (cap, juce::AffineTransform::scale (1.0f / PPU).translated (0.0f, cy - 48.0f));
}

void FaderControl::set (float db) { value = juce::jlimit (-60.0f, 10.0f, db); att.setValueAsPartOfGesture (value); repaint(); }

void FaderControl::mouseDown (const juce::MouseEvent& e)
{
    att.beginGesture();
    const float y = e.position.y / Z + FTOP;
    if (std::abs (y - yOfDb (value)) > 44.0f) set (dbOfY (y));      // a click beside the cap moves it there
    grabY = e.position.y / Z; grabDb = value;
}

void FaderControl::mouseDrag (const juce::MouseEvent& e)
{
    const float fine = e.mods.isShiftDown() ? 0.25f : 1.0f;
    const float y0 = yOfDb (grabDb);
    set (dbOfY (y0 + (e.position.y / Z - grabY) * fine));
}

void FaderControl::mouseUp (const juce::MouseEvent&) { att.endGesture(); }

void FaderControl::mouseDoubleClick (const juce::MouseEvent&)
{
    att.setValueAsCompleteGesture (0.0f);
}

void FaderControl::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    att.setValueAsCompleteGesture (juce::jlimit (-60.0f, 10.0f, value + (w.deltaY > 0 ? 0.5f : -0.5f)));
}

// ------------------------------------------------------------------------------------------------ the panel
StripEditor::StripEditor (StripProcessor& p) : juce::AudioProcessorEditor (p), proc (p)
{
    base = asset ("base_png");
    columnOn = asset ("column_on_png");
    switches = asset ("switches_png");
    for (int k = 0; k < 10; ++k)
    {
        auto& s = knob[k];
        s.setLookAndFeel (&looks[KNOBS[k].colour]);
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (juce::degreesToRadians (-TRAVEL), juce::degreesToRadians (TRAVEL), true);
        s.setMouseDragSensitivity (260);
        s.setPopupDisplayEnabled (true, false, this);
        addAndMakeVisible (s);
        knobAtt[k] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, KNOBS[k].id, s);
        auto* q = proc.apvts.getParameter (KNOBS[k].id);
        s.setDoubleClickReturnValue (true, q->convertFrom0to1 (q->getDefaultValue()));
    }
    fader = std::make_unique<FaderControl> (*proc.apvts.getParameter ("fader"), Z);
    addAndMakeVisible (*fader);
    for (int s = 0; s < 2; ++s)
    {
        addAndMakeVisible (sw[s]);
        sw[s].setMouseCursor (juce::MouseCursor::PointingHandCursor);
        auto pick = [this, s] (const juce::MouseEvent& e)
        {
            const float dy = e.position.y / Z - 46.0f;                  // from the slot's centre
            pickSwitch (s, dy < -8.5f ? 0 : dy > 8.5f ? 2 : 1);
        };
        sw[s].onDown = pick; sw[s].onDrag = pick;
    }
    for (int k = 0; k < 5; ++k)
    {
        addAndMakeVisible (key[k]);
        key[k].setMouseCursor (juce::MouseCursor::PointingHandCursor);
        key[k].onDown = [this, k] (const juce::MouseEvent& e)
        {
            heldStep = e.mods.isShiftDown() ? 1.0f : 0.1f;
            pressKey (k);
        };
        key[k].onUp = [this] (const juce::MouseEvent&) { held = -1; repaint(); };
    }
    addChildComponent (about);
    setResizable (true, true);
    if (auto* c = getConstrainer())
    {
        c->setFixedAspectRatio ((double) UW / (double) UH);
        c->setSizeLimits ((int) std::lround (UW * StripProcessor::UI_MIN), (int) std::lround (UH * StripProcessor::UI_MIN),
                          (int) std::lround (UW * StripProcessor::UI_MAX), (int) std::lround (UH * StripProcessor::UI_MAX));
    }
    Z = juce::jlimit (StripProcessor::UI_MIN, StripProcessor::UI_MAX, proc.uiScale);
    setSize ((int) std::lround (UW * Z), (int) std::lround (UH * Z));
    startTimerHz (30);
}

StripEditor::~StripEditor()
{
    stopTimer();
    for (auto& s : knob) s.setLookAndFeel (nullptr);
}

float StripEditor::getParam (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }

void StripEditor::setParam (const char* id, float plain)
{
    if (auto* q = proc.apvts.getParameter (id))
    {
        q->beginChangeGesture();
        q->setValueNotifyingHost (q->convertTo0to1 (plain));
        q->endChangeGesture();
    }
}

// TAPE: 9.5 (tape on, 9.5 cm/s) / OFF (no tape) / 4.75; NR: ON / OFF / ENC (encoded, played without decoding)
int StripEditor::switchPos (int s) const
{
    if (s == 0) return getParam ("tape") < 0.5f ? 1 : (std::lround (getParam ("speed")) == 1 ? 2 : 0);
    const int nr = (int) std::lround (getParam ("nr"));
    return nr == 1 ? 0 : nr == 0 ? 1 : 2;
}

void StripEditor::pickSwitch (int s, int pos)
{
    if (switchPos (s) == pos) return;
    if (s == 0)
    {
        if (pos == 1) setParam ("tape", 0.0f);
        else { setParam ("speed", pos == 2 ? 1.0f : 0.0f); setParam ("tape", 1.0f); }
    }
    else setParam ("nr", pos == 0 ? 1.0f : pos == 1 ? 0.0f : 2.0f);
    repaint();
}

void StripEditor::stepCal (int k, float step)
{
    const char* id = k < 2 ? "rec_cal" : "pb_cal";
    const float v = std::round ((getParam (id) + ((k % 2) ? step : -step)) * 10.0f) / 10.0f;
    setParam (id, juce::jlimit (-6.0f, 6.0f, v));
}

void StripEditor::pressKey (int k)
{
    held = k; holdTicks = 0;
    if (k == 4) setParam ("bypass", getParam ("bypass") > 0.5f ? 0.0f : 1.0f);
    else stepCal (k, heldStep);
    repaint();
}

void StripEditor::timerCallback()
{
    // a held calibration key repeats after 0.4 s, ten times a second
    if (held >= 0 && held < 4 && ++holdTicks > 12 && holdTicks % 3 == 0) stepCal (held, heldStep);

    bool meterMoved = false;
    for (int c = 0; c < 2; ++c)
    {
        const float pk = proc.meter[c].exchange (0.0f);
        const float db = pk > 1.0e-6f ? 20.0f * std::log10 (pk) : -100.0f;
        const float v = juce::jmax (db, level[c] - 0.8f);              // falls about 24 dB a second
        if (std::abs (v - level[c]) > 0.01f) meterMoved = true;
        level[c] = juce::jmax (-100.0f, v);
    }
    const int s0 = switchPos (0), s1 = switchPos (1);
    const float c0 = getParam ("rec_cal"), c1 = getParam ("pb_cal");
    const bool byp = getParam ("bypass") > 0.5f;
    if (s0 != shownSw[0] || s1 != shownSw[1] || c0 != shownCal[0] || c1 != shownCal[1] || byp != shownBypass)
    {
        shownSw[0] = s0; shownSw[1] = s1; shownCal[0] = c0; shownCal[1] = c1; shownBypass = byp;
        repaint();
    }
    else if (meterMoved)
        repaint (juce::Rectangle<float> (214.0f, 36.0f, 104.0f, 584.0f).transformedBy (juce::AffineTransform::scale (Z)).getSmallestIntegerContainer());
}

void StripEditor::resized()
{
    if (getWidth() <= 0) return;
    Z = (float) getWidth() / (float) UW;
    proc.uiScale = juce::jlimit (StripProcessor::UI_MIN, StripProcessor::UI_MAX, Z);
    auto box = [this] (juce::Component& c, juce::Rectangle<float> r) { c.setBounds ((r * Z).toNearestInt()); };
    for (int k = 0; k < 10; ++k)
        box (knob[k], { KNOBS[k].x - KHALF, KNOBS[k].y - KHALF, KHALF * 2.0f, KHALF * 2.0f });
    box (*fader, { FX - 26.0f, FTOP, 52.0f, 376.0f });
    for (int s = 0; s < 2; ++s) box (sw[s], { SWX[s] - 16.0f, SWY - 46.0f, 32.0f, 92.0f });
    for (int k = 0; k < 5; ++k) box (key[k], KEYS[k]);
    about.zoom = Z;
    about.setBounds (getLocalBounds());
}

void StripEditor::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    if (base.isValid()) g.drawImage (base, getLocalBounds().toFloat());
    else g.fillAll (juce::Colour (0xff161617));
    g.addTransform (juce::AffineTransform::scale (Z));

    // the switches' levers: the rendered patch of each position
    if (switches.isValid())
        for (int s = 0; s < 2; ++s)
        {
            const int pos = juce::jlimit (0, 2, shownSw[s] < 0 ? switchPos (s) : shownSw[s]);
            const juce::Rectangle<int> src (s * 36 * 2, pos * 96 * 2, 36 * 2, 96 * 2);
            g.drawImageTransformed (switches.getClippedImage (src),
                                    juce::AffineTransform::scale (1.0f / PPU).translated (SWX[s] - 18.0f, SWY - 48.0f));
        }
    if (columnOn.isValid())
    {
        // the meter: lit segments from the lit picture
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < 26; ++k)
                if (level[c] >= THRESH[k])
                    patch (g, columnOn, COLUMN_ON, { SEGX[c] - 2.0f, segY (k) - SEGH * 0.5f - 2.0f, SEGW + 4.0f, SEGH + 4.0f });
        // keys held down, and BYPASS while it is on
        for (int k = 0; k < 5; ++k)
            if (held == k || (k == 4 && getParam ("bypass") > 0.5f))
            {
                g.setOpacity (1.0f);
                patch (g, columnOn, COLUMN_ON, KEYS[k].expanded (4.0f));
                g.setColour (juce::Colours::black.withAlpha (0.22f));       // pressed down: in the shade of its frame
                g.fillRect (KEYS[k]);
            }
    }
    // the calibration readouts
    g.setFont (juce::Font (juce::FontOptions ("Consolas", 17.0f, juce::Font::bold)));
    for (int r = 0; r < 2; ++r)
    {
        const float v = getParam (r == 0 ? "rec_cal" : "pb_cal");
        const juce::String s = (v > 0.04f ? "+" : v < -0.04f ? "-" : "+") + juce::String (std::abs (v), 1);
        g.setColour (DIGITS.withAlpha (0.35f));
        g.drawText (s, READOUT[r].translated (0.0f, 0.6f), juce::Justification::centred, false);
        g.setColour (DIGITS);
        g.drawText (s, READOUT[r], juce::Justification::centred, false);
    }
}

void StripEditor::mouseDown (const juce::MouseEvent& e)
{
    const auto u = e.position / Z;
    for (int r = 0; r < 2; ++r)
        if (READOUT[r].contains (u) && e.getNumberOfClicks() > 1) { setParam (r == 0 ? "rec_cal" : "pb_cal", 0.0f); return; }
    if (! e.mods.isPopupMenu()) return;
    juce::PopupMenu m;
    m.addSectionHeader ("Panel size");
    static const int pct[] = { 50, 60, 75, 100, 125, 150 };
    const float most = largestScale();
    for (int v : pct) m.addItem (v, juce::String (v) + "%", (float) v / 100.0f <= most + 0.001f, std::abs (proc.uiScale * 100.0f - (float) v) < 1.0f);
    m.addSeparator();
    m.addItem (1, "About Tobo Cassette MTR");
    juce::Component::SafePointer<StripEditor> self (this);
    m.showMenuAsync (juce::PopupMenu::Options(), [self] (int v)
    {
        if (self == nullptr) return;
        if (v == 1) self->showAbout();
        else if (v > 1) self->setZoom ((float) v / 100.0f);
    });
}

// a window taller than the screen is cut short by the host: no size is offered that does not fit
float StripEditor::largestScale() const
{
    const auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds());
    if (d == nullptr) return StripProcessor::UI_MAX;
    return juce::jlimit (StripProcessor::UI_MIN, StripProcessor::UI_MAX, (float) (d->userArea.getHeight() - 60) / (float) UH);
}

void StripEditor::setZoom (float scale)
{
    proc.uiScale = std::isfinite (scale) ? juce::jlimit (StripProcessor::UI_MIN, juce::jmax (StripProcessor::UI_MIN, largestScale()), scale) : StripProcessor::UI_DEFAULT;
    Z = proc.uiScale;
    setSize ((int) std::lround (UW * Z), (int) std::lround (UH * Z));
    resized();
    repaint();
}

// ------------------------------------------------------------------------------------------------ about
void StripAbout::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.6f));
    g.addTransform (juce::AffineTransform::scale (zoom));
    const juce::Rectangle<float> card (16.0f, 120.0f, 298.0f, 960.0f);
    g.setColour (juce::Colour (0xff17171a));
    g.fillRoundedRectangle (card, 10.0f);
    const juce::Colour ink (0xfff2f2ee), soft = ink.withAlpha (0.65f), orange (0xfffab928);
    auto text = [&g] (const juce::String& s, juce::Rectangle<float> r, float size, juce::Colour c, bool bold, juce::Justification j, int lines)
    {
        g.setColour (c);
        g.setFont (juce::Font (juce::FontOptions ("Arial", size, bold ? juce::Font::bold : juce::Font::plain)));
        g.drawFittedText (s, r.toNearestInt(), j, lines, 1.0f);
    };
    float y = card.getY() + 24.0f;
    const float x = card.getX() + 20.0f, w = card.getWidth() - 40.0f;
    text ("TOBO CASSETTE MTR", { x, y, w, 28.0f }, 24.0f, ink, true, juce::Justification::centred, 1); y += 32.0f;
    text (juce::String ("VERSION ") + JucePlugin_VersionString, { x, y, w, 18.0f }, 13.0f, orange, true, juce::Justification::centred, 1); y += 34.0f;
    text ("One input of a 1990s four-track cassette recorder as a plug-in: the preamp and EQ, the noise reduction, and the tape, "
          "modeled on the circuit and on measurements.", { x, y, w, 96.0f }, 15.0f, ink, false, juce::Justification::topLeft, 6); y += 108.0f;
    static const char* const lines[][2] = {
        { "HISS / HUM / WOW/FLUT", "How much tape noise, mains hum, and pitch wobble. 5 is the measured amount." },
        { "HI / MID / F-SHIFT / LOW", "The channel's EQ." },
        { "REF LEVEL", "The level (dBFS) that meets the tape's reference level. Lower drives the tape harder." },
        { "TRIM / FADER", "Preamp gain and the channel fader, before the EQ and the tape." },
        { "OUTPUT", "The final level. It does not change the sound." },
        { "TAPE / NR", "Tape speed 9.5 or 4.75 cm/s, or no tape. Noise reduction on, off, or encode only." },
        { "REC CAL / PLAY CAL", "Record and playback level trims. Hold a key to repeat; Shift for 1 dB steps." },
        { "BYPASS", "Passes the input through, delay-compensated, without a click." },
        { "", "Right-click the panel for its size. Double-click a control to reset it." } };
    for (auto& ln : lines)
    {
        if (ln[0][0] != 0) { text (ln[0], { x, y, w, 16.0f }, 12.5f, orange, true, juce::Justification::topLeft, 1); y += 17.0f; }
        text (ln[1], { x, y, w, 40.0f }, 13.0f, ink.withAlpha (0.92f), false, juce::Justification::topLeft, 3); y += 44.0f;
    }
    text ("An independent work, not affiliated with, endorsed by, or sponsored by any hardware manufacturer.",
          { x, card.getBottom() - 74.0f, w, 34.0f }, 11.5f, soft, false, juce::Justification::centred, 2);
    text ("(C) 2026 TOBOKEGAO - GNU AGPL v3 OR LATER", { x, card.getBottom() - 34.0f, w, 16.0f }, 11.0f, soft, true, juce::Justification::centred, 1);
}
