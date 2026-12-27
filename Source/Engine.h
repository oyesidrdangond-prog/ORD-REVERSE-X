// ORD REVERSE X - motor de audio (C++ puro, sin dependencias)
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ord {

struct Audio {
    std::vector<float> l, r;
    size_t size() const { return l.size(); }
    void resize (size_t n) { l.resize (n, 0.0f); r.resize (n, 0.0f); }
};

enum Route { Pre = 0, Post, Both };
enum DelayMode { Stereo = 0, PingPong, Mono, ReverseDelay, MultiTap };
enum DistMode { Tube = 0, Tape, Overdrive, Fuzz, HardClip };

struct Settings {
    // Reverse
    float revAmount = 1.0f, revLength = 1.5f, revSpeed = 1.0f, fadeIn = 0.05f, fadeOut = 0.01f, thresholdDb = -40.0f;
    // Ghost
    bool ghost = false; float ghostDepth = 0.6f, ghostMod = 0.3f;
    // Reverb
    float rvAmount = 0.7f, rvSize = 0.6f, rvDecay = 2.5f, rvPreDelayMs = 10.0f, rvDamp = 0.4f, rvWidth = 1.0f, rvMix = 0.5f;
    int rvRoute = Pre;
    // Delay
    float dlTimeMs = 500.0f, dlFeedback = 0.35f, dlMix = 0.4f, dlWidth = 1.0f, dlAmount = 1.0f, dlFilterHz = 6000.0f;
    int dlMode = Stereo, dlRoute = Post;
    // Distortion
    float drive = 0.35f, tone = 0.5f, distMix = 0.4f; int distMode = Tube;
    // Mezcla (la salida se ajusta en tiempo real en el plugin)
    float wetDry = 1.0f;
};

constexpr float pi = 3.14159265358979f;
inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }

// Primer ataque: primera muestra sobre el umbral, con 2 ms de margen previo.
inline size_t findOnset (const Audio& a, double sr, float thresholdDb)
{
    const float t = dbToGain (thresholdDb);
    for (size_t i = 0; i < a.size(); ++i)
        if (std::max (std::abs (a.l[i]), std::abs (a.r[i])) >= t)
        {
            const size_t margin = (size_t) (0.002 * sr);
            return i > margin ? i - margin : 0;
        }
    return 0;
}

struct Comb {
    std::vector<float> b; size_t p = 0; float fb = 0.8f, damp = 0.3f, lp = 0.0f;
    float tick (float x)
    {
        const float y = b[p];
        lp = y * (1.0f - damp) + lp * damp;
        b[p] = x + lp * fb;
        p = (p + 1) % b.size();
        return y;
    }
};
struct Allpass {
    std::vector<float> b; size_t p = 0;
    float tick (float x)
    {
        const float y = b[p];
        b[p] = x + y * 0.5f;
        p = (p + 1) % b.size();
        return y - x;
    }
};

