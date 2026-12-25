// Tobo Cassette MTR. Copyright (C) 2026 Tobokegao. Licensed under the GNU AGPL v3 or later.
// Channel strip of input 1 at 96 kHz, in volts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "Engine.h"

namespace mtr {

// Linear circuit with ideal op-amps, trapezoidal capacitors (state = capacitor history).
// Knob changes rebuild the inverse matrix but keep the history, so they do not click.
struct MNA {
    struct E { int a, b; double v; };
    int nNodes = 0, nodeIn = 0, nodeOut = 0;
    std::vector<E> R, C;
    std::vector<std::array<int, 3>> O;     // plus, minus, out
    int N = 0;
    std::vector<double> A, Ai, G, hist;

    void init(int nodes, int in, int out) { nNodes = nodes; nodeIn = in; nodeOut = out; }
    int r(int a, int b, double v) { R.push_back({a, b, v}); return (int)R.size() - 1; }
    void c(int a, int b, double v) { C.push_back({a, b, v}); }
    void opamp(int p, int m, int o) { O.push_back({p, m, o}); }

    void build() {
        N = (nNodes - 1) + (int)O.size() + 1;
        A.assign(N * N, 0.0);                  // members: no allocation after the first build (knob moves)
        auto g = [&](int a, int b, double y) {
            if (a) A[(a - 1) * N + (a - 1)] += y;
            if (b) A[(b - 1) * N + (b - 1)] += y;
            if (a && b) { A[(a - 1) * N + (b - 1)] -= y; A[(b - 1) * N + (a - 1)] -= y; }
        };
        for (auto& e : R) g(e.a, e.b, 1.0 / e.v);
        G.resize(C.size());
        for (size_t j = 0; j < C.size(); ++j) { G[j] = 2 * C[j].v * FS; g(C[j].a, C[j].b, G[j]); }
        int k0 = nNodes - 1;
        for (size_t i = 0; i < O.size(); ++i) {
            int k = k0 + (int)i;
            auto [p, m, o] = O[i];
            A[(o - 1) * N + k] += 1.0;
            if (p) A[k * N + (p - 1)] += 1.0;
            if (m) A[k * N + (m - 1)] -= 1.0;
        }
        int ks = k0 + (int)O.size();
        A[(nodeIn - 1) * N + ks] += 1.0;
        A[ks * N + (nodeIn - 1)] = 1.0;
        // Gauss-Jordan inverse with partial pivoting
        Ai.assign(N * N, 0.0);
        for (int i = 0; i < N; ++i) Ai[i * N + i] = 1.0;
        for (int col = 0; col < N; ++col) {
            int piv = col;
            for (int r2 = col + 1; r2 < N; ++r2) if (std::abs(A[r2 * N + col]) > std::abs(A[piv * N + col])) piv = r2;
            if (piv != col) for (int j = 0; j < N; ++j) { std::swap(A[col * N + j], A[piv * N + j]); std::swap(Ai[col * N + j], Ai[piv * N + j]); }
            double d = A[col * N + col];
            for (int j = 0; j < N; ++j) { A[col * N + j] /= d; Ai[col * N + j] /= d; }
            for (int r2 = 0; r2 < N; ++r2) {
                if (r2 == col) continue;
                double f = A[r2 * N + col];
                if (f == 0.0) continue;
                for (int j = 0; j < N; ++j) { A[r2 * N + j] -= f * A[col * N + j]; Ai[r2 * N + j] -= f * Ai[col * N + j]; }
            }
        }
        if (hist.size() != C.size()) hist.assign(C.size(), 0.0);
        slice();
    }
    void reset() { std::fill(hist.begin(), hist.end(), 0.0); }

