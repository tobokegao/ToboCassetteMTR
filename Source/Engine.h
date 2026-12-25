// Tobo Cassette MTR. Copyright (C) 2026 Tobokegao. Licensed under the GNU AGPL v3 or later.
// Channel strip + noise reduction (a two-band sliding compander) + cassette tape (see README).
// The core runs at exactly 96 kHz (the NR's overshoot diodes react to sampled peaks, so the model
// is only validated there); Engine resamples from and to the host rate.
// Double precision throughout: the decoder inverts the encoder sample by sample.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <random>
#include <vector>
#include "Coeffs96k.h"

namespace mtr {

constexpr double FS = 96000.0;
constexpr double PI = 3.14159265358979323846;

// ---------------------------------------------------------------- small filters
struct Sec {            // direct form II transposed, coefficients [b0 b1 b2 a1 a2]
    double z0 = 0, z1 = 0;
    inline double run(const double* c, double x) {
        double y = c[0] * x + z0;
        z0 = c[1] * x - c[3] * y + z1;
        z1 = c[2] * x - c[4] * y;
        return y;
    }
    inline double peek(const double* c, double x) const { return c[0] * x + z0; }
};

struct OnePoleHP {      // TPT high-pass
    double g = 0, s = 0;
    void set(double fc) { g = std::tan(PI * fc / FS); }
    inline double run(double x) {
        double v = (x - s) * g / (1 + g);
        double lp = v + s;
        s = lp + v;
        return x - lp;
    }
};

// ---------------------------------------------------------------- noise reduction: a two-band sliding compander
struct Compander {
    Sec zs[coeffs::NSEC];
    // st = [fb1 fb2 sb1 sb2 tpt | cache: key fb2, g, key sb2, K]; stLF = [s1 s2 | key s2, g]
    // (the decoder evaluates each stage three times on the same state: the gains are computed once)
    double stH[9] = {0, 0, 0, 0, 0, NAN, 0, NAN, 0}, stL[9] = {0, 0, 0, 0, 0, NAN, 0, NAN, 0};
    double stLF[4] = {0, 0, NAN, 0}, mc[4] = {};

