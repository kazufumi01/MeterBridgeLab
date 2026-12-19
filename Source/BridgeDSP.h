#pragma once
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>
#include <numeric>

// =============================================================================
//  Meter building blocks (same constants as the web Meter Lab)
// =============================================================================
namespace bridge
{
constexpr double kPi = 3.14159265358979323846;

inline double ldb (double e) { return e > 0 ? -0.691 + 10.0 * std::log10 (e) : -200.0; }
inline double toDb (double a) { return a > 0 ? 20.0 * std::log10 (a) : -200.0; }

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline double process (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
};

// ITU-R BS.1770 K-weighting (pre-filter shelf + RLB high-pass), any sample rate
struct KWeighting
{
    Biquad s1, s2;
    void prepare (double fs)
    {
        {
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan (kPi * f0 / fs), Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
            const double a0 = 1.0 + K / Q + K * K;
            s1.b0 = (Vh + Vb * K / Q + K * K) / a0; s1.b1 = 2.0 * (K * K - Vh) / a0; s1.b2 = (Vh - Vb * K / Q + K * K) / a0;
            s1.a1 = 2.0 * (K * K - 1.0) / a0; s1.a2 = (1.0 - K / Q + K * K) / a0;
        }
        {
            const double f0 = 38.13547087602444, Q = 0.5003270373238773;
            const double K = std::tan (kPi * f0 / fs), a0 = 1.0 + K / Q + K * K;
            s2.b0 = 1; s2.b1 = -2; s2.b2 = 1;
            s2.a1 = 2.0 * (K * K - 1.0) / a0; s2.a2 = (1.0 - K / Q + K * K) / a0;
        }
        s1.reset(); s2.reset();
    }
    inline double process (double x) { return s2.process (s1.process (x)); }
};

// 4× oversampled true-peak detector: 48-tap windowed-sinc, Blackman-Harris
struct TruePeak
{
    std::array<double, 48> h {};
    std::array<double, 12> hist {};
    int pos = 0;
    TruePeak()
    {
        const int N = 48; const double fc = 0.118; double sum = 0;
        for (int n = 0; n < N; ++n)
        {
            const double m = n - (N - 1) / 2.0, x = 2.0 * fc * m;
            const double sinc = std::abs (x) < 1e-12 ? 1.0 : std::sin (kPi * x) / (kPi * x);
            const double t = 2.0 * kPi * n / (N - 1);
            const double w = 0.35875 - 0.48829 * std::cos (t) + 0.14128 * std::cos (2 * t) - 0.01168 * std::cos (3 * t);
            h[(size_t) n] = 2.0 * fc * sinc * w; sum += h[(size_t) n];
        }
        for (auto& v : h) v *= 4.0 / sum;
    }
    void reset() { hist.fill (0); pos = 0; }
    inline double process (double x)          // returns the largest |value| of the 4 interpolated samples
    {
        pos = (pos + 11) % 12; hist[(size_t) pos] = x;
        double m = std::abs (x);
        for (int p = 0; p < 4; ++p)
        {
            double y = 0;
            for (int k = 0; k < 12; ++k) y += h[(size_t) (p + 4 * k)] * hist[(size_t) ((pos + k) % 12)];
            m = std::max (m, std::abs (y));
        }
        return m;
    }
};

// VU: 2nd-order mechanical model, 300 ms to 99 %, ~1 % overshoot.
// Calibration (MSN010 1.1.6 / jpk-lab-core 0.1.21): sine RMS = reference level reads 0 VU (same constant as meter::VU in MeterDSP.h).
constexpr double kVuDrive = 1.5707963 / 1.41421356237;   // (pi/2) / sqrt(2)
struct VU
{
    double x = 0, v = 0, dt = 1.0 / 48000;
    void prepare (double fs) { dt = 1.0 / fs; x = v = 0; }
    inline void process (double in)
    {
        const double W = 13.2, z = 0.8;
        const double drive = std::abs (in) * kVuDrive;
        v += (W * W * (drive - x) - 2.0 * z * W * v) * dt;
        x += v * dt;
    }
    double value() const { return std::max (0.0, x); }
};

// EBU PPM (Type I): 10 ms integration, 24 dB per 2.8 s fall-back
struct PPM
{
    double env = 0, att = 0, rel = 1;
    void prepare (double fs) { att = 1.0 - std::exp (-1.0 / (fs * 0.0048)); rel = std::pow (10.0, -(24.0 / 2.8) / 20.0 / fs); env = 0; }
    inline void process (double x) { const double a = std::abs (x); if (a > env) env += att * (a - env); else env *= rel; }
};

// 300 ms sliding RMS
struct SlidingRMS
{
    std::vector<double> buf; size_t pos = 0; double sum = 0;
    void prepare (double fs) { buf.assign ((size_t) std::max (1.0, fs * 0.3), 0.0); pos = 0; sum = 0; }
    inline void process (double x)
    {
        const double s = x * x; sum += s - buf[pos]; buf[pos] = s; pos = (pos + 1) % buf.size();
        if (pos == 0) sum = std::accumulate (buf.begin(), buf.end(), 0.0);   // drift guard
    }
    double meanSquare() const { return std::max (0.0, sum / (double) buf.size()); }
};

// Loudness bookkeeping from 100 ms K-weighted block energies
struct Loudness
{
    std::vector<double> blocks;          // last 30 blocks (ring)
    std::vector<double> mGates, sGates;  // every 400 ms / 3 s window, one per 100 ms hop
    int count = 0;
    double M = -200, S = -200, I = -200, LRA = 0, maxM = -200, maxS = -200;