    // Per sample only the capacitor nodes and the output are needed, and the right-hand side is non-zero
    // only at the capacitor nodes and the source row: a dense (rows x cols) slice of Ai does the work.
    // Skipping exact zeros leaves every result bit-identical to the full product.
    std::vector<int> rows, cols, capA, capB;   // capA/B: row index of each capacitor end (-1 = ground)
    std::vector<int> colOfCapA, colOfCapB;     // column index of each capacitor end in bc (-1 = ground)
    int outRow = 0, srcCol = 0;
    std::vector<double> M, bc, vr;
    void slice() {
        if (!rows.empty()) { fillM(); return; }   // the index lists depend only on the topology
        rows.clear(); cols.clear();
        auto addTo = [](std::vector<int>& v, int x) { for (size_t i = 0; i < v.size(); ++i) if (v[i] == x) return (int)i; v.push_back(x); return (int)v.size() - 1; };
        capA.assign(C.size(), -1); capB.assign(C.size(), -1); colOfCapA.assign(C.size(), -1); colOfCapB.assign(C.size(), -1);
        for (size_t j = 0; j < C.size(); ++j) {
            if (C[j].a) { capA[j] = addTo(rows, C[j].a - 1); colOfCapA[j] = addTo(cols, C[j].a - 1); }
            if (C[j].b) { capB[j] = addTo(rows, C[j].b - 1); colOfCapB[j] = addTo(cols, C[j].b - 1); }
        }
        outRow = addTo(rows, nodeOut - 1);
        srcCol = addTo(cols, N - 1);
        std::vector<int> order(cols.size());   // keep the columns in ascending order, as the full product sums them
        for (size_t i = 0; i < order.size(); ++i) order[i] = (int)i;
        std::sort(order.begin(), order.end(), [&](int x, int y) { return cols[x] < cols[y]; });
        std::vector<int> newPos(cols.size()), sorted(cols.size());
        for (size_t i = 0; i < order.size(); ++i) { newPos[order[i]] = (int)i; sorted[i] = cols[order[i]]; }
        cols = sorted;
        for (size_t j = 0; j < C.size(); ++j) {
            if (colOfCapA[j] >= 0) colOfCapA[j] = newPos[colOfCapA[j]];
            if (colOfCapB[j] >= 0) colOfCapB[j] = newPos[colOfCapB[j]];
        }
        srcCol = newPos[srcCol];
        M.assign(rows.size() * cols.size(), 0.0);
        bc.assign(cols.size(), 0.0); vr.assign(rows.size(), 0.0);
        fillM();
    }
    void fillM() {
        for (size_t i = 0; i < rows.size(); ++i)
            for (size_t j = 0; j < cols.size(); ++j) M[i * cols.size() + j] = Ai[rows[i] * N + cols[j]];
    }

