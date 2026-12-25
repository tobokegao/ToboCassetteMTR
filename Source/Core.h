// Tobo Cassette MTR. Copyright (C) 2026 Tobokegao. Licensed under the GNU AGPL v3 or later.
// Whole processor: host rate <-> 96 kHz core (strip -> [tape | NR + tape + decoder] -> hum).
// The switches crossfade between paths. A path that is not heard (weight settled at 0) is stopped;
// when it is needed again it is reset, its input fades in, and it runs unheard for WARM samples; only
// then does the crossfade start (a switch takes effect ~50 ms late). Core::idle = false keeps every
// path running. The fade-in matters for the NR: a cold encoder hit by a sudden full-level signal
// overcharges its control and the decoded sound differs for ~0.3 s; a gradual start does not.
#pragma once
#include <cmath>
#include <vector>
#include "Resampler.h"
#include "Strip.h"

namespace mtr {

struct Params {
    double refDb = -18;        // dBFS peak of a sine at the nominal level (-10 dBV = the tape reference level)
    double trimDb = 0;         // preamp gain incl. the difference stage, 0..49.6
    double faderMark = 0;      // panel marks, -60..+10 (0 = unity through the strip)
    double lowDb = 0, midDb = 0, midHz = 1000, highDb = 0;
    bool tape = true;
    int speed = 0;             // 0 = 9.5 cm/s, 1 = 4.75 cm/s (no NR at this speed: nr is ignored)
    int nr = 1;                // 0 = off, 1 = on (encode + decode), 2 = encoded tape played without decoding
    double recCal = 0, pbCal = 0;   // dB
    double hiss = 1, hum = 0, wow = 1;   // amounts as gains: 1 = the measured unit, 0 = none
    double outDb = 0;
};

constexpr double NOMINAL_V = 0.31622776601683794;   // -10 dBV rms = 1.0 in tape units

struct Smooth {
    double y = 0, a = 0;
    void init(double v, double tau) { y = v; a = 1 - std::exp(-1 / (tau * FS)); }
    inline double run(double target) {
        y += a * (target - y);
        if (std::abs(target - y) < 1e-9 * (1.0 + std::abs(target))) y = target;   // settle exactly
        return y;
    }
};

struct Channel {
    Resampler up, down;
    Strip strip;
    Compander enc, dec;
    Tape tapeA, tapeB, tapeS;             // NR off, NR (encoded), 4.75 cm/s
    std::vector<double> dryDl; int dryPos = 0;
    std::vector<double> core;              // 96 kHz samples of this host step
    std::vector<double> outRing; int64_t produced = 0;
    double peak = 0;                       // the largest level into the tape since the panel last looked (tape units x rec cal)
    explicit Channel(uint64_t seed) : tapeA(seed * 3 + 1), tapeB(seed * 3 + 2), tapeS(seed * 3 + 3, speed475()) {}
    // paths: 0 = NR off tape, 1 = NR (encoder, tape, decoder), 2 = 4.75 cm/s tape
    void resetPath(int p, uint64_t seed) {
        if (p == 0) tapeA.reset(seed * 3 + 1);
        else if (p == 1) { enc = Compander{}; dec = Compander{}; tapeB.reset(seed * 3 + 2); }
        else tapeS.reset(seed * 3 + 3);
    }
    void resetState(uint64_t seed) {
        strip.reset(); enc = Compander{}; dec = Compander{};
        tapeA.reset(seed * 3 + 1); tapeB.reset(seed * 3 + 2); tapeS.reset(seed * 3 + 3);
        std::fill(dryDl.begin(), dryDl.end(), 0.0); dryPos = 0;
    }
};

class Core {
public:
    void prepare(double hostRate, int numChannels) {
        host = (int)std::lround(hostRate);
        (void)SatOversampler::kernel(2);    // these tables too
        (void)Tape::sinc();                 // build the interpolation table here, not on the audio thread
        chans.clear();
        chans.reserve(numChannels);
        for (int c = 0; c < numChannels; ++c) {
            chans.emplace_back((uint64_t)c);
            auto& ch = chans.back();
            ch.up.prepare(host, 96000);
            ch.down.prepare(96000, host);
            ch.dryDl.assign(coeffs::FLUT_BASE, 0.0);
            ch.tapeA.osf = ch.tapeB.osf = ch.tapeS.osf = satOversampling;
            ch.strip.stages = clipStages;
            ch.core.reserve(16);
            ch.outRing.assign(1 << 14, 0.0);
            ch.produced = 0;
        }
        flutter.reset(12345);
        humPhase = 0;
        // ring: host output n = produced sample n - ringDelay. Produced samples lag the host count by
        // the resamplers' look-ahead (their kernels are centred, so they add no other delay).
        // The tape's base delay is inside the signal itself. Reported latency = both.
        double r = 96000.0 / host;
        bool pass = chans.empty() || chans[0].up.passthrough;
        double lag = pass ? 0.0 : chans[0].up.half + chans[0].down.half / r;
        ringDelay = pass ? 0 : (int)std::ceil(lag) + 2;
        latency = ringDelay + (int)std::lround((coeffs::FLUT_BASE + clipStages * SatOversampler::DELAY) / r);
        hostCount = 0;
        initSmoothers();
    }
    int latencySamples() const { return latency; }
    int satOversampling = 4;                // of the tape's saturation: 1 (up to 0.1.1), 2 or 4 times 96 kHz; set before prepare()
    int clipStages = 3;                     // of the strip's clipping, at 4 times 96 kHz: 0 (up to 0.1.2) .. 3 = all; 11 samples of 96 kHz of delay each; set before prepare()
    bool idle = true;                       // stop the paths that are not heard (tests can turn it off)
    static constexpr int WARM = 4800;       // 50 ms at 96 kHz: a woken path runs unheard this long
    static constexpr int RAMP = 3840;       // its input fades in over the first 40 ms (no cold onset for the NR's control)
    void setParams(const Params& p) { prm = p; tgt = targets(); weights(wt); }
    // the tape meter: the peak since the last call, 1.0 = the tape's reference level (0 dB on the meter)
    double takePeak(int c) {
        if (c < 0 || c >= (int)chans.size()) return 0.0;
        const double v = chans[c].peak; chans[c].peak = 0; return v;
    }

