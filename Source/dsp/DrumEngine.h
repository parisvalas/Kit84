// Kit84 drum engine: fully synthesized voices with two machine models
//   Model 0 = "TR-909 style" (analog drums, 6-bit cymbals)
//   Model 1 = "DrumTraks style" (8-bit companded, ~25 kHz sample-playback character)
// No samples from either machine are used.
#pragma once
#include "DspUtil.h"
#include <array>

namespace kit84
{
using namespace dsp;

enum Inst { Kick, Snare, Rim, Clap, LowTom, MidTom, HiTom, ClosedHat, OpenHat, Crash, Ride, Cowbell, Tambourine, Cabasa, NumInst };

inline const char* instId (int i)
{
    static const char* ids[] = { "kick","snare","rim","clap","ltom","mtom","htom","chh","ohh","crash","ride","cowbell","tamb","cabasa" };
    return ids[i];
}
inline const char* instName (int i)
{
    static const char* n[] = { "Kick","Snare","Rim","Clap","Low Tom","Mid Tom","Hi Tom","Closed HH","Open HH","Crash","Ride","Cowbell","Tambourine","Cabasa" };
    return n[i];
}

// GM-compatible note map (works with Logic Drum Machine Designer / Ableton Drum Rack note layouts)
inline int noteToInst (int note)
{
    switch (note)
    {
        case 35: case 36: return Kick;
        case 37:          return Rim;
        case 38: case 40: return Snare;
        case 39:          return Clap;
        case 41: case 43: return LowTom;
        case 45: case 47: return MidTom;
        case 48: case 50: return HiTom;
        case 42: case 44: return ClosedHat;
        case 46:          return OpenHat;
        case 49: case 52: case 55: case 57: return Crash;
        case 51: case 53: case 59: return Ride;
        case 56:          return Cowbell;
        case 54:          return Tambourine;
        case 69: case 70: return Cabasa;
        default:          return -1;
    }
}
inline int instDefaultNote (int i)
{
    static const int n[] = { 36,38,37,39,41,45,48,42,46,49,51,56,54,69 };
    return n[i];
}

struct InstParams { float level = 0.8f, tune = 0.0f /*semis*/, decay = 0.5f /*0..1*/, pan = 0.0f /*-1..1*/; };

struct GlobalParams
{
    int   model = 0;       // 0 = 909, 1 = DrumTraks
    float lofi = 0.0f;     // extra crush 0..1
    float drive = 0.0f;    // 0..1
    float velSens = 0.7f;  // 0..1
    float master = 0.8f;
};

// map decay knob 0..1 -> multiplier 0.3..3 (0.5 = 0.95, roughly nominal)
inline float decayMult (float d) { return 0.3f * std::pow (10.0f, d); }

// 6 square oscillators at the classic "metallic" inharmonic ratios
struct Metal
{
    float ph[6] {};
    float tick (float base, float sr)
    {
        static const float r[6] = { 1.0f, 1.4828f, 1.8004f, 2.5462f, 2.6303f, 3.8971f };
        float s = 0;
        for (int i = 0; i < 6; ++i)
        {
            ph[i] += base * r[i] / sr;
            ph[i] -= std::floor (ph[i]);
            s += ph[i] < 0.5f ? 1.0f : -1.0f;
        }
        return s * (1.0f / 6.0f);
    }
};

class DrumVoice
{
public:
    int inst = Kick;
    bool active = false;

    void prepare (float sampleRate, int instrument, uint32_t seed)
    {
        sr = sampleRate; inst = instrument; noise.seed (seed);
        active = false;
    }

    void choke() { if (active) chokeEnv = 0.995f; } // fast ~5ms fade