    static const double* cf(int i) { return coeffs::SEC + 5 * i; }
    inline double sec(int i, double x, bool commit) {
        return commit ? zs[i].run(cf(i), x) : zs[i].peek(cf(i), x);
    }
    static inline double osCharge(double s, double target, double c, double vd) {
        double base = std::max(s, 0.0), e = target - base;
        if (e <= 0.0) return s;
        double q = 1.0 - c;
        if (vd <= 0.0) return base + e * c;
        double u0 = e / vd;
        double u1 = -std::log(1.0 - (1.0 - std::exp(-u0)) * q);
        return base + vd * (u0 - u1);
    }
    // HF action-substitution sub-stage. st = [fb1 fb2 sb1 sb2 tpt]
    inline double hfSub(const double* ctl, double x, double* st, bool commit, int iA, int iB, int i409, int i417,
                        int i461, int ipass, double G1, double VOS, double G2, double ASC) {
        const double* k = coeffs::K_MC;
        const double* osp = coeffs::OS;
        double vA = sec(iA, x, commit);
        vA = sec(iB, vA, commit);
        if (!(st[5] == st[1])) { st[5] = st[1]; st[6] = 1.0 / (1.0 + std::exp(std::min(G1 * std::max(st[1], 0.0) - VOS, 700.0))); }
        double g = st[6];
        double vD = g * vA;
        double vC = sec(i409, vD, commit);
        if (!(st[7] == st[3])) { st[7] = st[3]; st[8] = std::pow(G2 * std::max(st[3], 0.0), 1.5); }
        double K = st[8];
        double wp = 2 * PI * 200.0 * (1.0 + K);
        double gg = wp / (2 * ctl[4]);
        double v = ((vA - vC) - st[4]) * gg / (1 + gg);
        double lp = v + st[4];
        double vB = vA - (K / (1.0 + K)) * lp;
        if (commit) {
            st[4] = lp + v;
            double w = sec(i417, vC, true);
            double rmain = std::abs(w) - k[1] * mc[1];
            double rf = std::max(rmain, std::abs(sec(ipass, w, true)));
            double r461 = std::abs(sec(i461, vB, true));
            double rs = r461 - k[0] * mc[0];
            st[0] += ctl[0] * (rf - st[0]); st[1] += ctl[1] * (st[0] - st[1]);
            st[2] += ctl[2] * (rs - st[2]); st[3] += ctl[3] * (st[2] - st[3]);
            double osf = osp[0] * rmain;
            double excf = std::max(osf - std::max(st[1], 0.0), 0.0);
            double prim = osp[0] * (r461 - k[0] * mc[3]);
            double secd = std::max(st[3], 0.0) + osp[2] * excf;
            st[1] = osCharge(st[1], osf, osp[1], osp[3]);
            st[3] = osCharge(st[3], std::max(prim, secd), osp[1], osp[3]);
        }
        return ASC * vB;
    }
    inline double stageH(double x, double* sH, double* sLF, bool commit) {
        using namespace coeffs;
        const double* k = K_MC;
        const double* osp = OS;
        double m = sec(S_h356_a, x, commit);
        m = sec(S_h356_b, m, commit);
        double side = hfSub(CTL_H, x, sH, commit, S_h403H_a, S_h403H_b, S_h409H, S_w417H, S_w461H, S_pass800H,
                            200.0, 3.6, 1610.0, 3.05);
        double xl = sec(S_h490_a, x, commit);
        xl = sec(S_h490_b, xl, commit);
        if (!(sLF[2] == sLF[1])) { sLF[2] = sLF[1]; sLF[3] = 1.0 / (1.0 + std::exp(std::min(213.0 * std::max(sLF[1], 0.0) - 6.0, 700.0))); }
        double gl = sLF[3];
        double vl = gl * xl;
        if (commit) {
            double w = sec(S_w486, vl, true);
            double rmain = std::abs(w) - k[2] * mc[2];
            double r = std::max(rmain, std::abs(sec(S_pass100, w, true)));
            sLF[0] += CTL_LF[0] * (r - sLF[0]); sLF[1] += CTL_LF[1] * (sLF[0] - sLF[1]);
            sLF[1] = osCharge(sLF[1], osp[0] * rmain, osp[1], osp[3]);
        }
        return m + side + A_LF * vl;
    }
    inline double stageL(double y1, double* sL, bool commit) {
        using namespace coeffs;
        double m = sec(S_h358, y1, commit);
        double side = hfSub(CTL_L, y1, sL, commit, S_h403L_a, S_h403L_b, S_h409L, S_w417L, S_w461L, S_pass800L,
                            663.0, 6.0, 4900.0, 3.4);
        return m + side;
    }
    inline void mcUpdate(double y) {
        using namespace coeffs;
        mc[0] = std::abs(sec(S_mc_hp3k, y, true));
        mc[3] += CTL_LF[2] * (mc[0] - mc[3]);
        mc[1] = std::abs(sec(S_mc_lp400, sec(S_mc_lp200, y, true), true));
        mc[2] = std::abs(sec(S_mc_hp200, sec(S_mc_hp400, y, true), true));
    }
    inline double encode(double x) {
        double y1 = stageH(x, stH, stLF, true);
        double y = stageL(y1, stL, true);
        mcUpdate(y);
        return y;
    }
    inline double decode(double y) {
        double b = stageL(0.0, stL, false);
        double a = stageL(1.0, stL, false) - b;
        double y1 = (y - b) / a;
        stageL(y1, stL, true);
        b = stageH(0.0, stH, stLF, false);
        a = stageH(1.0, stH, stLF, false) - b;
        double x = (y1 - b) / a;
        stageH(x, stH, stLF, true);
        mcUpdate(y);
        return x;
    }
};

// ---------------------------------------------------------------- tape
struct Flutter {        // one per transport: speed deviation shared by every track
    std::mt19937_64 rng;
    std::normal_distribution<double> nd{0.0, 1.0};
    Sec s[coeffs::FLUT_NS];
    double prev = 0, cur = 0, acc = 0;
    int phase = 0;
    explicit Flutter(uint64_t seed = 12345) : rng(seed) { reset(seed); }
    void reset(uint64_t seed) {
        rng.seed(seed);
        for (auto& q : s) q = Sec{};
        for (int i = 0; i < 2000; ++i) gen();
        prev = gen(); cur = gen(); acc = 0; phase = 0;
    }
    double gen() {
        double v = nd(rng);
        for (int i = 0; i < coeffs::FLUT_NS; ++i) v = s[i].run(coeffs::FLUT_SOS + 5 * i, v);
        return v * coeffs::FLUT_GAIN;
    }
    // read-position offset (samples) for the next 96 kHz sample
    double next(bool on) {
        double dev = prev + (cur - prev) * (phase / double(coeffs::FLUT_DEC));
        if (++phase == coeffs::FLUT_DEC) { phase = 0; prev = cur; cur = gen(); }
        acc += dev;
        return on ? acc : 0.0;
    }
};

struct SincTable {      // Kaiser-windowed sinc, 2*HALF taps, as tape.py _sinc_read
    static constexpr int HALF = 16, PH = 1024;
    std::vector<double> t;  // (PH+1) x (2*HALF)
    SincTable() {
        t.resize((PH + 1) * 2 * HALF);
        const double beta = 8.0;
        auto i0 = [](double x) { double s = 1, term = 1; for (int k = 1; k < 40; ++k) { term *= (x / (2 * k)) * (x / (2 * k)); s += term; } return s; };
        for (int p = 0; p <= PH; ++p) {
            double fr = p / double(PH);
            for (int j = 0; j < 2 * HALF; ++j) {
                int k = j - HALF + 1;
                double x = fr - k;
                double sn = (x == 0.0) ? 1.0 : std::sin(PI * x) / (PI * x);
                double r = 1 - (x / HALF) * (x / HALF);
                double w = i0(beta * std::sqrt(std::max(r, 0.0))) / i0(beta);
                t[p * 2 * HALF + j] = sn * w;
            }
        }
    }
};

// the per-speed coefficients (tape.py SPEEDS): 9.5 cm/s and 4.75 cm/s
struct TapeSpeed { const double *emphB, *emphA, *head, *hiss; double hissGain; };
inline const TapeSpeed& speed95() { static const TapeSpeed s{coeffs::EMPH_B, coeffs::EMPH_A, coeffs::HEAD_SOS, coeffs::HISS_SOS, coeffs::HISS_GAIN}; return s; }
inline const TapeSpeed& speed475() { static const TapeSpeed s{coeffs::EMPH_B_S, coeffs::EMPH_A_S, coeffs::HEAD_SOS_S, coeffs::HISS_SOS_S, coeffs::HISS_GAIN_S}; return s; }

// The saturation at 2 or 4 times 96 kHz, so that its harmonics do not fold back into the audible range (the 7th of
// 13 kHz came out at 2.6 kHz). Only what the saturation adds, f(x) - x, goes through the filters; the sound itself is
// only delayed, so a sound too soft to saturate stays as it is. The filters (Kaiser windowed sinc, linear phase) keep
// what is below 22 kHz and take out what would fold there (from 74 kHz up).
struct SatOversampler {
    static constexpr int DELAY = 11;            // in samples at 96 kHz; taken back in the tape's delay line
    struct Kernel {
        int F, C; double h[2 * 2 * DELAY + 1];  // F = how many times, C = the centre tap
        explicit Kernel(int f) : F(f), C(DELAY * f / 2) {
            const double beta = 8.6;
            auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 50; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
            for (int i = 0; i <= 2 * C; ++i) {
                const double x = double(i - C) / F, r = double(i - C) / (C + 1);
                h[i] = (i == C ? 1.0 : std::sin(PI * x) / (PI * x)) * i0(beta * std::sqrt(1 - r * r)) / i0(beta);
            }
            for (int p = 0; p < F; ++p) {       // every phase passes a steady level unchanged
                double s = 0; for (int i = p; i <= 2 * C; i += F) s += h[i];
                for (int i = p; i <= 2 * C; i += F) h[i] /= s;
            }
        }
    };
    static const Kernel& kernel(int f) { static const Kernel k2(2), k4(4); return f == 4 ? k4 : k2; }
    double x[16] = {}, g[64] = {};              // the input; what the saturation adds, at the high rate
    int n = 0;
    void reset() { std::fill(x, x + 16, 0.0); std::fill(g, g + 64, 0.0); n = 0; }
    template <class Fn> inline double run(double in, const Kernel& k, Fn&& f) {
        x[n & 15] = in;
        for (int p = 0; p < k.F; ++p) {
            double u = 0;
            for (int i = p, j = 0; i <= 2 * k.C; i += k.F, ++j) u += k.h[i] * x[(n - j) & 15];
            g[(n * k.F + p) & 63] = f(u) - u;
        }
        double d = 0;
        for (int i = 0; i <= 2 * k.C; ++i) d += k.h[i] * g[(n * k.F - i) & 63];
        const double y = x[(n - DELAY) & 15] + d / k.F;
        n = (n + 1) & 0xffffff;
        return y;
    }
};

struct Tape {
    int osf = 1;                                // how many times 96 kHz the saturation runs at: 1, 2 or 4
    SatOversampler over;
    const TapeSpeed* sp = &speed95();
    // record emphasis / de-emphasis (first order)
    double e_x1 = 0, e_y1 = 0, d_x1 = 0, d_y1 = 0;
    Sec head[coeffs::HEAD_NS], hiss[coeffs::HISS_NS];
    std::vector<double> dl;  int wpos = 0;
    std::mt19937_64 rng;
    std::normal_distribution<double> nd{0.0, 1.0};
    static const SincTable& sinc() { static SincTable s; return s; }

