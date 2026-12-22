// Tri-Circuit GT - amp DSP engine (no JUCE dependency).
// Three preamp topologies, 4x oversampled:
//   Marshall-style: cascaded 12AX7 stages -> cathode follower -> passive FMV tone stack
//   Mesa-style:     high-gain 12AX7 stages incl. a cold-biased clipper -> cathode follower -> FMV
//   Randall-style:  J201-style JFET stages -> active EQ, solid-state power amp with no sag
#pragma once
#include <array>
#include <cmath>
#include <algorithm>

namespace tc
{
constexpr double kPi = 3.14159265358979323846;
constexpr int kOS = 4;          // oversampling factor
constexpr int kMaxStages = 8;

// ------------------------------------------------------------------ filters
enum class F { LP, HP, Peak, LS, HS };
using Coefs = std::array<double, 5>; // b0 b1 b2 a1 a2 (a0 normalised)

inline Coefs rbj (F t, double f, double fs, double Q, double db = 0.0)
{
    const double A = std::pow (10.0, db / 40.0);
    const double w = 2.0 * kPi * std::min (f, fs * 0.49) / fs;
    const double c = std::cos (w), s = std::sin (w), al = s / (2.0 * Q);
    double b0, b1, b2, a0, a1, a2;
    switch (t)
    {
        case F::LP:   b0 = (1 - c) / 2; b1 = 1 - c; b2 = b0; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; break;
        case F::HP:   b0 = (1 + c) / 2; b1 = -(1 + c); b2 = b0; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; break;
        case F::Peak: b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * c; a2 = 1 - al / A; break;
        case F::LS: { const double q = 2 * std::sqrt (A) * al;
            b0 = A * ((A + 1) - (A - 1) * c + q); b1 = 2 * A * ((A - 1) - (A + 1) * c); b2 = A * ((A + 1) - (A - 1) * c - q);
            a0 = (A + 1) + (A - 1) * c + q; a1 = -2 * ((A - 1) + (A + 1) * c); a2 = (A + 1) + (A - 1) * c - q; break; }
        case F::HS:
        default: { const double q = 2 * std::sqrt (A) * al;
            b0 = A * ((A + 1) + (A - 1) * c + q); b1 = -2 * A * ((A - 1) + (A + 1) * c); b2 = A * ((A + 1) + (A - 1) * c - q);
            a0 = (A + 1) - (A - 1) * c + q; a1 = 2 * ((A - 1) - (A + 1) * c); a2 = (A + 1) - (A - 1) * c - q; break; }
    }
    return { b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0 };
}

struct BQ
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set (const Coefs& k) { b0 = k[0]; b1 = k[1]; b2 = k[2]; a1 = k[3]; a2 = k[4]; }
    void reset() { z1 = z2 = 0; }
    inline double run (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

struct IIR3
{
    std::array<double, 4> B { 1, 0, 0, 0 }, A { 1, 0, 0, 0 };
    std::array<double, 3> z { 0, 0, 0 };
    void reset() { z = { 0, 0, 0 }; }
    inline double run (double x)
    {
        const double y = B[0] * x + z[0];
        z[0] = B[1] * x - A[1] * y + z[1];
        z[1] = B[2] * x - A[2] * y + z[2];
        z[2] = B[3] * x - A[3] * y;
        return y;
    }
};

// ------------------------------------------------------------------ nonlinearities
inline double triode (double x) { return x > 0 ? std::tanh (x) : -1.5 * (1.0 - std::exp (x / 1.5)); }   // grid conduction (+) / cutoff (-)
inline double jfet (double v)                                                                             // square law, hard pinch-off
{
    if (v <= -1.0) return 0.0;
    if (v < 0.0)   return (1.0 + v) * (1.0 + v);
    return 1.0 + 0.6 * std::tanh (v / 0.3);
}
inline double cathodeFollower (double x)
{
    return x > 0 ? x / std::pow (1.0 + std::pow (x / 0.9, 4.0), 0.25) : -2.2 * std::tanh (-x / 2.2);
}

// ------------------------------------------------------------------ model definitions
enum class K { Triode, Jfet, Drive, CF };

struct StageDef { const char* name; K kind; double g, b, hp, lp, shF, shDb; bool mod, hot; };

struct ToneDef
{
    bool fmv;
    double R1, R2, R3, R4, C1, C2, C3, mid;           // passive FMV (R1 treble, R2 bass, R3 mid, R4 slope)
    double lowF, midF, midQ, midDb, highF;             // active EQ
    double exF, exQ, exDb;                             // active EQ extra presence peak
    double makeup;
};

struct PostDef { F t; double f, Q, db; };

struct ModelDef
{
    const char* name;
    std::array<StageDef, kMaxStages> st; int nSt;
    bool bright; double brightF, brightDb;
    ToneDef tone;
    double powerGain, sag; bool solidState;
    std::array<PostDef, 3> post; int nPost;
    double trim;
};

constexpr int kNumModels = 7;

inline const std::array<ModelDef, kNumModels>& models()
{
    static const std::array<ModelDef, kNumModels> m = []
    {
        std::array<ModelDef, kNumModels> a {};
        // Marshall JCM800-style
        a[0].name = "Marshall";
        a[0].st[0] = { "V1a 12AX7",     K::Triode, 2.2, 0.0,  25, 14000, 120, -5, false, false };
        a[0].st[1] = { "Gain + bright", K::Drive,  0, 0, 0, 0, 0, 0, false, false };
        a[0].st[2] = { "V1b 12AX7",     K::Triode, 11,  -0.1, 60, 9000,  300, -4, true,  false };
        a[0].st[3] = { "V2a 12AX7",     K::Triode, 4,   -0.35,90, 7000,  0,   0,  false, false };
        a[0].st[4] = { "V3a extra",     K::Triode, 3.5, -0.2, 120,6500,  0,   0,  false, true  };
        a[0].st[5] = { "Cathode foll.", K::CF,     0, 0, 0, 0, 0, 0, false, false };
        a[0].nSt = 6; a[0].bright = true; a[0].brightF = 2500; a[0].brightDb = 7;
        a[0].tone = { true, 220e3, 1e6, 25e3, 33e3, 470e-12, 22e-9, 22e-9, 0.65, 0,0,0,0,0, 0,0,0, 1 };
        a[0].powerGain = 1.4; a[0].sag = 0.6; a[0].solidState = false;
        a[0].post[0] = { F::HS, 3200, 0.707, 2.5 }; a[0].nPost = 1; a[0].trim = 0.9;

        // Mesa/Boogie Dual Rectifier-style
        a[1].name = "Mesa";
        a[1].st[0] = { "V1a 12AX7",     K::Triode, 2.6, 0.0,  20, 14000, 80, -3, false, false };
        a[1].st[1] = { "Gain + bright", K::Drive,  0, 0, 0, 0, 0, 0, false, false };
        a[1].st[2] = { "V1b 12AX7",     K::Triode, 13, -0.05, 35, 10000, 0, 0, true,  false };
        a[1].st[3] = { "V2a cold clip", K::Triode, 2.2,-1.15, 30, 8000,  0, 0, false, false };   // 39k unbypassed cathode
        a[1].st[4] = { "V2b 12AX7",     K::Triode, 12, -0.1,  40, 6000,  0, 0, false, false };
        a[1].st[5] = { "V3a extra",     K::Triode, 4,  -0.2,  50, 5500,  0, 0, false, true  };
        a[1].st[6] = { "Cathode foll.", K::CF,     0, 0, 0, 0, 0, 0, false, false };
        a[1].nSt = 7; a[1].bright = true; a[1].brightF = 3000; a[1].brightDb = 5;
        a[1].tone = { true, 250e3, 1e6, 25e3, 47e3, 500e-12, 22e-9, 22e-9, 0.35, 0,0,0,0,0, 0,0,0, 1 };
        a[1].powerGain = 1.8; a[1].sag = 1.3; a[1].solidState = false;
        a[1].post[0] = { F::LS, 110, 0.707, 3.5 }; a[1].post[1] = { F::Peak, 2800, 1.0, 1.5 }; a[1].nPost = 2; a[1].trim = 0.8;

        // Randall RG100ES-style
        a[2].name = "Randall";
        a[2].st[0] = { "J1 J201",       K::Jfet,  2.5, -0.5, 70,  16000, 0, 0, false, false };
        a[2].st[1] = { "Drive",         K::Drive, 0, 0, 0, 0, 0, 0, false, false };
        a[2].st[2] = { "J2 J201",       K::Jfet,  12,  -0.5, 110, 10000, 0, 0, true,  false };
        a[2].st[3] = { "J3 J201",       K::Jfet,  6,   -0.4, 150, 8000,  0, 0, false, false };
        a[2].st[4] = { "J4 extra",      K::Jfet,  4,  -0.45, 150, 7000,  0, 0, false, true  };
        a[2].nSt = 5; a[2].bright = false;
        a[2].tone = { false, 0,0,0,0,0,0,0,0, 110, 650, 0.8, -9, 3200, 4500, 1.2, 3, 1 };
        a[2].powerGain = 1.0; a[2].sag = 0.0; a[2].solidState = true; a[2].nPost = 0; a[2].trim = 1.05;

        // Vox AC30 Top Boost-style
        a[3].name = "Vox";
        a[3].st[0] = { "V1a 12AX7",     K::Triode, 2.0, 0.0,  20, 16000, 80, -2, false, false };
        a[3].st[1] = { "Volume + bright", K::Drive, 0, 0, 0, 0, 0, 0, false, false };
        a[3].st[2] = { "V1b Top Boost", K::Triode, 8,  -0.1,  30, 13000, 0, 0, true,  false };
        a[3].st[3] = { "V2a extra",     K::Triode, 3,  -0.2,  60, 9000,  0, 0, false, true  };
        a[3].st[4] = { "Cathode foll.", K::CF,     0, 0, 0, 0, 0, 0, false, false };
        a[3].nSt = 5; a[3].bright = true; a[3].brightF = 3500; a[3].brightDb = 8;
        a[3].tone = { true, 1e6, 1e6, 10e3, 100e3, 50e-12, 22e-9, 22e-9, 0.3, 0,0,0,0,0, 0,0,0, 1 };
        a[3].powerGain = 1.6; a[3].sag = 0.9; a[3].solidState = false;
        a[3].post[0] = { F::Peak, 2600, 1.2, 3 }; a[3].post[1] = { F::HS, 5000, 0.707, 2 }; a[3].nPost = 2; a[3].trim = 0.85;

        // Orange Rockerverb-style
        a[4].name = "Orange";
        a[4].st[0] = { "V1a 12AX7",     K::Triode, 2.4, 0.0,  30, 12000, 100, -4, false, false };
        a[4].st[1] = { "Gain + bright", K::Drive,  0, 0, 0, 0, 0, 0, false, false };
        a[4].st[2] = { "V1b 12AX7",     K::Triode, 12, -0.1,  45, 8000,  0, 0, true,  false };
        a[4].st[3] = { "V2a 12AX7",     K::Triode, 6,  -0.3,  70, 6000,  0, 0, false, false };
        a[4].st[4] = { "V3a extra",     K::Triode, 3,  -0.2,  90, 5500,  0, 0, false, true  };
        a[4].st[5] = { "Cathode foll.", K::CF,     0, 0, 0, 0, 0, 0, false, false };
        a[4].nSt = 6; a[4].bright = true; a[4].brightF = 1800; a[4].brightDb = 3;
        a[4].tone = { true, 250e3, 1e6, 25e3, 56e3, 470e-12, 47e-9, 47e-9, 0.85, 0,0,0,0,0, 0,0,0, 1 };
        a[4].powerGain = 1.7; a[4].sag = 0.8; a[4].solidState = false;
        a[4].post[0] = { F::Peak, 750, 0.8, 3.5 }; a[4].post[1] = { F::LS, 100, 0.707, 2 }; a[4].post[2] = { F::HS, 4500, 0.707, -3 };
        a[4].nPost = 3; a[4].trim = 0.75;

        // Peavey 5150-style
        a[5].name = "Peavey";
        a[5].st[0] = { "V1a 12AX7",     K::Triode, 2.6, 0.0,  40, 14000, 150, -5, false, false };
        a[5].st[1] = { "Pre gain + bright", K::Drive, 0, 0, 0, 0, 0, 0, false, false };
        a[5].st[2] = { "V1b 12AX7",     K::Triode, 14, -0.05, 60, 10000, 0, 0, true,  false };
        a[5].st[3] = { "V2a cold clip", K::Triode, 2.6,-0.95, 80, 8000,  0, 0, false, false };
        a[5].st[4] = { "V2b 12AX7",     K::Triode, 10, -0.1,  100,7000,  0, 0, false, false };
        a[5].st[5] = { "V3a 12AX7",     K::Triode, 4,  -0.4,  120,6000,  0, 0, false, false };
        a[5].st[6] = { "V3b extra",     K::Triode, 3,  -0.2,  120,5500,  0, 0, false, true  };
        a[5].st[7] = { "Cathode foll.", K::CF,     0, 0, 0, 0, 0, 0, false, false };
        a[5].nSt = 8; a[5].bright = true; a[5].brightF = 3000; a[5].brightDb = 6;
        a[5].tone = { true, 250e3, 1e6, 25e3, 47e3, 470e-12, 22e-9, 22e-9, 0.5, 0,0,0,0,0, 0,0,0, 1 };
        a[5].powerGain = 1.9; a[5].sag = 0.4; a[5].solidState = false;
        a[5].post[0] = { F::LS, 90, 0.707, 3 }; a[5].post[1] = { F::HS, 3500, 0.707, 3 }; a[5].nPost = 2; a[5].trim = 0.55;

        // Fender blackface-style (Twin / Deluxe Reverb)
        a[6].name = "Fender";
        a[6].st[0] = { "V1a 12AX7",     K::Triode, 1.8, 0.0,  15, 18000, 60, -1, false, false };
        a[6].st[1] = { "Volume + bright", K::Drive, 0, 0, 0, 0, 0, 0, false, false };
        a[6].st[2] = { "V1b 12AX7",     K::Triode, 5,  -0.05, 20, 14000, 0, 0, true,  false };
        a[6].st[3] = { "V2a extra",     K::Triode, 3,  -0.15, 40, 10000, 0, 0, false, true  };
        a[6].nSt = 4; a[6].bright = true; a[6].brightF = 2200; a[6].brightDb = 9;
        a[6].tone = { true, 250e3, 250e3, 10e3, 100e3, 250e-12, 100e-9, 47e-9, 0.68, 0,0,0,0,0, 0,0,0, 1 };
        a[6].powerGain = 1.1; a[6].sag = 0.5; a[6].solidState = false;
        a[6].post[0] = { F::Peak, 110, 0.9, 2 }; a[6].post[1] = { F::HS, 4200, 0.707, 2.5 }; a[6].nPost = 2; a[6].trim = 1.4;
        return a;
    }();
    return m;
}

struct CabDef { std::array<PostDef, 5> f; };
inline const std::array<CabDef, 3>& cabs()
{
    static const std::array<CabDef, 3> c {{
        {{{ { F::HP, 75, 0.7, 0 }, { F::Peak, 110, 1.2, 3 }, { F::Peak, 2200, 1.0, 3 },  { F::LP, 4800, 0.9, 0 }, { F::LP, 6500, 0.6, 0 } }}},  // Classic
        {{{ { F::HP, 70, 0.7, 0 }, { F::Peak, 120, 1.1, 2 }, { F::Peak, 3500, 1.2, 4 },  { F::LP, 6500, 0.8, 0 }, { F::LP, 8500, 0.6, 0 } }}},  // Center
        {{{ { F::HP, 80, 0.7, 0 }, { F::Peak, 100, 1.3, 4 }, { F::Peak, 1600, 1.0, -3 }, { F::LP, 3200, 0.7, 0 }, { F::LP, 5000, 0.6, 0 } }}}   // Off-axis
    }};
    return c;
}

// Is stage i of the model running with this MOD setting? (Hot-Wired switches in the extra stage)
inline bool stageActive (const StageDef& d, int mod) { return ! (d.hot && mod < 2); }

// ------------------------------------------------------------------ FMV tone stack (Yeh & Smith, DAFx 2006)
struct Analog3 { double b1, b2, b3, a1, a2, a3; };

inline Analog3 fmvAnalog (const ToneDef& p, double t, double m, double l)
{
    const double R1 = p.R1, R2 = p.R2, R3 = p.R3, R4 = p.R4, C1 = p.C1, C2 = p.C2, C3 = p.C3;
    Analog3 r;
    r.b1 = t*C1*R1 + m*C3*R3 + l*(C1*R2 + C2*R2) + (C1*R3 + C2*R3);
    r.b2 = t*(C1*C2*R1*R4 + C1*C3*R1*R4) - m*m*(C1*C3*R3*R3 + C2*C3*R3*R3) + m*(C1*C3*R1*R3 + C1*C3*R3*R3 + C2*C3*R3*R3)
         + l*(C1*C2*R1*R2 + C1*C2*R2*R4 + C1*C3*R2*R4) + l*m*(C1*C3*R2*R3 + C2*C3*R2*R3) + (C1*C2*R1*R3 + C1*C2*R3*R4 + C1*C3*R3*R4);
    r.b3 = l*m*(C1*C2*C3*R1*R2*R3 + C1*C2*C3*R2*R3*R4) - m*m*(C1*C2*C3*R1*R3*R3 + C1*C2*C3*R3*R3*R4)
         + m*(C1*C2*C3*R1*R3*R3 + C1*C2*C3*R3*R3*R4) + t*C1*C2*C3*R1*R3*R4 - t*m*C1*C2*C3*R1*R3*R4 + t*l*C1*C2*C3*R1*R2*R4;
    r.a1 = (C1*R1 + C1*R3 + C2*R3 + C2*R4 + C3*R4) + m*C3*R3 + l*(C1*R2 + C2*R2);
    r.a2 = m*(C1*C3*R1*R3 - C2*C3*R3*R4 + C1*C3*R3*R3 + C2*C3*R3*R3) + l*m*(C1*C3*R2*R3 + C2*C3*R2*R3) - m*m*(C1*C3*R3*R3 + C2*C3*R3*R3)
         + l*(C1*C2*R2*R4 + C1*C2*R1*R2 + C1*C3*R2*R4 + C2*C3*R2*R4) + (C1*C2*R1*R4 + C1*C3*R1*R4 + C1*C2*R3*R4 + C1*C2*R1*R3 + C1*C3*R3*R4 + C2*C3*R3*R4);
    r.a3 = l*m*(C1*C2*C3*R1*R2*R3 + C1*C2*C3*R2*R3*R4) - m*m*(C1*C2*C3*R1*R3*R3 + C1*C2*C3*R3*R3*R4)
         + m*(C1*C2*C3*R3*R3*R4 + C1*C2*C3*R1*R3*R3 - C1*C2*C3*R1*R3*R4) + l*C1*C2*C3*R1*R2*R4 + C1*C2*C3*R1*R3*R4;
    return r;
}

inline double fmvMag (const Analog3& a, double f)
{
    const double w = 2 * kPi * f;
    const double nr = -a.b2 * w * w, ni = a.b1 * w - a.b3 * w * w * w;
    const double dr = 1 - a.a2 * w * w, di = a.a1 * w - a.a3 * w * w * w;
    return std::sqrt ((nr * nr + ni * ni) / (dr * dr + di * di));
}

inline void bilinear3 (const Analog3& an, double fs, IIR3& out)
{
    const double c = 2 * fs;
    const double b[4] = { 0, an.b1, an.b2, an.b3 }, a[4] = { 1, an.a1, an.a2, an.a3 };
    static const double P[4][4] = { { 1, 3, 3, 1 }, { 1, 1, -1, -1 }, { 1, -1, -1, 1 }, { 1, -3, 3, -1 } };
    double B[4] = { 0, 0, 0, 0 }, A[4] = { 0, 0, 0, 0 };
    for (int k = 0; k < 4; ++k)
    {
        const double ck = std::pow (c, k);
        for (int i = 0; i < 4; ++i) { B[i] += b[k] * ck * P[k][i]; A[i] += a[k] * ck * P[k][i]; }
    }
    for (int i = 0; i < 4; ++i) { out.B[(size_t) i] = B[i] / A[0]; out.A[(size_t) i] = A[i] / A[0]; }
}

inline double potLog (double x) { return std::exp ((x - 1.0) * 3.4); }

// MID knob 0..1 -> mid pot position; 0.5 gives the model's stock voicing
inline double midPos (double stock, double mid)
{
    return mid < 0.5 ? std::max (0.01, stock * mid / 0.5) : stock + (1.0 - stock) * (mid - 0.5) / 0.5;
}

// ------------------------------------------------------------------ engine
struct Params
{
    int model = 0, mod = 0, mic = 0;
    double drive = 0.6, low = 0.5, mid = 0.5, high = 0.55, presence = 0.5, depth = 0.5, level = 0.5, inputDb = 0.0;
    bool gate = true, bypass = false, cab = true;
    double gateThrDb = -58.0;   // noise gate threshold (dBFS, after input trim)
};

class Engine
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate; fo = fs * kOS;
        const double qs[4] = { 0.5098, 0.6013, 0.9000, 2.5629 };   // 8th-order Butterworth
        for (int i = 0; i < 4; ++i)
        {
            up[(size_t) i].set (rbj (F::LP, 0.45 * fs, fo, qs[i])); up[(size_t) i].reset();
            dn[(size_t) i].set (rbj (F::LP, 0.45 * fs, fo, qs[i])); dn[(size_t) i].reset();
        }
        genvDecay = std::exp (-1.0 / (0.04 * fs));
        gAtt = 1.0 - std::exp (-1.0 / (0.0004 * fs));
        gRel = 1.0 - std::exp (-1.0 / (0.035 * fs));
        smooth = 1.0 - std::exp (-1.0 / (0.012 * fs));
        genv = 0; gg = 1;
        built = false;
        setParams (p);
        driveCur = driveTgt; outCur = outTgt;
    }