// Reverb tipo Schroeder/Freeverb con decaimiento en segundos (RT60). Añade su cola.
inline Audio reverb (const Audio& in, double sr, const Settings& s, float mix, float decay, float size)
{
    if (mix <= 0.0f || s.rvAmount <= 0.0f || in.size() == 0) return in;
    static const int combT[8] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
    static const int apT[4] = { 556, 441, 341, 225 };
    const double k = sr / 44100.0, scale = 0.5 + size;
    std::array<std::array<Comb, 8>, 2> combs;
    std::array<std::array<Allpass, 4>, 2> aps;
    for (int c = 0; c < 2; ++c)
    {
        for (int i = 0; i < 8; ++i)
        {
            const size_t len = (size_t) ((combT[i] + c * 23) * k * scale) + 1;
            combs[c][i].b.assign (len, 0.0f);
            combs[c][i].fb = std::min (0.985f, (float) std::pow (10.0, -3.0 * len / (decay * sr)));
            combs[c][i].damp = s.rvDamp * 0.7f;
        }
        for (int i = 0; i < 4; ++i) aps[c][i].b.assign ((size_t) ((apT[i] + c * 23) * k) + 1, 0.0f);
    }
    const size_t pre = (size_t) (s.rvPreDelayMs * 0.001 * sr);
    const size_t n = in.size() + pre + (size_t) (decay * sr);
    Audio out; out.resize (n);
    const float w1 = 0.5f + s.rvWidth * 0.5f, w2 = 0.5f - s.rvWidth * 0.5f;
    for (size_t i = 0; i < n; ++i)
    {
        float x = 0.0f;
        if (i >= pre && i - pre < in.size()) x = (in.l[i - pre] + in.r[i - pre]) * 0.5f * s.rvAmount * 0.06f;
        float wet[2] = { 0.0f, 0.0f };
        for (int c = 0; c < 2; ++c)
        {
            for (auto& cb : combs[c]) wet[c] += cb.tick (x);
            for (auto& ap : aps[c]) wet[c] = ap.tick (wet[c]);
        }
        const float dl = i < in.size() ? in.l[i] : 0.0f, dr = i < in.size() ? in.r[i] : 0.0f;
        out.l[i] = dl * (1.0f - mix) + (wet[0] * w1 + wet[1] * w2) * mix;
        out.r[i] = dr * (1.0f - mix) + (wet[1] * w1 + wet[0] * w2) * mix;
    }
    return out;
}

inline Audio delayFx (const Audio& in, double sr, const Settings& s)
{
    if (s.dlMix <= 0.0f || s.dlAmount <= 0.0f || in.size() == 0) return in;
    const size_t d = std::max<size_t> (1, (size_t) (s.dlTimeMs * 0.001 * sr));
    const float fb = std::min (0.95f, s.dlFeedback);
    int repeats = fb > 0.001f ? (int) std::ceil (std::log (0.001f) / std::log (fb)) : 1;
    repeats = std::max (repeats, s.dlMode == MultiTap ? 2 : 1);
    const size_t n = in.size() + std::min<size_t> (d * (size_t) repeats, (size_t) (12.0 * sr));
    Audio wet; wet.resize (n);
    const float a = 1.0f - std::exp (-2.0f * pi * std::min (s.dlFilterHz, (float) sr * 0.45f) / (float) sr);
    std::vector<float> bl (d, 0.0f), br (d, 0.0f), inL (d, 0.0f), inR (d, 0.0f);
    float lpL = 0.0f, lpR = 0.0f;
    size_t p = 0;
    for (size_t i = 0; i < n; ++i)
    {
        const float xl = i < in.size() ? in.l[i] * s.dlAmount : 0.0f;
        const float xr = i < in.size() ? in.r[i] * s.dlAmount : 0.0f;
        float yl = bl[p], yr = br[p];
        if (s.dlMode == ReverseDelay)
        {
            // cada bloque de longitud d se repite al reves, con fundidos cortos
            const float edge = std::min (1.0f, (float) std::min (p, d - 1 - p) / (float) (0.005 * sr + 1.0));
            yl = bl[d - 1 - p] * edge; yr = br[d - 1 - p] * edge;
        }
        lpL += a * (yl - lpL); lpR += a * (yr - lpR);
        wet.l[i] = lpL; wet.r[i] = lpR;
        float wl, wr;
        if (s.dlMode == PingPong)          { wl = (xl + xr) * 0.5f + lpR * fb; wr = lpL * fb; }
        else if (s.dlMode == Mono)         { wl = wr = (xl + xr) * 0.5f + (lpL + lpR) * 0.5f * fb; }
        else if (s.dlMode == ReverseDelay)
        {
            // se escribe aparte para no pisar el bloque que se esta leyendo al reves
            inL[p] = xl + lpL * fb; inR[p] = xr + lpR * fb;
            if (p == d - 1) { bl = inL; br = inR; }
            p = (p + 1) % d;
            continue;
        }
        else                               { wl = xl + lpL * fb; wr = xr + lpR * fb; }
        bl[p] = wl; br[p] = wr;
        p = (p + 1) % d;
    }
    if (s.dlMode == MultiTap)
        for (size_t i = n; i-- > 0;)
        {
            float l = wet.l[i], r = wet.r[i];
            if (i >= d / 4)     l += wet.l[i - d / 4] * 0.6f;
            if (i >= d / 2)     r += wet.r[i - d / 2] * 0.5f;
            if (i >= 3 * d / 4) l += wet.l[i - 3 * d / 4] * 0.35f;
            wet.l[i] = l; wet.r[i] = r;
        }
    Audio out; out.resize (n);
    for (size_t i = 0; i < n; ++i)
    {
        const float mid = (wet.l[i] + wet.r[i]) * 0.5f, side = (wet.l[i] - wet.r[i]) * 0.5f * s.dlWidth;
        out.l[i] = (i < in.size() ? in.l[i] * (1.0f - s.dlMix * 0.5f) : 0.0f) + (mid + side) * s.dlMix;
        out.r[i] = (i < in.size() ? in.r[i] * (1.0f - s.dlMix * 0.5f) : 0.0f) + (mid - side) * s.dlMix;
    }
    return out;
}

