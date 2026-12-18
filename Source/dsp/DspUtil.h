// Shared DSP helpers (no JUCE dependency so they can be unit-rendered offline).
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace dsp
{
constexpr float kPi    = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float semisToRatio (float s) { return std::exp2 (s / 12.0f); }
inline float midiToHz (float n)     { return 440.0f * std::exp2 ((n - 69.0f) / 12.0f); }
inline float clampf (float x, float a, float b) { return std::min (b, std::max (a, x)); }
// coefficient for exponential decay reaching 1/e after tau seconds
inline float decayCoef (float tauSec, float sr) { return tauSec <= 0.0f ? 0.0f : std::exp (-1.0f / (tauSec * sr)); }
inline float softClip (float x) { return std::tanh (x); }

struct Noise
{
    uint32_t s = 0x9E3779B9u;
    void seed (uint32_t v) { s = v ? v : 1u; }
    float next()  // white, -1..1
    {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return (float) (int32_t) s * (1.0f / 2147483648.0f);
    }
};

// Topology-preserving-transform state variable filter (Zavalishin / Simper)
struct SVF
{
    float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
    float lp = 0, bp = 0, hp = 0;
    void reset() { ic1 = ic2 = 0; }
    void set (float fc, float q, float sr)
    {
        fc = clampf (fc, 5.0f, sr * 0.48f);
        const float g = std::tan (kPi * fc / sr);
        k  = 1.0f / std::max (0.05f, q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void tick (float v0)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1;
        ic2 = 2 * v2 - ic2;
        lp = v2; bp = v1; hp = v0 - k * v1 - v2;
    }
};

struct OnePoleLP
{
    float z = 0, a = 0;
    void set (float fc, float sr) { a = std::exp (-kTwoPi * clampf (fc, 1.0f, sr * 0.49f) / sr); }
    float tick (float x) { z = x + a * (z - x); return z; }
};

struct DCBlock
{
    float x1 = 0, y1 = 0, r = 0.995f;
    float tick (float x) { float y = x - x1 + r * y1; x1 = x; y1 = y; return y; }
};

// PolyBLEP residual for band-limited discontinuities
inline float polyBlep (float t, float dt)
{
    if (t < dt)       { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt){ t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

// Fractional delay line with linear interpolation
struct DelayLine
{
    static constexpr int kSize = 8192; // power of two, >150 ms at 48k
    float buf[kSize] {};
    int w = 0;
    void clear() { std::fill (buf, buf + kSize, 0.0f); w = 0; }
    void push (float x) { buf[w] = x; w = (w + 1) & (kSize - 1); }
    float read (float delaySamples) const
    {
        delaySamples = clampf (delaySamples, 1.0f, (float) kSize - 2.0f);
        float rp = (float) w - delaySamples;
        while (rp < 0) rp += (float) kSize;
        const int i0 = (int) rp;
        const float f = rp - (float) i0;
        const float a = buf[i0 & (kSize - 1)], b = buf[(i0 + 1) & (kSize - 1)];
        return a + f * (b - a);
    }
};

// Simple ADSR with exponential-ish segments (analog style)
struct ADSR
{
    enum Stage { Idle, Attack, Decay, Sustain, Release };
    Stage stage = Idle;
    float v = 0, aC = 0, dC = 0, rC = 0, sus = 1;
    void set (float a, float d, float s, float r, float sr)
    {
        // attack overshoots toward 1.3 like analog RC charge, so it reaches 1 in ~a seconds
        aC = decayCoef (std::max (0.0005f, a) / 1.2f, sr);
        dC = decayCoef (std::max (0.001f, d) / 4.0f, sr);
        rC = decayCoef (std::max (0.001f, r) / 4.0f, sr);
        sus = s;
    }
    void gateOn()  { stage = Attack; }
    void gateOff() { if (stage != Idle) stage = Release; }
    void kill()    { stage = Idle; v = 0; }
    bool active() const { return stage != Idle; }
    float tick()
    {
        switch (stage)
        {
            case Attack:  v = 1.3f + (v - 1.3f) * aC; if (v >= 1.0f) { v = 1.0f; stage = Decay; } break;
            case Decay:   v = sus + (v - sus) * dC; if (std::fabs (v - sus) < 1e-4f) { v = sus; stage = Sustain; } break;
            case Sustain: v = sus; break;
            case Release: v *= rC; if (v < 1e-5f) { v = 0; stage = Idle; } break;
            case Idle: default: v = 0; break;
        }
        return v;
    }
};
} // namespace dsp