    void setParams (const Params& np)
    {
        const bool rebuild = ! built || np.model != p.model || np.mod != p.mod;
        const bool newCab  = ! built || np.mic != p.mic;
        p = np;
        if (rebuild) build();
        if (newCab) buildCab();
        knobs();
        built = true;
    }

    // Stage output peaks since the last call (index = running non-drive stages in order)
    int takePeaks (float* dest)
    {
        int n = 0;
        for (int i = 0; i < nst; ++i)
            if (st[(size_t) i].kind != K::Drive) { dest[n++] = (float) st[(size_t) i].pk; st[(size_t) i].pk = 0; }
        return n;
    }

    inline float process (float input)
    {
        double x = input;
        if (p.bypass) return input;

        x *= inG;
        const double ax = std::abs (x);
        genv = std::max (ax, genv * genvDecay);
        if (p.gate) { const double tgt = genv > gateThr ? 1.0 : 0.0; gg += (tgt - gg) * (tgt > gg ? gAtt : gRel); x *= gg; }

        driveCur += (driveTgt - driveCur) * smooth;
        outCur   += (outTgt - outCur) * smooth;

        double w = 0;
        for (int k = 0; k < kOS; ++k)
        {
            double u = (k == 0 ? x * kOS : 0.0);
            for (auto& f : up) u = f.run (u);
            double v = chain (u);
            for (auto& f : dn) v = f.run (v);
            w = v;
        }
        double y = w;
        if (p.cab) for (auto& f : cab) y = f.run (y);
        y *= outCur;
        if (! std::isfinite (y)) { resetState(); y = 0; }
        return (float) y;
    }

private:
    struct Stage
    {
        K kind = K::Triode;
        double g = 1, b = 0, off = 0, norm = 1, hpA = 1, hpX = 0, hpY = 0, lpB = 1, lpY = 0, pk = 0;
        bool hasShelf = false; BQ shelf;
    };

