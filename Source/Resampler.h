// Tobo Cassette MTR. Copyright (C) 2026 Tobokegao. Licensed under the GNU AGPL v3 or later.
// Streaming rational resampler (polyphase, Kaiser-windowed sinc), sample by sample, so the result
// does not depend on how the host cuts its blocks.
#pragma once
#include <cmath>
#include <cstdint>
#include <numeric>
#include <vector>

namespace mtr {

struct Resampler {
    int P = 1, Q = 1;          // out/in = P/Q (reduced)
    int taps = 0;              // taps per phase
    int half = 0;              // kernel half length in input samples
    std::vector<double> kern;  // P x taps
    std::vector<double> hist;  // input ring (power of two)
    int64_t nIn = 0;           // input samples pushed so far
    int64_t nOut = 0;          // output samples produced so far
    double delayIn = 0;        // group delay in input samples
    bool passthrough = false;

    void prepare(int inRate, int outRate, int halfTaps = 32) {
        int g = std::gcd(inRate, outRate);
        P = outRate / g; Q = inRate / g;
        passthrough = (P == 1 && Q == 1);
        double fc = std::min(1.0, double(P) / Q) * 0.92;          // cutoff re input Nyquist
        half = (int)std::ceil(halfTaps / std::min(1.0, double(P) / Q));
        taps = 2 * half;
        kern.assign((size_t)P * taps, 0.0);
        const double beta = 9.0;
        auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 50; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
        for (int ph = 0; ph < P; ++ph) {
            double frac = double(ph) / P;                          // output time = base + frac (input samples)
            double sum = 0;
            for (int j = 0; j < taps; ++j) {
                // tap j reads input sample (base - half + 1 + j); distance from the output time:
                double x = (j - half + 1) - frac;
                double sn = (x == 0.0) ? 1.0 : std::sin(3.14159265358979323846 * fc * x) / (3.14159265358979323846 * fc * x);
                double r = 1 - (x / half) * (x / half);
                double w = r > 0 ? i0(beta * std::sqrt(r)) / i0(beta) : 0.0;
                kern[(size_t)ph * taps + j] = sn * w * fc;
                sum += sn * w * fc;
            }
            for (int j = 0; j < taps; ++j) kern[(size_t)ph * taps + j] /= sum;   // unity DC gain per phase
        }
        int sz = 1; while (sz < taps + 8) sz <<= 1;
        hist.assign(sz, 0.0);
        nIn = nOut = 0;
        delayIn = half;   // an output at input time t uses input up to t + half; it is emitted half later
    }
    void reset() { std::fill(hist.begin(), hist.end(), 0.0); nIn = nOut = 0; }

    // push one input sample; emit outputs through f(double)
    template <class F> inline void push(double x, F&& f) {
        if (passthrough) { f(x); return; }
        const int64_t mask = (int64_t)hist.size() - 1;
        hist[nIn & mask] = x;
        ++nIn;
        // output m sits at input time m*Q/P; it needs input up to floor(m*Q/P) + half
        for (;;) {
            int64_t num = nOut * Q;
            int64_t base = num / P;
            int ph = (int)(num - base * P);
            if (base + half > nIn - 1) break;
            const double* k = &kern[(size_t)ph * taps];
            double s = 0;
            int64_t start = base - half + 1;
            for (int j = 0; j < taps; ++j) {
                int64_t idx = start + j;
                s += (idx >= 0 ? hist[idx & mask] : 0.0) * k[j];
            }
            f(s);
            ++nOut;
        }
    }
};

}  // namespace mtr