    void trigger (float velocity, const InstParams& p, const GlobalParams& g)
    {
        model = g.model;
        vel = velocity;
        const float tuneR = semisToRatio (p.tune);
        const float dm = decayMult (p.decay);
        t = 0; silent = 0; active = true; chokeEnv = 1.0f; chokeGain = 1.0f;
        ph1 = ph2 = 0; pEnv = 1; aEnv = 1; nEnv = 1; tEnv = 1; clickEnv = 1;
        f1.reset(); f2.reset(); f3.reset();
        metal = Metal();
        for (int i = 0; i < 6; ++i) metal.ph[i] = 0.17f * (float) i; // decorrelate start

        const bool tr = (model == 1);
        switch (inst)
        {
            case Kick:
                base = (tr ? 60.0f : 50.0f) * tuneR;
                pAmt = tr ? 1.6f : 3.2f;
                pC   = decayCoef (tr ? 0.012f : 0.018f, sr);
                aC   = decayCoef ((tr ? 0.14f : 0.19f) * dm, sr);
                clickC = decayCoef (0.0015f, sr);
                f1.set (tr ? 3500.0f : 6000.0f, 0.7f, sr);
                break;
            case Snare:
                base = (tr ? 200.0f : 185.0f) * tuneR;
                pAmt = 0.35f; pC = decayCoef (0.008f, sr);
                tC   = decayCoef (tr ? 0.06f : 0.075f, sr);
                nC   = decayCoef ((tr ? 0.16f : 0.13f) * dm, sr);
                f1.set (tr ? 1800.0f : 1200.0f, 0.7f, sr);   // noise HPF
                f2.set (tr ? 6500.0f : 9000.0f, 0.7f, sr);   // noise LPF
                break;
            case Rim:
                base = 480.0f * tuneR;
                aC = decayCoef ((tr ? 0.03f : 0.018f) * dm, sr);
                f1.set (tr ? 2500.0f : 3200.0f, 0.7f, sr);
                break;
            case Clap:
                nC = decayCoef (0.004f, sr);
                aC = decayCoef ((tr ? 0.11f : 0.14f) * dm, sr);
                f1.set ((tr ? 1300.0f : 1050.0f) * tuneR, 1.6f, sr);
                f2.set (500.0f, 0.7f, sr);
                break;
            case LowTom: case MidTom: case HiTom:
            {
                const float b909[3] = { 95.0f, 140.0f, 200.0f };
                const float bTR [3] = { 110.0f, 160.0f, 230.0f };
                const int k = inst - LowTom;
                base = (tr ? bTR[k] : b909[k]) * tuneR;
                pAmt = tr ? 0.35f : 0.55f;
                pC   = decayCoef (0.06f, sr);
                aC   = decayCoef ((tr ? 0.17f : 0.22f) * dm, sr);
                nC   = decayCoef (0.025f, sr);
                f1.set (base * 6.0f, 0.8f, sr);
                break;
            }
            case ClosedHat: case OpenHat:
                base = (tr ? 420.0f : 380.0f) * tuneR;
                aC = decayCoef ((inst == ClosedHat ? (tr ? 0.035f : 0.045f) : (tr ? 0.30f : 0.40f)) * dm, sr);
                f1.set (tr ? 6500.0f : 7500.0f, 0.7f, sr);  // HPF
                f2.set (tr ? 9000.0f : 11000.0f, 0.9f, sr); // BPF
                break;
            case Crash:
                base = (tr ? 470.0f : 430.0f) * tuneR;
                aC = decayCoef ((tr ? 0.9f : 1.3f) * dm, sr);
                tC = decayCoef (0.05f, sr);
                f1.set (4500.0f, 0.7f, sr);
                f2.set (8000.0f, 0.5f, sr);
                break;
            case Ride:
                base = (tr ? 520.0f : 495.0f) * tuneR;
                aC = decayCoef ((tr ? 1.0f : 1.5f) * dm, sr);
                tC = decayCoef (0.02f, sr);
                f1.set (3500.0f, 0.7f, sr);
                f2.set (6200.0f, 1.2f, sr);
                break;
            case Cowbell:
                base = 540.0f * tuneR;
                tC = decayCoef (0.012f, sr);
                aC = decayCoef ((tr ? 0.13f : 0.11f) * dm, sr);
                f1.set (2600.0f * tuneR, 2.5f, sr);
                break;
            case Tambourine:
                base = 2700.0f * tuneR;
                aC = decayCoef (0.14f * dm, sr);
                nC = decayCoef (0.006f, sr);
                f1.set (6000.0f, 0.7f, sr);
                f2.set (10000.0f, 1.0f, sr);
                break;
            case Cabasa:
                aC = decayCoef (0.055f * dm, sr);
                f1.set (5500.0f * tuneR, 0.7f, sr);
                f2.set (9500.0f * tuneR, 1.2f, sr);
                break;
            default: break;
        }
        // sample-and-hold / bit-depth character
        holdStep = tr ? (25000.0f / sr) : 1.0f;
        holdPh = 1.0f; held = 0;
        crushBits = (tr ? 8.0f : ((inst >= ClosedHat && inst <= Ride) ? 6.0f : 0.0f)) - g.lofi * 4.0f;
        if (! tr && crushBits < 0) crushBits = g.lofi > 0 ? 12.0f - g.lofi * 8.0f : 0.0f;
        if (g.lofi > 0) holdStep *= (1.0f - 0.7f * g.lofi);
        muLaw = tr;
        outLP.set (tr ? 11000.0f : 20000.0f, sr);
        outLP2.set (tr ? 11000.0f : 20000.0f, sr);
    }