inline float shape (float x, float g, int mode)
{
    const float v = x * g;
    switch (mode)
    {
        case Tube:      return (std::tanh (v + 0.2f) - std::tanh (0.2f)) / std::tanh (g);
        case Tape:      return v / std::sqrt (1.0f + v * v) * std::sqrt (1.0f + g * g) / g;
        case Overdrive: return std::atan (v) / std::atan (g);
        case Fuzz:      return (v >= 0 ? 1.0f - std::exp (-v) : -0.7f * (1.0f - std::exp (v * 1.6f))) * 0.8f;
        default:        return std::clamp (v, -1.0f, 1.0f) / std::min (g, 2.0f);
    }
}

inline void distort (Audio& a, double sr, const Settings& s)
{
    if (s.distMix <= 0.0f || s.drive <= 0.0f) return;
    const float g = 1.0f + s.drive * 24.0f;
    const float cutoff = std::min (800.0f * std::pow (22.0f, s.tone), (float) sr * 0.45f);
    const float k = 1.0f - std::exp (-2.0f * pi * cutoff / (float) sr);
    for (auto* ch : { &a.l, &a.r })
    {
        float lp = 0.0f, dcx = 0.0f, dcy = 0.0f;
        for (auto& x : *ch)
        {
            const float y = shape (x, g, s.distMode) * 0.7f;
            lp += k * (y - lp);
            dcy = lp - dcx + 0.999f * dcy; dcx = lp;
            x = x * (1.0f - s.distMix) + dcy * s.distMix;
        }
    }
}

inline Audio resample (const Audio& in, double ratio) // ratio = velocidad de lectura
{
    if (std::abs (ratio - 1.0) < 1.0e-6 || in.size() < 2) return in;
    Audio out; out.resize ((size_t) ((in.size() - 1) / ratio) + 1);
    for (size_t i = 0; i < out.size(); ++i)
    {
        const double pos = std::min ((double) (in.size() - 1), i * ratio);
        const size_t j = std::min ((size_t) pos, in.size() - 2);
        const float f = (float) (pos - (double) j);
        out.l[i] = in.l[j] + (in.l[j + 1] - in.l[j]) * f;
        out.r[i] = in.r[j] + (in.r[j + 1] - in.r[j]) * f;
    }
    return out;
}

struct Result { Audio audio; size_t onset = 0, fragment = 0, swell = 0; };