    explicit Tape(uint64_t seed = 0, const TapeSpeed& s = speed95()) : sp(&s), rng(seed) { reset(seed); }
    void reset(uint64_t seed) {
        e_x1 = e_y1 = d_x1 = d_y1 = 0; over.reset();
        for (auto& q : head) q = Sec{};
        for (auto& q : hiss) q = Sec{};
        if (dl.size() == 4096) std::fill(dl.begin(), dl.end(), 0.0); else dl.assign(4096, 0.0);   // no allocation on a path wake
        wpos = 0;
        rng.seed(seed);
    }
    static inline double fsat(double x) {
        double u = x / coeffs::SAT_S;
        return coeffs::SAT_S * u / std::pow(1 + std::pow(std::abs(u), coeffs::SAT_N), 1 / coeffs::SAT_N);
    }
    // one sample; offset = flutter read-position offset; noise gain 0..1 (switch ramp)
    inline double run(double y, double recGain, double pbGain, double offset, double noiseGain, bool sat = true) {
        const double* B = sp->emphB;
        const double* A = sp->emphA;
        double v = y * recGain;
        if (sat) {
            double e = (B[0] * v + B[1] * e_x1 - A[1] * e_y1) / A[0];
            e_x1 = v; e_y1 = e;
            double s = osf > 1 ? over.run(e, SatOversampler::kernel(osf), [](double u) { return fsat(u); }) : fsat(e);
            double dd = (A[0] * s + A[1] * d_x1 - B[1] * d_y1) / B[0];
            d_x1 = s; d_y1 = dd;
            v = dd;
        }
        // delay line with a fixed base delay; flutter moves the read position around it
        const int N = (int)dl.size(), MASK = N - 1;   // N is a power of two
        dl[wpos] = v;
        const int base = coeffs::FLUT_BASE - (sat && osf > 1 ? SatOversampler::DELAY : 0);
        if (offset == 0.0) {                         // no flutter: the plain base delay
            v = dl[(wpos - base) & MASK];
            if (++wpos == N) wpos = 0;
            return post(v, pbGain, noiseGain);
        }
        double pos = -(double)base + offset;   // relative to the sample just written
        double fl = std::floor(pos);
        int i0 = (int)fl;
        double fr = pos - fl;
        const auto& st = sinc();
        int p = (int)std::floor(fr * SincTable::PH);
        double a = fr * SincTable::PH - p;
        const double* t0 = &st.t[p * 2 * SincTable::HALF];
        const double* t1 = &st.t[(p + 1) * 2 * SincTable::HALF];
        double out = 0;
        for (int j = 0; j < 2 * SincTable::HALF; ++j) {
            int k = j - SincTable::HALF + 1;
            out += dl[(wpos + i0 + k) & MASK] * (t0[j] + a * (t1[j] - t0[j]));
        }
        if (++wpos == N) wpos = 0;
        return post(out, pbGain, noiseGain);
    }
    inline double post(double v, double pbGain, double noiseGain) {
        for (int i = 0; i < coeffs::HEAD_NS; ++i) v = head[i].run(sp->head + 5 * i, v);
        if (noiseGain != 0.0) {                      // hiss off: no noise generated
            double h = nd(rng);
            for (int i = 0; i < coeffs::HISS_NS; ++i) h = hiss[i].run(sp->hiss + 5 * i, h);
            v += noiseGain * sp->hissGain * h;
        }
        return v * pbGain;
    }
};

}  // namespace mtr