    float process()
    {
        if (! active) return 0.0f;
        float y = synth();
        y = character (y);
        // choke handling
        if (chokeEnv < 1.0f) { chokeGain *= chokeEnv; if (chokeGain < 1e-4f) active = false; }
        y *= chokeGain;
        ++t;
        // deactivate after ~85 ms of near-silence (past the first 20 ms)
        if (std::fabs (y) < 1e-5f) { if (++silent > 4096 && t > (int) (sr * 0.02f)) active = false; }
        else silent = 0;
        return y;
    }

private:
    float sr = 48000;
    int model = 0, t = 0, silent = 0;
    float vel = 1;
    Noise noise;
    SVF f1, f2, f3;
    Metal metal;
    OnePoleLP outLP, outLP2;
    float base = 100, pAmt = 0, ph1 = 0, ph2 = 0;
    float pEnv = 1, aEnv = 1, nEnv = 1, tEnv = 1, clickEnv = 1;
    float pC = 0, aC = 0, nC = 0, tC = 0, clickC = 0;
    float chokeEnv = 1, chokeGain = 1;
    float holdStep = 1, holdPh = 1, held = 0, crushBits = 0;
    bool muLaw = false;

    float sine (float& ph, float f) { ph += f / sr; ph -= std::floor (ph); return std::sin (kTwoPi * ph); }

    float synth()
    {
        const bool tr = (model == 1);
        switch (inst)
        {
            case Kick:
            {
                const float f = base * (1.0f + pAmt * pEnv);
                pEnv *= pC; aEnv *= aC; clickEnv *= clickC;
                float body = sine (ph1, f);
                body = tr ? body : std::tanh (1.8f * body) * 0.85f; // 909 waveshaped sine
                f1.tick (noise.next());
                const float click = (tr ? 0.25f : 0.6f) * clickEnv * (f1.lp + (t < 2 ? 1.0f : 0.0f));
                return (body * aEnv + click) * 0.95f;
            }
            case Snare:
            {
                const float f = base * (1.0f + pAmt * pEnv);
                pEnv *= pC; tEnv *= tC; nEnv *= nC;
                const float tone = 0.6f * sine (ph1, f) + 0.4f * sine (ph2, f * 1.78f);
                f1.tick (noise.next()); f2.tick (f1.hp);
                const float nz = f2.lp;
                return tr ? (0.45f * tone * tEnv + 0.9f * nz * nEnv) : (0.6f * tone * tEnv + 0.75f * nz * nEnv);
            }
            case Rim:
            {
                aEnv *= aC;
                const float s = sine (ph1, base) + 0.7f * sine (ph2, base * 3.58f);
                f1.tick (noise.next());
                const float x = std::tanh (2.5f * s) * aEnv + (t < 48 ? 0.4f * f1.hp : 0.0f);
                return x * 0.6f;
            }
            case Clap:
            {
                // four bursts 10 ms apart, then a diffuse tail
                const float ms = (float) t * 1000.0f / sr;
                float burst = 0;
                const int k = (int) (ms / (tr ? 8.0f : 11.0f));
                if (k < 3) { const float local = ms - (float) k * (tr ? 8.0f : 11.0f); burst = std::exp (-local / 2.5f); }
                else       { aEnv *= aC; burst = aEnv; }
                nEnv = burst; // used for idle detection
                if (k < 3) aEnv = 1.0f;
                f1.tick (noise.next()); f2.tick (f1.bp);
                return 1.6f * f2.hp * burst;
            }
            case LowTom: case MidTom: case HiTom:
            {
                const float f = base * (1.0f + pAmt * pEnv);
                pEnv *= pC; aEnv *= aC; nEnv *= nC;
                const float s = sine (ph1, f);
                f1.tick (noise.next());
                return (tr ? s : std::tanh (1.4f * s)) * aEnv * 0.85f + 0.12f * f1.bp * nEnv;
            }
            case ClosedHat: case OpenHat:
            {
                aEnv *= aC;
                const float m = metal.tick (base, sr);
                const float x = 0.7f * m + 0.5f * noise.next();
                f1.tick (x); f2.tick (f1.hp);
                return (0.6f * f2.bp + 0.4f * f1.hp) * aEnv * 1.3f;
            }
            case Crash: case Ride:
            {
                aEnv *= aC; tEnv *= tC;
                const float m = metal.tick (base, sr);
                const float m2 = metal.tick (base * 1.234f, sr); // second bank adds density
                const bool crash = inst == Crash;
                const float x = crash ? (0.4f * m + 0.3f * m2 + 0.6f * noise.next())
                                      : (0.6f * m + 0.4f * m2 + 0.15f * noise.next());
                f1.tick (x); f2.tick (f1.hp);
                const float body = crash ? (0.5f * f1.hp + 0.5f * f2.bp) : (0.35f * f1.hp + 0.9f * f2.bp);
                return body * (aEnv * 0.8f + 0.5f * tEnv) * 0.9f;
            }
            case Cowbell:
            {
                aEnv *= aC; tEnv *= tC;
                ph1 += base / sr; ph1 -= std::floor (ph1);
                ph2 += base * 1.4815f / sr; ph2 -= std::floor (ph2);
                const float sq = (ph1 < 0.5f ? 1.0f : -1.0f) + (ph2 < 0.5f ? 1.0f : -1.0f);
                f1.tick (sq);
                return f1.bp * (0.55f * tEnv + 0.45f * aEnv) * 0.35f;
            }
            case Tambourine:
            {
                aEnv *= aC;
                const float ms = (float) t * 1000.0f / sr;
                const float shake = 1.0f + 0.6f * std::exp (-std::fabs (ms - 18.0f) / 4.0f) + 0.4f * std::exp (-std::fabs (ms - 41.0f) / 5.0f);
                const float m = metal.tick (base, sr);
                const float x = 0.5f * m + 0.7f * noise.next();
                f1.tick (x); f2.tick (f1.hp);
                return (0.5f * f2.bp + 0.4f * f1.hp) * aEnv * shake * 0.8f;
            }
            case Cabasa:
            {
                aEnv *= aC;
                const float ms = (float) t * 1000.0f / sr;
                const float att = std::min (1.0f, ms / 4.0f);
                f1.tick (noise.next()); f2.tick (f1.hp);
                return (0.7f * f2.bp + 0.3f * f1.hp) * aEnv * att * 0.9f;
            }
            default: return 0.0f;
        }
    }

