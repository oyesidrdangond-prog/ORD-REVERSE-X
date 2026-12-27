#include "../Source/Engine.h"
#include <cstdio>
#include <cstdlib>
using namespace ord;
static int fails = 0;
static void check (bool ok, const char* name) { std::printf ("%s %s\n", ok ? "OK  " : "FALLA", name); if (! ok) ++fails; }
static float rms (const Audio& a, size_t from, size_t to) { double e = 0; for (size_t i = from; i < to; ++i) e += a.l[i] * a.l[i]; return (float) std::sqrt (e / (double) (to - from)); }

int main()
{
    const double sr = 48000;
    Audio src; src.resize (96000);
    for (size_t i = 24000; i < 72000; ++i) { const double t = (i - 24000) / sr; src.l[i] = src.r[i] = (float) (0.8 * std::exp (-t * 6) * std::sin (2 * pi * 220 * t)); }

    const size_t on = findOnset (src, sr, -40);
    check (on >= 23800 && on <= 24100, "detecta el ataque");

    Settings dry; dry.rvMix = 0; dry.dlMix = 0; dry.distMix = 0; dry.fadeIn = 0; dry.fadeOut = 0; dry.revLength = 1.0f;
    auto a = render (src, sr, dry);
    check (a.audio.size() == 48000, "longitud del reverse");
    check (rms (a.audio, 36000, 47000) > 4 * rms (a.audio, 0, 12000), "el reverse crece hacia el ataque");

    Settings pre = dry; pre.rvMix = 1; auto b = render (src, sr, pre);
    check (b.audio.size() > 150000, "reverb antes del reverse alarga la entrada");
    check (rms (b.audio, b.swell - 24000, b.swell - 1000) > 3 * rms (b.audio, 2000, 26000), "la cola crece");

    Settings sp = dry; sp.revSpeed = 2; check (std::abs ((long) render (src, sr, sp).audio.size() - 24000) < 4, "velocidad x2");
    Settings wd = dry; wd.wetDry = 0.5f; auto w = render (src, sr, wd);
    check (std::abs (w.audio.l[w.swell + 100] - src.l[on + 100]) < 1e-5f, "el original entra al final de la subida");

    Settings def; size_t combos = 0; bool finite = true;
    for (int g = 0; g < 2; ++g) for (int rr = 0; rr < 3; ++rr) for (int dr = 0; dr < 3; ++dr)
      for (int dm = 0; dm < 5; ++dm) for (int ds = 0; ds < 5; ++ds)
      {
          Settings s = def; s.ghost = g != 0; s.rvRoute = rr; s.dlRoute = dr; s.dlMode = dm; s.distMode = ds;
          s.revLength = 0.3f; s.dlTimeMs = 120; s.rvDecay = 0.6f; s.dlFeedback = 0.95f; s.drive = 1;
          auto r = render (src, sr, s); ++combos;
          if (r.audio.size() == 0) finite = false;
          for (size_t i = 0; i < r.audio.size(); ++i) if (! std::isfinite (r.audio.l[i]) || std::abs (r.audio.l[i]) > 1.0f) { finite = false; break; }
      }
    std::printf ("%zu combinaciones\n", combos);
    check (finite, "sin NaN ni saturacion en ninguna combinacion");
    Audio silent; silent.resize (100); check (render (silent, sr, def).audio.size() > 0, "silencio no rompe");
    check (render (Audio{}, sr, def).audio.size() == 0, "vacio no rompe");
    return fails == 0 ? 0 : 1;
}