    void reset() { blocks.clear(); mGates.clear(); sGates.clear(); count = 0; M = S = I = maxM = maxS = -200; LRA = 0; }

    void push (double e)
    {
        blocks.push_back (e); if (blocks.size() > 30) blocks.erase (blocks.begin());
        ++count;
        const size_t n = blocks.size();
        if (n >= 4)
        {
            const double em = (blocks[n - 1] + blocks[n - 2] + blocks[n - 3] + blocks[n - 4]) / 4.0;
            M = ldb (em); maxM = std::max (maxM, M); mGates.push_back (em);
        }
        else M = -200;
        if (n >= 30)
        {
            const double es = std::accumulate (blocks.begin(), blocks.end(), 0.0) / 30.0;
            S = ldb (es); maxS = std::max (maxS, S); sGates.push_back (es);
        }
        else S = -200;
        integrate();
        if (count % 10 == 0) range();
    }

private:
    static double gatedMean (const std::vector<double>& v, double absGate, double relOffset, std::vector<double>* kept = nullptr)
    {
        double s = 0; int c = 0;
        for (auto e : v) if (ldb (e) > absGate) { s += e; ++c; }
        if (c == 0) return -1;
        const double rel = ldb (s / c) + relOffset;
        double s2 = 0; int c2 = 0;
        for (auto e : v) if (ldb (e) > absGate && ldb (e) > rel) { s2 += e; ++c2; if (kept) kept->push_back (ldb (e)); }
        return c2 ? s2 / c2 : -1;
    }
    void integrate() { const double e = gatedMean (mGates, -70.0, -10.0); I = e > 0 ? ldb (e) : -200; }
    void range()
    {
        std::vector<double> kept; kept.reserve (sGates.size());
        if (gatedMean (sGates, -70.0, -20.0, &kept) < 0 || kept.size() < 2) { LRA = 0; return; }
        std::sort (kept.begin(), kept.end());
        auto pct = [&] (double p) { const double i = p * (kept.size() - 1); const size_t a = (size_t) i; const double f = i - a;
                                    return a + 1 < kept.size() ? kept[a] * (1 - f) + kept[a + 1] * f : kept[a]; };
        LRA = pct (0.95) - pct (0.10);
    }
};
}