    float character (float x)
    {
        if (holdStep < 1.0f) // sample-rate reduction (zero-order hold)
        {
            holdPh += holdStep;
            if (holdPh >= 1.0f) { holdPh -= 1.0f; held = x; }
            x = held;
        }
        if (crushBits > 1.0f)
        {
            const float levels = std::exp2 (crushBits - 1.0f);
            if (muLaw)
            {   // 8-bit mu-law companding, like many early-80s sample ROM machines
                const float mu = 255.0f;
                const float s = x < 0 ? -1.0f : 1.0f;
                float c = s * std::log1p (mu * std::min (1.0f, std::fabs (x))) / std::log1p (mu);
                c = std::round (c * levels) / levels;
                x = (c < 0 ? -1.0f : 1.0f) * (std::pow (1.0f + mu, std::fabs (c)) - 1.0f) / mu;
            }
            else
                x = std::round (x * levels) / levels;
        }
        return outLP2.tick (outLP.tick (x));
    }
};

class DrumEngine
{
public:
    InstParams inst[NumInst];
    GlobalParams global;

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (int i = 0; i < NumInst; ++i) voices[i].prepare (sr, i, 0x1234567u + (uint32_t) i * 7919u);
        dcL = dcR = DCBlock();
    }

    void noteOn (int note, float velocity01)
    {
        const int i = noteToInst (note);
        if (i < 0) return;
        if (i == ClosedHat) voices[OpenHat].choke();
        const float v = 1.0f - global.velSens + global.velSens * velocity01;
        voices[i].trigger (v, inst[i], global);
        gains[i] = v;
    }

    // Renders stereo, adding into L/R
    void render (float* L, float* R, int n)
    {
        float pl[NumInst], pr[NumInst];
        for (int i = 0; i < NumInst; ++i)
        {
            const float p = (inst[i].pan + 1.0f) * 0.25f * kPi;
            const float lv = inst[i].level * inst[i].level * 1.5f;
            pl[i] = std::cos (p) * lv; pr[i] = std::sin (p) * lv;
        }
        const float drv = 1.0f + global.drive * 6.0f;
        const float comp = 1.0f / std::tanh (drv * 0.5f) * 0.5f;
        for (int s = 0; s < n; ++s)
        {
            float l = 0, r = 0;
            for (int i = 0; i < NumInst; ++i)
            {
                if (! voices[i].active) continue;
                const float y = voices[i].process() * gains[i];
                l += y * pl[i]; r += y * pr[i];
            }
            if (global.drive > 0.001f) { l = std::tanh (l * drv) * comp; r = std::tanh (r * drv) * comp; }
            l = dcL.tick (l) * global.master;
            r = dcR.tick (r) * global.master;
            L[s] += softLimit (l); R[s] += softLimit (r);
        }
    }

private:
    float sr = 48000;
    DrumVoice voices[NumInst];
    float gains[NumInst] {};
    DCBlock dcL, dcR;
    static float softLimit (float x)
    {
        const float a = std::fabs (x);
        if (a < 0.9f) return x;
        const float y = 0.9f + 0.1f * std::tanh ((a - 0.9f) * 10.0f);
        return x < 0 ? -y : y;
    }
};
} // namespace kit84