    void build()
    {
        const auto& M = models()[(size_t) p.model];
        const double mm = p.mod == 0 ? 1.0 : 2.2;
        nst = 0;
        for (int i = 0; i < M.nSt; ++i)
        {
            const auto& d = M.st[(size_t) i];
            if (! stageActive (d, p.mod)) continue;
            Stage s; s.kind = d.kind;
            if (d.kind == K::Triode || d.kind == K::Jfet)
            {
                s.g = d.g * (d.mod ? mm : 1.0); s.b = d.b;
                s.hpA = 1.0 / (1.0 + 2 * kPi * d.hp / fo);
                s.lpB = 1.0 - std::exp (-2 * kPi * d.lp / fo);
                s.hasShelf = d.shF > 0;
                if (s.hasShelf) s.shelf.set (rbj (F::LS, d.shF, fo, 0.707, d.shDb));
                if (d.kind == K::Triode) s.off = triode (d.b);
                else { s.off = jfet (d.b); s.norm = 1.0 / (2.0 * (1.0 + d.b)); }
            }
            st[(size_t) nst++] = s;
        }
        for (auto& f : act) f.reset();
        tone.reset(); bright.reset();
        sagEnv = 0; dcX = dcY = 0;
        sagA = 1.0 - std::exp (-1.0 / (0.004 * fo));
        sagR = 1.0 - std::exp (-1.0 / (0.15 * fo));
        dcA = 1.0 / (1.0 + 2 * kPi * 15.0 / fo);
        nPost = M.nPost;
        for (int i = 0; i < nPost; ++i) { const auto& q = M.post[(size_t) i]; post[(size_t) i].set (rbj (q.t, q.f, fo, q.Q, q.db)); post[(size_t) i].reset(); }
    }