    // in place, n host samples per channel
    void process(float* const* io, int numCh, int n) {
        numCh = std::min(numCh, (int)chans.size());
        if (numCh <= 0) return;
        for (int i = 0; i < n; ++i) {
            for (int c = 0; c < numCh; ++c) {
                auto& ch = chans[c];
                double x = io[c][i];
                if (!std::isfinite(x)) x = 0.0;
                ch.core.clear();
                ch.up.push(x, [&](double v) { ch.core.push_back(v); });
            }
            size_t k = chans[0].core.size();
            for (size_t j = 0; j < k; ++j) {
                stepParams();
                double off = flutter.next(true) * sWow.y;
                double hum = humSample() * sHum.y;
                for (int c = 0; c < numCh; ++c) {
                    auto& ch = chans[c];
                    double y = coreSample(ch, j < ch.core.size() ? ch.core[j] : 0.0, off, hum);
                    if (!std::isfinite(y)) { ch.resetState(c); y = 0.0; }
                    ch.down.push(y, [&](double v) { ch.outRing[ch.produced & (ch.outRing.size() - 1)] = v; ++ch.produced; });
                }
            }
            int64_t want = hostCount - ringDelay;
            for (int c = 0; c < numCh; ++c) {
                auto& ch = chans[c];
                double v = (want >= 0 && want < ch.produced) ? ch.outRing[want & (ch.outRing.size() - 1)] : 0.0;
                io[c][i] = (float)v;
            }
            ++hostCount;
        }
    }

private:
    int host = 48000, latency = 0, ringDelay = 0;
    int64_t hostCount = 0;
    std::vector<Channel> chans;
    Flutter flutter;
    double humPhase = 0;
    Params prm;
    Smooth sTrim, sFader, sMidA, sMidRv, sLow, sHigh, sRef, sOut, sRec, sPb;
    Smooth wDry, wOff, wEnc, wOn, wSlow, sHiss, sHum, sWow;
    int paramCount = 0;
    struct Targets { double midA, midRv, low, high; };
    Targets tgt{};
    double wt[5] = {};       // weights the knobs ask for: dry, NR off, encode only, NR on, 4.75
    double wEff[5] = {};     // what the smoothers head for (held while a woken path warms up)
    bool pathOn[3] = {true, true, true};
    int pathWarm[3] = {0, 0, 0};
    double ramp[3] = {1, 1, 1};
    // gains derived from the smoothed dB values, recomputed only when those move
    double gKey[4] = {NAN, NAN, NAN, NAN};
    double vscale = 1, outScale = 1, recG = 1, pbG = 1;