inline Result render (const Audio& src, double sr, const Settings& s)
{
    Result res;
    if (src.size() == 0) return res;
    res.onset = findOnset (src, sr, s.thresholdDb);
    res.fragment = std::min (src.size() - res.onset, (size_t) (s.revLength * sr));
    Audio x; x.resize (res.fragment);
    for (size_t i = 0; i < res.fragment; ++i) { x.l[i] = src.l[res.onset + i]; x.r[i] = src.r[res.onset + i]; }
    // fundido corto al final del fragmento para evitar chasquidos
    const size_t edge = std::min<size_t> (res.fragment, (size_t) (0.01 * sr));
    for (size_t i = 0; i < edge; ++i) { const size_t j = res.fragment - 1 - i; const float g = (float) i / (float) edge; x.l[j] *= g; x.r[j] *= g; }

    const bool ghost = s.ghost;
    const float decay = ghost ? s.rvDecay + 3.0f * s.ghostDepth : s.rvDecay;
    const float size = ghost ? std::min (1.0f, s.rvSize + 0.35f * s.ghostDepth) : s.rvSize;

    if (s.rvRoute != Post) x = reverb (x, sr, s, s.rvMix, decay, size);
    else if (ghost)        x = reverb (x, sr, s, 0.6f * s.ghostDepth, decay, size); // Ghost siempre crea cola antes de invertir
    if (s.dlRoute != Post) x = delayFx (x, sr, s);

    // Reverse: Amount mezcla la version normal con la invertida
    const size_t n = x.size();
    Audio y; y.resize (n);
    for (size_t i = 0; i < n; ++i)
    {
        y.l[i] = x.l[n - 1 - i] * s.revAmount + x.l[i] * (1.0f - s.revAmount);
        y.r[i] = x.r[n - 1 - i] * s.revAmount + x.r[i] * (1.0f - s.revAmount);
    }
    y = resample (y, s.revSpeed);

    if (ghost && s.ghostMod > 0.0f) // modulacion sutil: retardo variable, opuesto en L y R
    {
        const Audio dry = y;
        const float base = 0.012f * (float) sr, dev = 0.006f * (float) sr * s.ghostMod;
        for (int c = 0; c < 2; ++c)
        {
            const auto& in = c == 0 ? dry.l : dry.r; auto& out = c == 0 ? y.l : y.r;
            for (size_t i = 0; i < out.size(); ++i)
            {
                const float pos = (float) i - base - dev * std::sin (2.0f * pi * 0.6f * (float) i / (float) sr + c * pi * 0.5f);
                if (pos < 0) continue;
                const size_t j = (size_t) pos; const float f = pos - (float) j;
                const float v = in[j] + (in[std::min (j + 1, in.size() - 1)] - in[j]) * f;
                out[i] = in[i] * 0.7f + v * 0.5f;
            }
        }
    }
    res.swell = y.size(); // aqui cae el ataque original

    if (s.rvRoute != Pre) y = reverb (y, sr, s, s.rvMix * (ghost ? 0.8f : 1.0f), decay, size);
    if (s.dlRoute != Pre) y = delayFx (y, sr, s);
    distort (y, sr, s);

    // Fades sobre la entrada invertida (antes de anadir el original)
    const size_t fi = std::min (res.swell, (size_t) (s.fadeIn * res.swell));
    for (size_t i = 0; i < fi; ++i) { float g = (float) i / (float) fi; g *= g; y.l[i] *= g; y.r[i] *= g; }
    const size_t fo = std::min (y.size(), (size_t) (s.fadeOut * y.size()) + (size_t) (0.003 * sr));
    for (size_t i = 0; i < fo && i < y.size(); ++i) { const size_t j = y.size() - 1 - i; const float g = (float) i / (float) fo; y.l[j] *= g; y.r[j] *= g; }

    // Wet/Dry: el original entra justo donde termina la subida
    const float wet = std::min (1.0f, 2.0f * s.wetDry), dryGain = std::min (1.0f, 2.0f * (1.0f - s.wetDry));
    for (auto* ch : { &y.l, &y.r }) for (auto& v : *ch) v *= wet;
    if (dryGain > 0.0f)
    {
        const size_t len = src.size() - res.onset;
        if (y.size() < res.swell + len) y.resize (res.swell + len);
        for (size_t i = 0; i < len; ++i)
        {
            y.l[res.swell + i] += src.l[res.onset + i] * dryGain;
            y.r[res.swell + i] += src.r[res.onset + i] * dryGain;
        }
    }
    float peak = 0.0f;
    for (size_t i = 0; i < y.size(); ++i) peak = std::max ({ peak, std::abs (y.l[i]), std::abs (y.r[i]) });
    if (peak > 0.98f) for (auto* ch : { &y.l, &y.r }) for (auto& v : *ch) v *= 0.98f / peak;
    res.audio = std::move (y);
    return res;
}
} // namespace ord