    inline double run(double u) {
        const size_t nc = cols.size(), nr = rows.size();
        std::fill(bc.begin(), bc.end(), 0.0);
        for (size_t j = 0; j < C.size(); ++j) {
            if (colOfCapA[j] >= 0) bc[colOfCapA[j]] += hist[j];
            if (colOfCapB[j] >= 0) bc[colOfCapB[j]] -= hist[j];
        }
        bc[srcCol] = u;
        for (size_t i = 0; i < nr; ++i) {
            double s = 0;
            const double* row = &M[i * nc];
            for (size_t j = 0; j < nc; ++j) s += row[j] * bc[j];
            vr[i] = s;
        }
        for (size_t j = 0; j < C.size(); ++j) {
            double vc = (capA[j] >= 0 ? vr[capA[j]] : 0.0) - (capB[j] >= 0 ? vr[capB[j]] : 0.0);
            hist[j] = 2 * G[j] * vc - hist[j];
        }
        return vr[outRow];
    }
};

constexpr double POT_EPS = 1e-4;

struct MidStage {       // strip_circuit.mid_stage
    MNA m; int rA, rB, rV1, rV2;
    MidStage() {
        m.init(9, 1, 2);
        m.r(1, 3, 10e3); m.r(3, 2, 10e3);
        rA = m.r(1, 5, 5e3); rB = m.r(5, 2, 5e3);
        m.c(5, 6, 0.027e-6); m.r(6, 7, 1.5e3); rV1 = m.r(7, 4, 25e3);
        rV2 = m.r(4, 8, 25e3); m.r(8, 0, 1.5e3); m.c(4, 0, 0.012e-6);
        m.opamp(4, 3, 2);
        set(0.5, 25e3);
    }
    void set(double a, double rv) {
        m.R[rA].v = std::max(a, POT_EPS) * 10e3; m.R[rB].v = std::max(1 - a, POT_EPS) * 10e3;
        m.R[rV1].v = std::max(rv, 1.0); m.R[rV2].v = std::max(rv, 1.0);
        m.build();
    }
};

struct BaxStage {       // strip_circuit.bax_stage
    MNA m; int rLa, rLb, rHa, rHb;
    BaxStage() {
        m.init(9, 1, 2);
        const double R = 50e3;
        m.r(1, 3, 10e3); m.r(4, 2, 10e3);
        rLa = m.r(3, 5, 0.5 * R); rLb = m.r(5, 4, 0.5 * R);
        m.c(3, 5, 0.01e-6); m.c(5, 4, 0.01e-6);
        rHa = m.r(1, 6, 0.5 * R); rHb = m.r(6, 2, 0.5 * R);
        m.r(6, 7, 1.8e3); m.c(7, 5, 0.01e-6);
        m.c(5, 8, 1e-6);
        m.r(8, 2, 1e6); m.c(8, 2, 150e-12);
        m.opamp(0, 8, 2);
        set(0.5, 0.5);
    }
    void set(double low, double high) {
        const double R = 50e3;
        m.R[rLa].v = std::max(low, POT_EPS) * R; m.R[rLb].v = std::max(1 - low, POT_EPS) * R;
        m.R[rHa].v = std::max(high, POT_EPS) * R; m.R[rHb].v = std::max(1 - high, POT_EPS) * R;
        m.build();
    }
};

// knob value in dB / Hz -> pot setting, by tables computed from the same circuits
inline double invTable(const double* y, const double* x, int n, double v) {
    bool inc = y[n - 1] > y[0];
    auto at = [&](int i) { return inc ? y[i] : y[n - 1 - i]; };
    auto xa = [&](int i) { return inc ? x[i] : x[n - 1 - i]; };
    if (v <= at(0)) return xa(0);
    if (v >= at(n - 1)) return xa(n - 1);
    int lo = 0, hi = n - 1;
    while (hi - lo > 1) { int mid = (lo + hi) / 2; if (at(mid) <= v) lo = mid; else hi = mid; }
    double t = (v - at(lo)) / (at(hi) - at(lo));
    return xa(lo) + t * (xa(hi) - xa(lo));
}
inline const std::vector<double>& potGrid() {
    static std::vector<double> g = [] { std::vector<double> v(coeffs::EQ_NP); for (int i = 0; i < coeffs::EQ_NP; ++i) v[i] = i / double(coeffs::EQ_NP - 1); return v; }();
    return g;
}
inline double lowPos(double db) { return invTable(coeffs::EQ_LOW_DB, potGrid().data(), coeffs::EQ_NP, db); }
inline double highPos(double db) { return invTable(coeffs::EQ_HIGH_DB, potGrid().data(), coeffs::EQ_NP, db); }
inline double midPos(double db) { return invTable(coeffs::EQ_MID_DB, potGrid().data(), coeffs::EQ_NP, db); }
inline double midRv(double hz) {
    // peak frequency falls as the resistance rises; interpolate in log frequency
    static std::vector<double> lf = [] { std::vector<double> v(coeffs::EQ_NP); for (int i = 0; i < coeffs::EQ_NP; ++i) v[i] = std::log(coeffs::EQ_MID_FPK[i]); return v; }();
    return invTable(lf.data(), coeffs::EQ_MID_RV, coeffs::EQ_NP, std::log(hz));
}

constexpr double RAIL = 7.5, KNEE = 8.0;   // ASSUMPTION: +-7.5 V swing on the inferred +-9 V rails
// v / (1 + |v/RAIL|^8)^(1/8), with KNEE = 8 done by squaring and square roots (within a few ulp of pow)
inline double clip(double v) {
    static_assert(KNEE == 8.0, "clip() is written out for KNEE = 8");
    double t = v / RAIL; t *= t; t *= t; t *= t;
    if (t < 1e-18) return v;                       // 1 + t == 1 in double
    return v / std::sqrt(std::sqrt(std::sqrt(1.0 + t)));
}

inline double trimR(double gainDb) {       // total preamp gain (incl. x0.82) -> TRIM ohms
    double g = std::pow(10.0, gainDb / 20) / 0.82;
    return std::max(44e3 / std::max(g - 1.0, 1e-9) - 120.0, 0.0);
}

// The clipping of the strip at 4 times 96 kHz (SatOversampler's filters): only what the clipping adds to M linear inputs is
// worked out at the high rate and added to the plain sound, DELAY samples late. While the inputs stay below QUIET volts the
// clipping adds less than -170 dB, and nothing is worked out.
template <int M> struct ClipOversampler {
    static constexpr int F = 4, DELAY = SatOversampler::DELAY, LEN = 2 * DELAY + 2;
    static constexpr double QUIET = 0.75;
    double x[M][32] = {}, lin[16] = {}, g[128] = {};
    int n = 0, loud = 0, tail = 0;
    void reset() { *this = ClipOversampler{}; }
    // in: the inputs; plain: the sound without clipping; peak: the largest voltage at any of the clipping points;
    // f(u): what the clipping adds, from the inputs at the high rate
    template <class Fn> inline double run(const double (&in)[M], double plain, double peak, Fn&& f) {
        const auto& k = SatOversampler::kernel(F);
        for (int m = 0; m < M; ++m) x[m][n & 31] = in[m];
        lin[n & 15] = plain;
        if (!(peak < QUIET)) loud = LEN;
        if (loud > 0) {
            --loud; tail = LEN;
            for (int p = 0; p < F; ++p) {
                double u[M] = {};
                for (int i = p, j = 0; i <= 2 * k.C; i += F, ++j) for (int m = 0; m < M; ++m) u[m] += k.h[i] * x[m][(n - j) & 31];
                g[(n * F + p) & 127] = f(u);
            }
        } else for (int p = 0; p < F; ++p) g[(n * F + p) & 127] = 0.0;
        double d = 0;
        if (tail > 0) { --tail; for (int i = 0; i <= 2 * k.C; ++i) d += k.h[i] * g[(n * F - i) & 127]; }
        const double y = lin[(n - DELAY) & 15] + d / F;
        n = (n + 1) & 0xffffff;
        return y;
    }
};

struct StripSettings {      // pot settings (what the circuit sees)
    double trimDb = 0, faderMark = 0, midA = 0.5, midRv = 25e3, low = 0.5, high = 0.5;
};

struct Strip {
    OnePoleHP hpIn, hpG;
    MidStage mid; BaxStage bax;
    double k = 0, fader = 0;
    int stages = 0;             // clipping stages at 4 times the rate: 0 = none (up to 0.1.2), 1 = preamp and fader, 2 = and MID, 3 = and HI/LOW
    ClipOversampler<2> osPre; ClipOversampler<1> osMid, osBax;
    StripSettings cur{-1e9, -1e9, -1, -1, -1, -1};
    Strip() { hpIn.set(1.0 / (2 * PI * 47e3 * 2.2e-6)); apply(StripSettings{}); }
    void reset() { hpIn.s = hpG.s = 0; mid.m.reset(); bax.m.reset(); osPre.reset(); osMid.reset(); osBax.reset(); }
    void apply(const StripSettings& s) {
        if (s.trimDb != cur.trimDb) {
            double rt = trimR(s.trimDb);
            hpG.set(1.0 / (2 * PI * (120.0 + rt) * 220e-6));
            k = 22e3 / (120.0 + rt);
        }
        if (s.faderMark != cur.faderMark) fader = std::pow(10.0, (s.faderMark - 10.0) / 20);
        if (s.midA != cur.midA || s.midRv != cur.midRv) mid.set(s.midA, s.midRv);
        if (s.low != cur.low || s.high != cur.high) bax.set(s.low, s.high);
        cur = s;
    }
    inline double run(double u) {
        double v = hpIn.run(u);
        double d = hpG.run(v) * k;
        if (stages > 0) {
            const double fg = fader * (1 + 22e3 / 10e3), plain = 0.82 * (v + 2 * d);
            const double in[2] = {v + d, -d};
            const double peak = std::max({std::abs(in[0]), std::abs(d), std::abs(plain), std::abs(plain * fg)});
            double y = osPre.run(in, plain * fg, peak, [fg](const double* q) {
                return clip(clip(0.82 * (clip(q[0]) - clip(q[1]))) * fg) - 0.82 * (q[0] - q[1]) * fg; });
            auto one = [](ClipOversampler<1>& o, double z) {
                const double i1[1] = {z};
                return o.run(i1, z, std::abs(z), [](const double* q) { return clip(q[0]) - q[0]; }); };
            y = mid.m.run(y);
            y = bax.m.run(stages > 1 ? one(osMid, y) : clip(y));
            return stages > 2 ? one(osBax, y) : clip(y);
        }
        double a = clip(v + d), b = clip(-d);
        double s = clip(0.82 * (a - b));
        s = clip(s * fader * (1 + 22e3 / 10e3));
        s = clip(mid.m.run(s));
        return clip(bax.m.run(s));
    }
};

}  // namespace mtr