    void buildCab()
    {
        const auto& C = cabs()[(size_t) p.mic];
        for (size_t i = 0; i < 5; ++i) { cab[i].set (rbj (C.f[i].t, C.f[i].f, fs, C.f[i].Q, C.f[i].db)); cab[i].reset(); }
    }

    void knobs()
    {
        gateThr = std::pow (10.0, p.gateThrDb / 20.0);
        const auto& M = models()[(size_t) p.model];
        driveTgt = 0.008 * std::pow (10.0, 2.1 * p.drive);
        if (M.bright) bright.set (rbj (F::HS, M.brightF, fo, 0.707, M.brightDb * std::pow (1.0 - p.drive, 1.3)));
        else bright.set ({ 1, 0, 0, 0, 0 });

        const auto& T = M.tone;
        if (T.fmv)
        {
            bilinear3 (fmvAnalog (T, p.high, midPos (T.mid, p.mid), potLog (p.low)), fo, tone);
            makeup = 1.0 / fmvMag (fmvAnalog (T, 0.5, T.mid, potLog (0.5)), 700.0);
        }
        else
        {
            act[0].set (rbj (F::LS, T.lowF, fo, 0.707, (p.low - 0.5) * 24));
            act[1].set (rbj (F::Peak, T.midF, fo, T.midQ, T.midDb + (p.mid - 0.5) * 24));
            act[2].set (rbj (F::HS, T.highF, fo, 0.707, (p.high - 0.5) * 24));
            act[3].set (rbj (F::Peak, T.exF, fo, T.exQ, T.exDb));
            makeup = T.makeup;
        }
        presEq.set (rbj (F::HS, 3500, fo, 0.707, (p.presence - 0.5) * 16));   // power-section presence
        depthEq.set (rbj (F::Peak, 90, fo, 0.8, (p.depth - 0.5) * 16));      // power-section resonance/depth
        outTgt = std::pow (10.0, (p.level * 36.0 - 24.0) / 20.0) * M.trim;
        inG = std::pow (10.0, p.inputDb / 20.0);
    }