    void initSmoothers() {
        tgt = targets(); weights(wt);
        auto t = tgt;
        sTrim.init(prm.trimDb, 0.02); sFader.init(prm.faderMark, 0.02);
        sMidA.init(t.midA, 0.02); sMidRv.init(std::log(t.midRv + 1.0), 0.02);
        sLow.init(t.low, 0.02); sHigh.init(t.high, 0.02);
        sRef.init(prm.refDb, 0.02); sOut.init(prm.outDb, 0.02);
        sRec.init(prm.recCal, 0.02); sPb.init(prm.pbCal, 0.02);
        double w[5]; weights(w);
        for (int k = 0; k < 5; ++k) wEff[k] = w[k];
        for (int p = 0; p < 3; ++p) { pathOn[p] = !idle || pathWanted(p, w); pathWarm[p] = 0; }
        wDry.init(w[0], 0.004); wOff.init(w[1], 0.004); wEnc.init(w[2], 0.004); wOn.init(w[3], 0.004);
        wSlow.init(w[4], 0.004);
        sHiss.init(prm.hiss, 0.004); sHum.init(prm.hum, 0.004); sWow.init(prm.wow, 0.05);
        for (auto& ch : chans) applyStrip(ch);
    }
    Targets targets() const {
        return {midPos(prm.midDb), midRv(std::clamp(prm.midHz, 150.0, 7000.0)), lowPos(prm.lowDb), highPos(prm.highDb)};
    }
    void weights(double* w) const {
        w[0] = w[1] = w[2] = w[3] = w[4] = 0;
        if (!prm.tape) w[0] = 1;
        else if (prm.speed == 1) w[4] = 1;
        else if (prm.nr == 0) w[1] = 1;
        else if (prm.nr == 2) w[2] = 1;
        else w[3] = 1;
    }
    void applyStrip(Channel& ch) {
        StripSettings s{sTrim.y, sFader.y, sMidA.y, std::exp(sMidRv.y) - 1.0, sLow.y, sHigh.y};
        ch.strip.apply(s);
    }
    inline void stepParams() {
        const auto& t = tgt;
        sTrim.run(prm.trimDb); sFader.run(prm.faderMark);
        sMidA.run(t.midA); sMidRv.run(std::log(t.midRv + 1.0)); sLow.run(t.low); sHigh.run(t.high);
        sRef.run(prm.refDb); sOut.run(prm.outDb); sRec.run(prm.recCal); sPb.run(prm.pbCal);
        updatePaths();
        wDry.run(wEff[0]); wOff.run(wEff[1]); wEnc.run(wEff[2]); wOn.run(wEff[3]); wSlow.run(wEff[4]);
        sHiss.run(prm.hiss); sHum.run(prm.hum); sWow.run(prm.wow);
        if (!(gKey[0] == sRef.y && gKey[1] == sOut.y)) {
            gKey[0] = sRef.y; gKey[1] = sOut.y;
            vscale = NOMINAL_V * std::sqrt(2.0) / std::pow(10.0, sRef.y / 20);     // digital -> volts
            outScale = NOMINAL_V / vscale * std::pow(10.0, sOut.y / 20);
        }
        if (!(gKey[2] == sRec.y)) { gKey[2] = sRec.y; recG = std::pow(10.0, sRec.y / 20); }
        if (!(gKey[3] == sPb.y)) { gKey[3] = sPb.y; pbG = std::pow(10.0, sPb.y / 20); }
        if (++paramCount >= 32) {            // Strip::apply rebuilds only what changed
            paramCount = 0;
            for (auto& ch : chans) applyStrip(ch);
        }
    }
    static bool pathWanted(int p, const double* w) {
        return p == 0 ? w[1] > 0 : p == 1 ? (w[2] > 0 || w[3] > 0) : w[4] > 0;
    }
    // once per 96 kHz sample, before the weights move
    inline void updatePaths() {
        const double cur[5] = {wDry.y, wOff.y, wEnc.y, wOn.y, wSlow.y};
        bool ready = true;
        for (int p = 0; p < 3; ++p) {
            const bool want = pathWanted(p, wt), heard = pathWanted(p, cur) || pathWanted(p, wEff);
            if (want && !pathOn[p]) {
                pathOn[p] = true; pathWarm[p] = WARM;
                for (size_t c = 0; c < chans.size(); ++c) chans[c].resetPath(p, c);
            }
            if (pathWarm[p] > 0) { --pathWarm[p]; ready = false; }
            const int done = WARM - pathWarm[p];          // samples since the wake (WARM when settled)
            ramp[p] = done >= RAMP ? 1.0 : 0.5 - 0.5 * std::cos(PI * done / RAMP);
            if (idle && pathOn[p] && !want && !heard && pathWarm[p] == 0) pathOn[p] = false;
        }
        if (ready) for (int k = 0; k < 5; ++k) wEff[k] = wt[k];
    }
    inline double humSample() {
        double s = 0;
        for (int h = 0; h < 3; ++h) s += coeffs::HUM_AMP[h] * std::sin(2 * PI * coeffs::HUM_HZ * (h + 1) * humPhase + h);
        humPhase += 1.0 / FS;
        if (humPhase >= 1.0) humPhase -= 1.0;   // 100 Hz and harmonics repeat every second exactly
        return s;
    }
    inline double coreSample(Channel& ch, double x, double off, double hum) {
        double v = ch.strip.run(x * vscale);
        double t = v / NOMINAL_V;                                                   // tape units
        const double lv = std::abs(t) * recG;
        if (lv > ch.peak) ch.peak = lv;
        // dry path delayed like the tape, so the switches line up
        double dry = ch.dryDl[ch.dryPos];
        ch.dryDl[ch.dryPos] = t;
        if (++ch.dryPos == (int)ch.dryDl.size()) ch.dryPos = 0;
        // hiss is generated only on the paths that are heard (a weight snaps to exactly 0 when settled)
        const double h = sHiss.y;
        double a = 0, b = 0, d = 0, sl = 0;
        if (pathOn[0]) a = ch.tapeA.run(t * ramp[0], recG, pbG, off, wOff.y != 0.0 ? h : 0.0);
        if (pathOn[1]) {
            b = ch.tapeB.run(ch.enc.encode(t * ramp[1]), recG, pbG, off, (wEnc.y != 0.0 || wOn.y != 0.0) ? h : 0.0);
            d = ch.dec.decode(b);
        }
        if (pathOn[2]) sl = ch.tapeS.run(t * ramp[2], recG, pbG, off, wSlow.y != 0.0 ? h : 0.0);
        double mix = wDry.y * dry + wOff.y * (a + hum) + wEnc.y * (b + hum) + wOn.y * (d + hum) + wSlow.y * (sl + hum);
        return mix * outScale;
    }
};

}  // namespace mtr
