// Tobo Cassette MTR. Copyright (C) 2026 Tobokegao. Licensed under the GNU AGPL v3 or later.
// The plugin wrapper (StripProcessor) without a host: stereo, switches toggled mid-stream,
// bypass alignment, state save/restore, odd block sizes, non-finite input.
//   ProcTest            -> prints PASS/FAIL lines, exit code = number of failures
#include <cstdio>
#include <random>
#include "../Source/PluginProcessor.h"

static int fails = 0;
static void check(bool ok, const char* what, double v = 0) {
    std::printf("%s  %s (%g)\n", ok ? "PASS" : "FAIL", what, v);
    if (!ok) ++fails;
}

static void setParam(StripProcessor& p, const char* id, float plainValue) {
    auto* prm = p.apvts.getParameter(id);
    prm->setValueNotifyingHost(prm->convertTo0to1(plainValue));
}

int main() {
    juce::ScopedJuceInitialiser_GUI init;
    const double rate = 44100.0;
    const int block = 441;
    StripProcessor p;
    p.setPlayConfigDetails(2, 2, rate, block);
    p.prepareToPlay(rate, block);
    const int lat = p.getLatencySamples();
    std::printf("latency %d\n", lat);

    // a two-tone test signal (steady, so a click shows up as a jump in the derivative)
    const int total = (int)rate * 7;
    std::vector<float> inL(total), inR(total), outL(total), outR(total);
    for (int i = 0; i < total; ++i) {
        double t = i / rate;
        inL[i] = (float)(0.1 * std::sin(2 * juce::MathConstants<double>::pi * 220 * t) + 0.03 * std::sin(2 * juce::MathConstants<double>::pi * 3100 * t));
        inR[i] = (float)(0.1 * std::sin(2 * juce::MathConstants<double>::pi * 330 * t));
    }
    // switch events: (sample, id, value)
    struct Ev { int at; const char* id; float v; };
    std::vector<Ev> ev = {
        {(int)(1.0 * rate), "tape", 0}, {(int)(1.4 * rate), "tape", 1},
        {(int)(1.8 * rate), "nr", 0}, {(int)(2.2 * rate), "nr", 2}, {(int)(2.6 * rate), "nr", 1},
        {(int)(3.0 * rate), "hum", 5}, {(int)(3.2 * rate), "hum", 0},
        {(int)(3.4 * rate), "wow", 0}, {(int)(3.6 * rate), "wow", 5},
        {(int)(3.8 * rate), "speed", 1}, {(int)(4.0 * rate), "nr", 2}, {(int)(4.2 * rate), "speed", 0},
        {(int)(4.4 * rate), "nr", 1},
        {(int)(4.6 * rate), "eq_high", 12}, {(int)(4.8 * rate), "eq_mid_freq", 4000},
        {(int)(5.0 * rate), "bypass", 1},
    };
    // everything noiseless for the click test: hiss off
    setParam(p, "hiss", 0);
    size_t e = 0;
    juce::MidiBuffer midi;
    std::mt19937 rng(1);
    int pos = 0;
    while (pos < total) {
        int n = std::min(total - pos, block);
        while (e < ev.size() && ev[e].at <= pos) { setParam(p, ev[e].id, ev[e].v); ++e; }
        juce::AudioBuffer<float> b(2, n);
        b.copyFrom(0, 0, inL.data() + pos, n); b.copyFrom(1, 0, inR.data() + pos, n);
        p.processBlock(b, midi);
        std::copy(b.getReadPointer(0), b.getReadPointer(0) + n, outL.begin() + pos);
        std::copy(b.getReadPointer(1), b.getReadPointer(1) + n, outR.begin() + pos);
        pos += n;
    }
    bool finite = true;
    for (int i = 0; i < total; ++i) finite &= std::isfinite(outL[i]) && std::isfinite(outR[i]);
    check(finite, "output finite through all switches");

    // clicks: the largest sample-to-sample step after 0.5 s, compared with a steady stretch
    auto maxStep = [&](const std::vector<float>& y, int a, int b2) {
        double m = 0; for (int i = a + 1; i < b2; ++i) m = std::max(m, (double)std::abs(y[i] - y[i - 1])); return m; };
    // per switch: the largest step around it vs the larger of the settled stretches before and after
    // (a switch may change the sound, e.g. EQ High +12 dB, so the steady step size can change too)
    double worst = 0; const char* worstId = "";
    for (auto& v : ev) {
        if (std::string(v.id) == "bypass") continue;
        const int t = v.at;
        const double around = maxStep(outL, t - (int)(0.01 * rate), t + (int)(0.06 * rate));
        const double before = maxStep(outL, t - (int)(0.15 * rate), t - (int)(0.05 * rate));
        const double after = maxStep(outL, t + (int)(0.10 * rate), t + (int)(0.19 * rate));
        const double r = around / std::max(before, after);
        std::printf("   switch %-12s at %.1f s: largest step / settled %.2f\n", v.id, t / rate, r);
        if (r > worst) { worst = r; worstId = v.id; }
    }
    check(worst < 1.3, "no step at the switches (worst ratio)", worst);
    (void)worstId;

    // bypass: well after the fade, output == input delayed by the latency
    double err = 0;
    for (int i = (int)(5.4 * rate); i < total; ++i) err = std::max(err, (double)std::abs(outL[i] - inL[i - lat]));
    check(err < 1e-6, "bypassed output = input delayed by the reported latency (max error)", err);

    // the host's own bypass (processBlockBypassed), switched on and off in the middle: same delay, no click
    for (double r : {44100.0, 48000.0, 96000.0, 192000.0}) {
        StripProcessor h;
        setParam(h, "hiss", 0); setParam(h, "wow", 0);
        h.setPlayConfigDetails(2, 2, r, 512);
        h.prepareToPlay(r, 512);
        const int hl = h.getLatencySamples(), len = (int)(r * 1.5), on = (int)(r * 0.8), off = (int)(r * 1.2);
        std::vector<float> x(len), y(len);
        for (int i = 0; i < len; ++i) x[i] = (float)(0.1 * std::sin(2 * juce::MathConstants<double>::pi * 220 * i / r));
        int from = -1, to = -1;
        std::mt19937 rg(3);
        for (int at = 0; at < len;) {
            const int n = std::min(len - at, 1 + (int)(rg() % 700));
            juce::AudioBuffer<float> hb(2, n);
            for (int c = 0; c < 2; ++c) hb.copyFrom(c, 0, x.data() + at, n);
            const bool byp = at >= on && at < off;
            if (byp && from < 0) from = at;
            if (!byp && from >= 0 && to < 0) to = at;
            if (byp) h.processBlockBypassed(hb, midi); else h.processBlock(hb, midi);
            std::copy(hb.getReadPointer(0), hb.getReadPointer(0) + n, y.begin() + at);
            at += n;
        }
        double he = 0;
        for (int i = from + (int)(0.013 * r); i < to; ++i) he = std::max(he, (double)std::abs(y[i] - x[i - hl]));
        std::printf("   %.0f Hz, delay %d:\n", r, hl);
        check(he < 1e-6, "host bypass: output = input delayed by the reported latency (max error)", he);
        const double settled = std::max(maxStep(y, from - (int)(0.1 * r), from - 10), maxStep(y, from + (int)(0.05 * r), to - 10));
        const double sw = maxStep(y, from - 10, from + (int)(0.02 * r)) / settled;
        check(sw < 1.3, "host bypass on: no step (ratio to settled)", sw);
        const double sw2 = maxStep(y, to - 10, to + (int)(0.02 * r)) / settled;
        check(sw2 < 1.3, "host bypass off: no step (ratio to settled)", sw2);
    }

    // the saturation of the tape and the clipping of the preamp do not fold back: a hard 9 kHz tone, what comes out between
    // its harmonics (3 and 15 kHz)
    for (const bool preamp : { false, true }) {
        StripProcessor f;
        setParam(f, "hiss", 0); setParam(f, "wow", 0); setParam(f, "hum", 0); setParam(f, "nr", 0);
        if (preamp) { setParam(f, "tape", 0); setParam(f, "trim", 20); }
        f.setPlayConfigDetails(2, 2, 48000.0, 480);
        f.prepareToPlay(48000.0, 480);
        const int len = 96000;
        std::vector<float> y(len);
        for (int at = 0; at < len; at += 480) {
            juce::AudioBuffer<float> fb(2, 480);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 480; ++i) fb.setSample(c, i, (float)(0.5 * std::sin(2 * juce::MathConstants<double>::pi * 9000 * (at + i) / 48000)));
            f.processBlock(fb, midi);
            std::copy(fb.getReadPointer(0), fb.getReadPointer(0) + 480, y.begin() + at);
        }
        auto level = [&](double hz) {       // the last second: whole cycles of every tone looked at
            double a = 0, b2 = 0;
            for (int i = len - 48000; i < len; ++i) { const double w = 2 * juce::MathConstants<double>::pi * hz * i / 48000; a += y[i] * std::cos(w); b2 += y[i] * std::sin(w); }
            return 20 * std::log10(std::sqrt(a * a + b2 * b2) / 24000 + 1e-12); };
        const double folded = std::max(level(3000), level(15000)) - level(9000);
        check(folded < (preamp ? -50 : -80), preamp ? "9 kHz at -6 dBFS, tape off, TRIM 20: tones folded back, dB" : "9 kHz at -6 dBFS: tones folded back, dB against the tone", folded);
    }

    // state: save, change, restore
    juce::MemoryBlock mb;
    p.getStateInformation(mb);
    setParam(p, "eq_low", -7); setParam(p, "nr", 0); setParam(p, "trim", 20);
    p.setStateInformation(mb.getData(), (int)mb.getSize());
    auto val = [&](const char* id) { return p.apvts.getRawParameterValue(id)->load(); };
    check(std::abs(val("eq_low")) < 1e-3 && std::abs(val("nr") - 1) < 1e-3 && std::abs(val("trim")) < 1e-3 &&
          std::abs(val("eq_high") - 12) < 0.05 && std::abs(val("bypass") - 1) < 1e-3, "state restored");
    // garbage state must not crash
    const char junk[] = "not a state";
    p.setStateInformation(junk, sizeof(junk));
    check(true, "garbage state ignored");

    // odd block sizes, NaN/inf input, extreme knobs, mono
    setParam(p, "bypass", 0); setParam(p, "trim", 49.6f); setParam(p, "fader", 10); setParam(p, "eq_low", 15);
    setParam(p, "eq_high", 15); setParam(p, "eq_mid", 15); setParam(p, "rec_cal", 6); setParam(p, "ref_level", 0);
    finite = true;
    for (int k = 0; k < 400; ++k) {
        int n = 1 + (int)(rng() % 2000);
        juce::AudioBuffer<float> b(2, n);
        for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) b.setSample(c, i, (float)((int)(rng() % 2001) - 1000) / 500.0f);
        if (k == 10) b.setSample(0, 0, std::numeric_limits<float>::quiet_NaN());
        if (k == 11) b.setSample(1, 0, std::numeric_limits<float>::infinity());
        p.processBlock(b, midi);
        for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) finite &= std::isfinite(b.getSample(c, i)) && std::abs(b.getSample(c, i)) < 100.0f;
    }
    check(finite, "extreme settings, +-2 full-scale noise, odd blocks, NaN/inf input: output finite and bounded");

    StripProcessor m;
    m.setPlayConfigDetails(1, 1, 48000.0, 64);
    m.prepareToPlay(48000.0, 64);
    juce::AudioBuffer<float> b(1, 64);
    finite = true;
    for (int k = 0; k < 1000; ++k) {
        for (int i = 0; i < 64; ++i) b.setSample(0, i, 0.1f * std::sin(0.05f * (k * 64 + i)));
        m.processBlock(b, midi);
        for (int i = 0; i < 64; ++i) finite &= std::isfinite(b.getSample(0, i));
    }
    check(finite, "mono at 48 kHz");
    for (double r : {88200.0, 176400.0, 192000.0}) {
        StripProcessor q;
        q.setPlayConfigDetails(2, 2, r, 256);
        q.prepareToPlay(r, 256);
        std::printf("latency at %.0f Hz: %d\n", r, q.getLatencySamples());
    }
    // stopped paths: a woken path (reset, 30 ms unheard) against the same core with every path running.
    // The switch itself is ~50 ms later with stopped paths; from 0.2 s after it the two must agree closely.
    {
        const double r2 = 44100.0;
        const int len = (int)(r2 * 5.2), blk = 256;
        std::vector<float> x(len);
        for (int i = 0; i < len; ++i) {
            double t = i / r2, env = 0.6 + 0.4 * std::sin(2 * juce::MathConstants<double>::pi * 1.3 * t);
            x[i] = (float)(env * (0.15 * std::sin(2 * juce::MathConstants<double>::pi * 110 * t) +
                                  0.05 * std::sin(2 * juce::MathConstants<double>::pi * 1700 * t) +
                                  0.02 * std::sin(2 * juce::MathConstants<double>::pi * 7300 * t)));
        }
        struct Sw { double at; int what, v; };   // what: 0 tape, 1 nr, 2 speed
        std::vector<Sw> sw = {{0.6, 1, 0}, {1.2, 1, 1}, {1.8, 2, 1}, {2.4, 2, 0}, {3.0, 1, 2}, {3.6, 0, 0}, {4.2, 0, 1}};
        std::vector<float> out[2];
        double cpu[2];
        for (int mode = 0; mode < 2; ++mode) {
            mtr::Core c; c.idle = mode == 1;
            mtr::Params prm; prm.hiss = 0;
            c.setParams(prm); c.prepare(r2, 1);
            out[mode] = x;
            size_t e2 = 0;
            auto t0 = juce::Time::getMillisecondCounterHiRes();
            for (int pos2 = 0; pos2 < len; pos2 += blk) {
                while (e2 < sw.size() && (int)(sw[e2].at * r2) <= pos2) {
                    if (sw[e2].what == 0) prm.tape = sw[e2].v != 0; else if (sw[e2].what == 1) prm.nr = sw[e2].v; else prm.speed = sw[e2].v;
                    c.setParams(prm); ++e2;
                }
                float* ch[1] = {out[mode].data() + pos2};
                c.process(ch, 1, std::min(blk, len - pos2));
            }
            cpu[mode] = (juce::Time::getMillisecondCounterHiRes() - t0) / (len / r2 * 1000.0) * 100.0;
        }
        double peak = 0; for (float v : out[0]) peak = std::max(peak, (double)std::abs(v));
        double worstSettled = -400;
        for (auto& v : sw) {
            double m = 0;
            for (int i = (int)((v.at + 0.20) * r2); i < (int)((v.at + 0.55) * r2) && i < len; ++i) m = std::max(m, (double)std::abs(out[0][i] - out[1][i]));
            double dbv = 20 * std::log10(m / peak + 1e-30);
            std::printf("   switch %d->%d at %.1f s: stopped-path core vs all-running core, 0.20-0.55 s later: %.1f dB re peak\n", v.what, v.v, v.at, dbv);
            worstSettled = std::max(worstSettled, dbv);
            std::printf("     per 50 ms:");
            for (int w = 0; w < 12; ++w) {
                double mm = 0;
                for (int i = (int)((v.at + 0.05 * w) * r2); i < (int)((v.at + 0.05 * (w + 1)) * r2) && i < len; ++i) mm = std::max(mm, (double)std::abs(out[0][i] - out[1][i]));
                std::printf(" %.0f", 20 * std::log10(mm / peak + 1e-30));
            }
            std::printf("\n");
        }
        check(worstSettled < -60, "woken paths settle onto the always-running result (worst dB)", worstSettled);
        std::printf("   CPU in this run (NR on, wow on): all paths %.2f %%, stopped paths %.2f %% of one core\n", cpu[0], cpu[1]);
    }
    std::printf("%d failure(s)\n", fails);
    return fails;
}