    inline double chain (double u)
    {
        const auto& M = models()[(size_t) p.model];
        double x = u;
        for (int i = 0; i < nst; ++i)
        {
            auto& s = st[(size_t) i];
            if (s.kind == K::Drive) { x *= driveCur; x = bright.run (x); continue; }
            if (s.kind == K::CF) { x = cathodeFollower (x); s.pk = std::max (s.pk, std::abs (x)); continue; }
            const double h = s.hpA * (s.hpY + x - s.hpX); s.hpX = x; s.hpY = h; x = h;   // coupling cap
            if (s.hasShelf) x = s.shelf.run (x);                                         // cathode bypass cap
            x *= s.g;
            x = s.kind == K::Jfet ? -(jfet (x + s.b) - s.off) * s.norm : -(triode (x + s.b) - s.off);
            s.lpY += (x - s.lpY) * s.lpB; x = s.lpY;                                     // Miller capacitance
            s.pk = std::max (s.pk, std::abs (x));
        }
        if (M.tone.fmv) x = tone.run (x);
        else for (auto& f : act) x = f.run (x);

        x *= makeup * M.powerGain;
        const double a = std::abs (x);
        sagEnv += (a - sagEnv) * (a > sagEnv ? sagA : sagR);
        x /= (1.0 + M.sag * sagEnv);
        x = M.solidState ? x / std::pow (1.0 + std::pow (std::abs (x), 5.0), 0.2) : std::tanh (x);
        const double d = dcA * (dcY + x - dcX); dcX = x; dcY = d; x = d;
        x = depthEq.run (presEq.run (x));
        for (int i = 0; i < nPost; ++i) x = post[(size_t) i].run (x);
        return x;
    }

    void resetState()
    {
        for (auto& f : up) f.reset();
        for (auto& f : dn) f.reset();
        for (auto& f : cab) f.reset();
        build();
    }

    Params p;
    bool built = false;
    double fs = 48000, fo = 192000;
    std::array<BQ, 4> up, dn, act;
    std::array<BQ, 5> cab;
    std::array<BQ, 3> post; int nPost = 0;
    std::array<Stage, kMaxStages> st; int nst = 0;
    BQ bright, presEq, depthEq; IIR3 tone;
    double makeup = 1, driveTgt = 0.1, driveCur = 0.1, outTgt = 0.5, outCur = 0.5, inG = 1, smooth = 0.002;
    double genv = 0, gg = 1, gateThr = 0.0013, genvDecay = 0.9995, gAtt = 0.05, gRel = 0.0006;
    double sagEnv = 0, sagA = 0, sagR = 0, dcA = 1, dcX = 0, dcY = 0;
};
} // namespace tc
