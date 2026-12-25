// Tobo Cassette MTR: the processor. Copyright (C) 2026 Tobokegao. Licensed under the GNU AGPL v3 or later.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Core.h"

class StripProcessor : public juce::AudioProcessor
{
public:
    StripProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    // "bypass" is not offered to the host as its bypass: REAPER then keeps it for itself and the panel's BYPASS key
    // could not turn it on (seen 2026-11-29). The host's own bypass stays separate (processBlockBypassed) and does
    // the same thing: the input, delayed by the latency, with a crossfade.

    const juce::String getName() const override { return "Tobo Cassette MTR"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> meter[2] { 0.0f, 0.0f };     // tape level peaks for the panel (it takes them and puts 0 back)
    static constexpr float UI_MIN = 0.5f, UI_MAX = 1.5f, UI_DEFAULT = 0.6f;   // 0.6: about 70 % of the height of a 1080 screen
    float uiScale = UI_DEFAULT;                           // pixels to a panel unit; kept with the session

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    mtr::Params readParams() const;
    void run (juce::AudioBuffer<float>&, bool hostBypass);
    mtr::Core core;
    // bypass: the input delayed by the latency, crossfaded with the processed signal
    juce::AudioBuffer<float> dryDelay, dryBlock;
    int dryPos = 0, latency = 0;
    double wet = 1.0, wetStep = 0.0;
    bool snapWet = true;                             // the first block after prepareToPlay starts without a fade

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StripProcessor)
};
