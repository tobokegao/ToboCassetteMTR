// Tobo Cassette MTR: the processor. Copyright (C) 2026 Tobokegao. Licensed under the GNU AGPL v3 or later.
#include "PluginProcessor.h"

StripProcessor::StripProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ToboCassetteMTR", layout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout StripProcessor::layout()
{
    using F = juce::AudioParameterFloat;
    using B = juce::AudioParameterBool;
    using R = juce::NormalisableRange<float>;
    auto db = juce::AudioParameterFloatAttributes().withLabel ("dB");
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<F> (juce::ParameterID { "trim", 1 }, "Trim", R (0.0f, 49.6f, 0.1f), 0.0f, db));
    l.add (std::make_unique<F> (juce::ParameterID { "fader", 1 }, "Fader", R (-60.0f, 10.0f, 0.1f, 2.0f), 0.0f, db));
    l.add (std::make_unique<F> (juce::ParameterID { "eq_high", 1 }, "EQ High", R (-15.0f, 15.0f, 0.1f), 0.0f, db));
    l.add (std::make_unique<F> (juce::ParameterID { "eq_mid", 1 }, "EQ Mid", R (-15.0f, 15.0f, 0.1f), 0.0f, db));
    l.add (std::make_unique<F> (juce::ParameterID { "eq_mid_freq", 1 }, "EQ Mid Freq", R (200.0f, 6000.0f, 1.0f, 0.3f), 1000.0f,
                                juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    l.add (std::make_unique<F> (juce::ParameterID { "eq_low", 1 }, "EQ Low", R (-15.0f, 15.0f, 0.1f), 0.0f, db));
    l.add (std::make_unique<B> (juce::ParameterID { "tape", 1 }, "Tape", true));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "speed", 1 }, "Tape Speed",
                                                          juce::StringArray { "9.5 cm/s", "4.75 cm/s (no NR)" }, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "nr", 1 }, "Noise Reduction",
                                                          juce::StringArray { "Off", "On", "Encode only" }, 1));
    l.add (std::make_unique<F> (juce::ParameterID { "rec_cal", 1 }, "Rec Cal", R (-6.0f, 6.0f, 0.1f), 0.0f, db));
    l.add (std::make_unique<F> (juce::ParameterID { "pb_cal", 1 }, "Play Cal", R (-6.0f, 6.0f, 0.1f), 0.0f, db));
    // amounts 0..10, 5 = the measured unit (hiss and hum: gain (a/5)^2, so 10 = +12 dB; wow: depth a/5)
    l.add (std::make_unique<F> (juce::ParameterID { "hiss", 2 }, "Hiss", R (0.0f, 10.0f, 0.1f), 5.0f));
    l.add (std::make_unique<F> (juce::ParameterID { "hum", 2 }, "Hum", R (0.0f, 10.0f, 0.1f), 0.0f));
    l.add (std::make_unique<F> (juce::ParameterID { "wow", 2 }, "Wow & Flutter", R (0.0f, 10.0f, 0.1f), 5.0f));
    l.add (std::make_unique<F> (juce::ParameterID { "ref_level", 1 }, "Reference Level", R (-30.0f, 0.0f, 0.5f), -18.0f,
                                juce::AudioParameterFloatAttributes().withLabel ("dBFS")));
    l.add (std::make_unique<F> (juce::ParameterID { "output", 1 }, "Output", R (-24.0f, 24.0f, 0.1f), 0.0f, db));
    l.add (std::make_unique<B> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
    return l;
}

