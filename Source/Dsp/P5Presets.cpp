#include "P5Params.h"
#include <array>

namespace p5
{
namespace
{
    // Small helpers to keep the 40 patches readable.
    inline void sawB (Params& p, float mix, float semi, float cents, bool pulse = false, float pw = 0.5f)
    {
        p.mixB = mix; p.oscBSaw = ! pulse; p.oscBTri = false; p.oscBPulse = pulse;
        p.oscBFreq = semi; p.oscBFine = cents; p.oscBPw = pw;
    }
    inline void brassEnv (Params& p, float cut, float res, float env)
    {
        p.cutoff = cut; p.resonance = res; p.filterEnv = env;
        p.fA = 0.04f; p.fD = 0.45f; p.fS = 0.28f; p.fR = 0.35f;
        p.aA = 0.045f; p.aD = 0.42f; p.aS = 0.88f; p.aR = 0.32f;
    }
}

const Patch* factoryPatches()
{
    static const std::array<Patch, kNumPatches> patches = {{
    // ------------------------- Bank 1 : Classic polys -------------------------
    { "PROPHET BRASS", []
      { Params p; p.mixA = 0.80f; sawB (p, 0.72f, -0.06f, 6.0f, true, 0.46f);
        p.oscASaw = true; p.cutoff = 0.44f; p.resonance = 0.16f; p.filterEnv = 0.42f;
        p.fA = 0.04f; p.fD = 0.45f; p.fS = 0.28f; p.fR = 0.35f;
        p.aA = 0.045f; p.aD = 0.42f; p.aS = 0.88f; p.aR = 0.32f; return p; }() },
    { "POLY STRINGS", []
      { Params p; p.mixA = 0.70f; sawB (p, 0.65f, 0.0f, -8.0f, true, 0.4f);
        p.cutoff = 0.52f; p.resonance = 0.10f; p.filterEnv = 0.30f;
        p.fA = 0.18f; p.fD = 0.60f; p.fS = 0.35f; p.fR = 0.45f;
        p.aA = 0.22f; p.aD = 0.60f; p.aS = 0.90f; p.aR = 0.45f;
        p.wheelLfo = 0.25f; p.wheelFreqA = true; p.wheelFreqB = true; return p; }() },
    { "GLASS PAD", []
      { Params p; p.mixA = 0.62f; p.oscASaw = false; p.oscAPulse = true; p.oscAPw = 0.35f;
        sawB (p, 0.55f, 0.03f, 9.0f);
        p.cutoff = 0.60f; p.resonance = 0.22f; p.filterEnv = 0.22f;
        p.fA = 0.35f; p.fD = 0.70f; p.fS = 0.45f; p.fR = 0.50f;
        p.aA = 0.35f; p.aD = 0.70f; p.aS = 0.90f; p.aR = 0.60f;
        p.wheelLfo = 0.35f; p.wheelPwA = true; p.wheelFilter = true; return p; }() },
    { "SYNC SWEEP", []
      { Params p; p.mixA = 0.75f; sawB (p, 0.25f, -7.0f, 0.0f);
        p.oscASync = true; p.polyFreqA = true; p.polyOscB = 0.25f;
        p.polyFilter = true; p.polyFilterEnv = 0.15f;
        p.cutoff = 0.36f; p.resonance = 0.28f; p.filterEnv = 0.46f;
        p.fA = 0.06f; p.fD = 0.50f; p.fS = 0.20f; p.fR = 0.30f;
        p.aA = 0.03f; p.aD = 0.40f; p.aS = 0.85f; p.aR = 0.30f; p.glide = 0.08f; return p; }() },
    { "FAT UNISON", []
      { Params p; p.unison = true; p.mixA = 0.85f; sawB (p, 0.75f, 0.0f, -7.0f);
        brassEnv (p, 0.50f, 0.18f, 0.35f); p.aA = 0.03f; p.glide = 0.10f; return p; }() },
    { "WARM PAD", []
      { Params p; p.mixA = 0.70f; sawB (p, 0.60f, 0.0f, 5.0f);
        p.cutoff = 0.47f; p.resonance = 0.12f; p.filterEnv = 0.22f;
        p.fA = 0.40f; p.fD = 0.80f; p.fS = 0.50f; p.fR = 0.60f;
        p.aA = 0.45f; p.aD = 0.80f; p.aS = 0.92f; p.aR = 0.70f;
        p.wheelLfo = 0.30f; p.wheelFreqA = true; p.wheelFreqB = true; p.wheelFilter = true; return p; }() },
    { "CHOIR PAD", []
      { Params p; p.mixA = 0.65f; p.oscASaw = false; p.oscAPulse = true; p.oscAPw = 0.45f;
        sawB (p, 0.55f, 0.0f, -5.0f); p.oscBTri = true;
        p.cutoff = 0.55f; p.resonance = 0.18f; p.filterEnv = 0.18f;
        p.fA = 0.45f; p.fD = 0.80f; p.fS = 0.55f; p.fR = 0.65f;
        p.aA = 0.40f; p.aD = 0.80f; p.aS = 0.94f; p.aR = 0.70f;
        p.wheelLfo = 0.35f; p.wheelFilter = true; p.wheelPwA = true; return p; }() },
    { "SOFT KEYS", []
      { Params p; p.mixA = 0.70f; p.oscASaw = false; p.oscAPulse = true; p.oscAPw = 0.35f;
        sawB (p, 0.55f, 0.0f, 3.0f);
        p.cutoff = 0.52f; p.resonance = 0.10f; p.filterEnv = 0.32f;
        p.fA = 0.01f; p.fD = 0.50f; p.fS = 0.15f; p.fR = 0.30f;
        p.aA = 0.008f; p.aD = 0.55f; p.aS = 0.25f; p.aR = 0.30f; return p; }() },

    // ------------------------- Bank 2 : Basses / keys -------------------------
    { "PROPHET BASS", []
      { Params p; p.mixA = 0.85f; sawB (p, 0.70f, -12.0f, 2.0f, true, 0.45f);
        p.cutoff = 0.33f; p.resonance = 0.30f; p.filterEnv = 0.48f;
        p.fA = 0.005f; p.fD = 0.28f; p.fS = 0.08f; p.fR = 0.15f;
        p.aA = 0.004f; p.aD = 0.35f; p.aS = 0.55f; p.aR = 0.15f; return p; }() },
    { "FILTER BASS", []
      { Params p; p.mixA = 0.90f; sawB (p, 0.60f, -12.0f, 0.0f, true, 0.35f);
        p.cutoff = 0.28f; p.resonance = 0.46f; p.filterEnv = 0.58f;
        p.fA = 0.003f; p.fD = 0.22f; p.fS = 0.04f; p.fR = 0.12f;
        p.aA = 0.003f; p.aD = 0.30f; p.aS = 0.45f; p.aR = 0.12f; return p; }() },
    { "RUBBER BASS", []
      { Params p; p.mixA = 0.80f; sawB (p, 0.65f, -12.0f, -4.0f, true, 0.5f);
        p.cutoff = 0.30f; p.resonance = 0.38f; p.filterEnv = 0.50f;
        p.fA = 0.006f; p.fD = 0.32f; p.fS = 0.10f; p.fR = 0.18f;
        p.aA = 0.005f; p.aD = 0.38f; p.aS = 0.60f; p.aR = 0.18f; p.glide = 0.02f; return p; }() },
    { "FIFTH BRASS", []
      { Params p; p.mixA = 0.80f; sawB (p, 0.65f, 7.0f, 5.0f, true, 0.46f);
        brassEnv (p, 0.46f, 0.16f, 0.40f); return p; }() },
    { "OCTAVE BRASS", []
      { Params p; p.mixA = 0.80f; sawB (p, 0.65f, -12.0f, 4.0f, true, 0.45f);
        brassEnv (p, 0.43f, 0.15f, 0.45f); return p; }() },
    { "HARPSICHORD", []
      { Params p; p.mixA = 0.70f; p.oscAPulse = true; p.oscAPw = 0.30f;
        sawB (p, 0.60f, 0.0f, 3.0f, true, 0.30f); p.oscBSaw = false;
        p.cutoff = 0.62f; p.resonance = 0.15f; p.filterEnv = 0.35f;
        p.fA = 0.001f; p.fD = 0.30f; p.fS = 0.0f; p.fR = 0.15f;
        p.aA = 0.001f; p.aD = 0.55f; p.aS = 0.0f; p.aR = 0.18f; return p; }() },
    { "CLAV", []
      { Params p; p.mixA = 0.80f; p.oscASaw = false; p.oscAPulse = true; p.oscAPw = 0.22f;
        sawB (p, 0.60f, 0.04f, 2.0f, true, 0.22f); p.oscBSaw = false;
        p.cutoff = 0.58f; p.resonance = 0.28f; p.filterEnv = 0.42f;
        p.fA = 0.001f; p.fD = 0.22f; p.fS = 0.08f; p.fR = 0.12f;
        p.aA = 0.001f; p.aD = 0.40f; p.aS = 0.25f; p.aR = 0.12f; return p; }() },
    { "ORGAN", []
      { Params p; p.mixA = 0.65f; p.oscASaw = false; p.oscAPulse = true; p.oscAPw = 0.5f;
        sawB (p, 0.55f, -12.0f, 0.0f, true, 0.5f); p.oscBSaw = false;
        p.cutoff = 0.72f; p.resonance = 0.05f; p.filterEnv = 0.05f;
        p.fA = 0.005f; p.fD = 0.10f; p.fS = 1.0f; p.fR = 0.10f;
        p.ampRelease = false; p.aA = 0.004f; p.aD = 0.10f; p.aS = 1.0f; p.aR = 0.10f; return p; }() },

    // ------------------------- Bank 3 : Leads / pads -------------------------
    { "SYNC LEAD", []
      { Params p; p.unison = true; p.mixA = 0.85f; sawB (p, 0.30f, -7.0f, 3.0f);
        p.oscASync = true; p.polyFreqA = true; p.polyOscB = 0.18f;
        p.polyFilter = true; p.polyFilterEnv = 0.12f;
        p.cutoff = 0.55f; p.resonance = 0.24f; p.filterEnv = 0.45f;
        p.fA = 0.01f; p.fD = 0.42f; p.fS = 0.35f; p.fR = 0.30f;
        p.aA = 0.006f; p.aD = 0.35f; p.aS = 0.90f; p.aR = 0.25f; p.glide = 0.07f; return p; }() },
    { "SOLO LEAD", []
      { Params p; p.unison = true; p.mixA = 0.85f; sawB (p, 0.60f, 0.0f, 7.0f);
        p.cutoff = 0.58f; p.resonance = 0.25f; p.filterEnv = 0.40f;
        p.fA = 0.01f; p.fD = 0.45f; p.fS = 0.40f; p.fR = 0.30f;
        p.aA = 0.01f; p.aD = 0.40f; p.aS = 0.90f; p.aR = 0.28f; p.glide = 0.05f;
        p.wheelLfo = 0.45f; p.wheelFreqA = true; p.wheelFreqB = true; return p; }() },
    { "PORTA LEAD", []
      { Params p; p.unison = true; p.mixA = 0.80f; p.oscASaw = false; p.oscAPulse = true; p.oscAPw = 0.4f;
        sawB (p, 0.65f, -12.0f, 2.0f);
        p.cutoff = 0.52f; p.resonance = 0.20f; p.filterEnv = 0.42f;
        p.fA = 0.015f; p.fD = 0.40f; p.fS = 0.35f; p.fR = 0.35f;
        p.aA = 0.015f; p.aD = 0.40f; p.aS = 0.90f; p.aR = 0.30f; p.glide = 0.22f; return p; }() },
    { "BLADE PAD", []
      { Params p; p.mixA = 0.70f; sawB (p, 0.70f, 0.04f, -9.0f);
        p.cutoff = 0.46f; p.resonance = 0.15f; p.filterEnv = 0.28f;
        p.fA = 0.28f; p.fD = 0.80f; p.fS = 0.50f; p.fR = 0.65f;
        p.aA = 0.30f; p.aD = 0.85f; p.aS = 0.90f; p.aR = 0.70f;
        p.wheelLfo = 0.40f; p.wheelFilter = true; p.wheelFreqA = true; p.wheelFreqB = true; return p; }() },
    { "ANALOG DREAMS", []
      { Params p; p.mixA = 0.72f; sawB (p, 0.66f, 0.0f, 6.0f, true, 0.4f);
        p.cutoff = 0.50f; p.resonance = 0.20f; p.filterEnv = 0.30f;
        p.fA = 0.20f; p.fD = 0.70f; p.fS = 0.45f; p.fR = 0.55f;
        p.aA = 0.18f; p.aD = 0.70f; p.aS = 0.92f; p.aR = 0.60f;
        p.wheelLfo = 0.50f; p.wheelFilter = true; p.wheelPwA = true; return p; }() },
    { "PULSE PAD", []
      { Params p; p.mixA = 0.75f; p.oscASaw = false; p.oscAPulse = true; p.oscAPw = 0.32f;
        sawB (p, 0.60f, 0.0f, -6.0f, true, 0.62f); p.oscBSaw = false;
        p.cutoff = 0.54f; p.resonance = 0.22f; p.filterEnv = 0.20f;
        p.fA = 0.40f; p.fD = 0.80f; p.fS = 0.50f; p.fR = 0.60f;
        p.aA = 0.42f; p.aD = 0.80f; p.aS = 0.93f; p.aR = 0.70f;
        p.wheelLfo = 0.40f; p.wheelPwA = true; p.wheelFilter = true; return p; }() },
    { "SCAPE PAD", []
      { Params p; p.mixA = 0.65f; sawB (p, 0.60f, 0.0f, 10.0f);
        p.cutoff = 0.46f; p.resonance = 0.34f; p.filterEnv = 0.26f;
        p.fA = 0.38f; p.fD = 0.90f; p.fS = 0.55f; p.fR = 0.70f;
        p.aA = 0.40f; p.aD = 0.90f; p.aS = 0.92f; p.aR = 0.80f;
        p.wheelLfo = 0.45f; p.wheelFreqB = true; p.wheelFilter = true; return p; }() },
    { "NOISE SWEEP", []
      { Params p; p.mixNoise = 0.55f; p.mixA = 0.45f; sawB (p, 0.35f, 0.0f, 0.0f, true, 0.5f);
        p.cutoff = 0.38f; p.resonance = 0.42f; p.filterEnv = 0.55f;
        p.fA = 0.55f; p.fD = 0.70f; p.fS = 0.30f; p.fR = 0.50f;
        p.aA = 0.35f; p.aD = 0.60f; p.aS = 0.80f; p.aR = 0.60f;
        p.wheelLfo = 0.50f; p.wheelFilter = true; return p; }() },

    // ------------------------- Bank 4 : Percussive / FX -------------------------
    { "BELLS", []
      { Params p; p.mixA = 0.65f; p.oscASaw = false; p.oscAPulse = true; p.oscAPw = 0.25f;
        sawB (p, 0.55f, 12.0f, 4.0f);
        p.polyFreqA = true; p.polyOscB = 0.12f;
        p.cutoff = 0.62f; p.resonance = 0.32f; p.filterEnv = 0.50f;
        p.fA = 0.002f; p.fD = 0.65f; p.fS = 0.0f; p.fR = 0.60f;
        p.aA = 0.002f; p.aD = 0.90f; p.aS = 0.0f; p.aR = 0.70f; return p; }() },
    { "GLASS BELL", []
      { Params p; p.mixA = 0.60f; p.oscASaw = false; p.oscAPulse = true; p.oscAPw = 0.28f;
        sawB (p, 0.50f, 19.0f, 5.0f);
        p.polyFreqA = true; p.polyOscB = 0.08f;
        p.cutoff = 0.60f; p.resonance = 0.30f; p.filterEnv = 0.40f;
        p.fA = 0.002f; p.fD = 0.80f; p.fS = 0.0f; p.fR = 0.60f;
        p.aA = 0.002f; p.aD = 0.95f; p.aS = 0.0f; p.aR = 0.80f; return p; }() },
    { "WOOD BLOCK", []
      { Params p; p.mixA = 0.80f; p.oscASaw = false; p.oscAPulse = true; p.oscAPw = 0.18f;
        sawB (p, 0.50f, 12.0f, 0.0f);
        p.cutoff = 0.58f; p.resonance = 0.42f; p.filterEnv = 0.55f;
        p.fA = 0.001f; p.fD = 0.09f; p.fS = 0.0f; p.fR = 0.06f;
        p.aA = 0.001f; p.aD = 0.16f; p.aS = 0.0f; p.aR = 0.09f; return p; }() },
    { "LASER", []
      { Params p; p.unison = true; p.mixA = 0.85f; sawB (p, 0.40f, 12.0f, 0.0f);
        p.polyFreqA = true; p.polyOscB = 0.45f;
        p.polyFilter = true; p.polyFilterEnv = 0.20f;
        p.cutoff = 0.50f; p.resonance = 0.25f; p.filterEnv = 0.35f;
        p.fA = 0.001f; p.fD = 0.35f; p.fS = 0.10f; p.fR = 0.25f;
        p.aA = 0.002f; p.aD = 0.45f; p.aS = 0.30f; p.aR = 0.25f; p.glide = 0.14f; return p; }() },
    { "VIBRATO FLUTE", []
      { Params p; p.mixA = 0.75f; p.oscASaw = false; p.oscAPulse = true; p.oscAPw = 0.48f;
        sawB (p, 0.35f, 0.0f, 0.0f); p.oscBSaw = false; p.oscBTri = true;
        p.mixNoise = 0.04f;
        p.cutoff = 0.56f; p.resonance = 0.08f; p.filterEnv = 0.12f;
        p.fA = 0.08f; p.fD = 0.50f; p.fS = 0.60f; p.fR = 0.35f;
        p.aA = 0.07f; p.aD = 0.40f; p.aS = 0.92f; p.aR = 0.30f;
        p.wheelLfo = 0.50f; p.wheelFreqA = true; p.wheelFreqB = true; return p; }() },
    { "WOBBLE PAD", []
      { Params p; p.mixA = 0.70f; sawB (p, 0.65f, 0.0f, -8.0f);
        p.cutoff = 0.40f; p.resonance = 0.38f; p.filterEnv = 0.20f;
        p.fA = 0.30f; p.fD = 0.80f; p.fS = 0.50f; p.fR = 0.60f;
        p.aA = 0.32f; p.aD = 0.80f; p.aS = 0.92f; p.aR = 0.70f;
        p.wheelLfo = 0.60f; p.wheelFilter = true; return p; }() },
    { "NOISE PERC", []
      { Params p; p.mixNoise = 0.85f; p.mixA = 0.35f; p.oscASaw = false; p.oscAPulse = true; p.oscAPw = 0.3f;
        sawB (p, 0.20f, 0.0f, 0.0f);
        p.cutoff = 0.48f; p.resonance = 0.50f; p.filterEnv = 0.50f;
        p.fA = 0.001f; p.fD = 0.18f; p.fS = 0.0f; p.fR = 0.10f;
        p.aA = 0.001f; p.aD = 0.25f; p.aS = 0.0f; p.aR = 0.15f; return p; }() },
    { "FILTER SWEEP", []
      { Params p; p.mixA = 0.80f; sawB (p, 0.65f, 0.0f, 7.0f);
        p.cutoff = 0.25f; p.resonance = 0.35f; p.filterEnv = 0.70f;
        p.fA = 0.45f; p.fD = 1.0f; p.fS = 0.10f; p.fR = 0.60f;
        p.aA = 0.01f; p.aD = 0.70f; p.aS = 0.85f; p.aR = 0.50f; return p; }() },

    // ------------------------- Bank 5 : Unison / stacks / pads -------------------------
    { "UNISON BRASS", []
      { Params p; p.unison = true; p.mixA = 0.85f; sawB (p, 0.75f, 0.0f, -6.0f, true, 0.46f);
        brassEnv (p, 0.45f, 0.16f, 0.44f); p.aA = 0.04f; p.glide = 0.02f; return p; }() },
    { "UNISON BASS", []
      { Params p; p.unison = true; p.mixA = 0.88f; sawB (p, 0.72f, -12.0f, 3.0f, true, 0.45f);
        p.cutoff = 0.30f; p.resonance = 0.32f; p.filterEnv = 0.52f;
        p.fA = 0.004f; p.fD = 0.28f; p.fS = 0.10f; p.fR = 0.15f;
        p.aA = 0.003f; p.aD = 0.34f; p.aS = 0.60f; p.aR = 0.15f; return p; }() },
    { "STACK LEAD", []
      { Params p; p.unison = true; p.mixA = 0.80f; sawB (p, 0.80f, 0.0f, 8.0f, true, 0.4f);
        p.cutoff = 0.55f; p.resonance = 0.22f; p.filterEnv = 0.40f;
        p.fA = 0.01f; p.fD = 0.42f; p.fS = 0.35f; p.fR = 0.30f;
        p.aA = 0.008f; p.aD = 0.40f; p.aS = 0.90f; p.aR = 0.28f; p.glide = 0.08f; return p; }() },
    { "PULSE POLY", []
      { Params p; p.mixA = 0.70f; p.oscASaw = false; p.oscAPulse = true; p.oscAPw = 0.35f;
        sawB (p, 0.65f, -12.0f, 4.0f, true, 0.30f); p.oscBSaw = false;
        p.cutoff = 0.52f; p.resonance = 0.18f; p.filterEnv = 0.34f;
        p.fA = 0.015f; p.fD = 0.45f; p.fS = 0.28f; p.fR = 0.30f;
        p.aA = 0.012f; p.aD = 0.45f; p.aS = 0.85f; p.aR = 0.30f; return p; }() },
    { "FIFTH PAD", []
      { Params p; p.mixA = 0.70f; sawB (p, 0.62f, 7.0f, -5.0f);
        p.cutoff = 0.50f; p.resonance = 0.16f; p.filterEnv = 0.25f;
        p.fA = 0.30f; p.fD = 0.80f; p.fS = 0.50f; p.fR = 0.60f;
        p.aA = 0.32f; p.aD = 0.80f; p.aS = 0.92f; p.aR = 0.65f;
        p.wheelLfo = 0.35f; p.wheelFilter = true; return p; }() },
    { "DETUNE STACK", []
      { Params p; p.mixA = 0.80f; sawB (p, 0.75f, 0.0f, -11.0f);
        p.cutoff = 0.51f; p.resonance = 0.20f; p.filterEnv = 0.30f;
        p.fA = 0.06f; p.fD = 0.50f; p.fS = 0.35f; p.fR = 0.40f;
        p.aA = 0.05f; p.aD = 0.50f; p.aS = 0.88f; p.aR = 0.40f;
        p.wheelLfo = 0.35f; p.wheelFreqA = true; p.wheelFreqB = true; return p; }() },
    { "DREAM PAD", []
      { Params p; p.mixA = 0.68f; sawB (p, 0.62f, 0.0f, 9.0f, true, 0.5f); p.oscBSaw = false;
        p.cutoff = 0.49f; p.resonance = 0.24f; p.filterEnv = 0.24f;
        p.fA = 0.35f; p.fD = 0.90f; p.fS = 0.50f; p.fR = 0.65f;
        p.aA = 0.38f; p.aD = 0.90f; p.aS = 0.93f; p.aR = 0.75f;
        p.wheelLfo = 0.40f; p.wheelFilter = true; p.wheelPwB = true; return p; }() },
    { "INIT PROPHET", []
      { Params p; p.mixA = 0.80f; p.mixB = 0.0f;
        p.cutoff = 0.62f; p.resonance = 0.08f; p.filterEnv = 0.15f;
        p.fA = 0.01f; p.fD = 0.40f; p.fS = 0.30f; p.fR = 0.30f;
        p.aA = 0.01f; p.aD = 0.40f; p.aS = 0.85f; p.aR = 0.30f; return p; }() },
    }};
    return patches.data();
}

int numFactoryPatches() { return kNumPatches; }
}