mtr::Params StripProcessor::readParams() const
{
    auto v = [this] (const char* id) { return (double) apvts.getRawParameterValue (id)->load(); };
    mtr::Params p;
    p.trimDb = v ("trim"); p.faderMark = v ("fader");
    p.highDb = v ("eq_high"); p.midDb = v ("eq_mid"); p.midHz = v ("eq_mid_freq"); p.lowDb = v ("eq_low");
    p.tape = v ("tape") > 0.5; p.speed = (int) std::lround (v ("speed")); p.nr = (int) std::lround (v ("nr"));
    p.recCal = v ("rec_cal"); p.pbCal = v ("pb_cal");
    auto sq = [] (double a) { return (a / 5) * (a / 5); };
    p.hiss = sq (v ("hiss")); p.hum = sq (v ("hum")); p.wow = v ("wow") / 5;
    p.refDb = v ("ref_level"); p.outDb = v ("output");
    return p;
}

bool StripProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void StripProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    core.setParams (readParams());
    core.prepare (sampleRate, getTotalNumOutputChannels());
    latency = core.latencySamples();
    setLatencySamples (latency);
    dryDelay.setSize (getTotalNumOutputChannels(), latency + 1);
    dryDelay.clear();
    dryBlock.setSize (getTotalNumOutputChannels(), juce::jmax (1, samplesPerBlock));
    dryPos = 0;
    wet = apvts.getRawParameterValue ("bypass")->load() > 0.5f ? 0.0 : 1.0;
    wetStep = 1.0 / (0.012 * sampleRate);
    snapWet = true;
}

void StripProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) { run (buf, false); }
void StripProcessor::processBlockBypassed (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) { run (buf, true); }

void StripProcessor::run (juce::AudioBuffer<float>& buf, bool hostBypass)
{
    juce::ScopedNoDenormals noDenormals;
    const int nch = juce::jmin (buf.getNumChannels(), getTotalNumOutputChannels());
    const int n = buf.getNumSamples();
    if (dryBlock.getNumSamples() < n || dryBlock.getNumChannels() < nch)
        dryBlock.setSize (juce::jmax (nch, 1), n, false, false, true);     // a host that sends more than it said
    for (int c = 0; c < nch; ++c) dryBlock.copyFrom (c, 0, buf, c, 0, n);
    const bool bypass = hostBypass || apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    if (snapWet && n > 0) { wet = bypass ? 0.0 : 1.0; snapWet = false; }
    core.setParams (readParams());
    core.process (buf.getArrayOfWritePointers(), nch, n);     // bypassed too: started again from an old state it would click
    for (int c = 0; c < 2; ++c)
    {
        const float pk = (float) core.takePeak (juce::jmin (c, nch - 1));
        float was = meter[c].load();
        while (pk > was && ! meter[c].compare_exchange_weak (was, pk)) {}
    }
    const int L = dryDelay.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        wet = bypass ? juce::jmax (0.0, wet - wetStep) : juce::jmin (1.0, wet + wetStep);
        const double g = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::pi * wet);   // S-curve
        int rd = dryPos - latency; if (rd < 0) rd += L;
        for (int c = 0; c < nch; ++c)
        {
            const float x = dryBlock.getSample (c, i);
            dryDelay.setSample (c, dryPos, std::isfinite (x) ? x : 0.0f);
            const float d = dryDelay.getSample (c, rd);
            buf.setSample (c, i, (float) (g * buf.getSample (c, i) + (1.0 - g) * d));
        }
        if (++dryPos == L) dryPos = 0;
    }
}

void StripProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("uiScale", uiScale, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void StripProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto st = juce::ValueTree::fromXml (*xml);
            const float s = (float) (double) st.getProperty ("uiScale", (double) UI_DEFAULT);
            uiScale = std::isfinite (s) ? juce::jlimit (UI_MIN, UI_MAX, s) : UI_DEFAULT;
            apvts.replaceState (st);
        }
}

#ifndef MTR_NO_EDITOR
 #include "PluginEditor.h"
juce::AudioProcessorEditor* StripProcessor::createEditor() { return new StripEditor (*this); }
#else
juce::AudioProcessorEditor* StripProcessor::createEditor() { return new juce::GenericAudioProcessorEditor (*this); }
#endif

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StripProcessor(); }
