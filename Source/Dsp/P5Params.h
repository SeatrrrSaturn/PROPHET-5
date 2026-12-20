#pragma once
#include <cmath>
// Prophet-5 parameter model — controls follow the Rev 3 front panel:
// Poly-Mod, LFO, Wheel-Mod, Oscillator A/B, Mixer, Filter + Filter Env,
// Amplifier Env, Glide/Unison, Programmer (5 banks x 8 programs = 40).

namespace p5
{
    enum LfoShape { LFO_SAW = 0, LFO_TRI = 1, LFO_SQUARE = 2 };

    constexpr int kNumVoices = 5;
    constexpr int kNumBanks = 5;
    constexpr int kProgramsPerBank = 8;
    constexpr int kNumPatches = kNumBanks * kProgramsPerBank; // 40

    // Component-level constants used by the DSP model (CEM3340 VCOs,
    // CEM3320 4-pole VCF, SSM/CEM ADSR, analog summing).
    namespace comp
    {
        constexpr float kPi = 3.14159265358979323846f;
        // CEM3340 timing cap 1nF, nominal integrating current scale
        constexpr float vcoTimingC = 1.0e-9f;
        // CEM3320 four OTA-C stages, nominal unity pole near 1 kHz at 0.1 V/oct scale
        constexpr float vcfStageR = 18.0e3f;
        constexpr float vcfStageC = 10.0e-9f;
        inline constexpr float vcfUnitHz()
        {
            return 1.0f / (2.0f * kPi * vcfStageR * vcfStageC); // ~884 Hz
        }
        // Envelope RC scaling (fastest attack ~0.5 ms, decay/release ~10 ms per RC)
        constexpr float envCharge = 2.037f;
        constexpr float envMinT = 0.0005f;
    }

    struct Params
    {
        // Master
        float volume = 0.72f;        // 0..1
        float masterTune = 0.0f;     // -50..+50 cents
        bool  a440 = false;          // A-440 switch: force concert pitch (ignores masterTune)

        // Poly-Mod
        float polyFilterEnv = 0.0f;  // 0..1 "FILT ENV" source amount
        float polyOscB = 0.0f;       // 0..1 "OSC B" source amount
        bool  polyFreqA = false;     // destination FREQ A
        bool  polyPwA = false;       // destination PW A
        bool  polyFilter = false;    // destination FILTER

        // LFO
        float lfoRate = 0.45f;       // 0..1 -> 0.05..30 Hz
        int   lfoShape = LFO_TRI;    // saw / triangle / square

        // Wheel-Mod (mod wheel scales source mix to selected destinations)
        float wheelLfo = 0.0f;       // 0..1 source LFO
        float wheelNoise = 0.0f;     // 0..1 source NOISE
        bool  wheelFreqA = false;
        bool  wheelFreqB = false;
        bool  wheelPwA = false;
        bool  wheelPwB = false;
        bool  wheelFilter = false;

        // Oscillator A
        float oscAFreq = 0.0f;       // -12..+12 semitones
        float oscAFine = 0.0f;       // -50..+50 cents
        bool  oscASaw = true;
        bool  oscAPulse = false;
        float oscAPw = 0.5f;         // 0..1 -> duty 4..96 %
        bool  oscASync = false;      // sync A to B

        // Oscillator B
        float oscBFreq = 0.0f;       // -24..+24 semitones
        float oscBFine = 0.0f;       // -50..+50 cents
        bool  oscBSaw = true;
        bool  oscBTri = false;
        bool  oscBPulse = false;
        float oscBPw = 0.5f;
        bool  oscBLo = false;        // LO FREQ (-3 octaves)
        bool  oscBKbd = true;        // KEYBOARD tracking

        // Mixer
        float mixA = 0.80f;
        float mixB = 0.00f;
        float mixNoise = 0.00f;

        // Glide & Unison
        float glide = 0.0f;          // 0..1 -> 0..2 s
        bool  unison = false;

        // Filter (CEM3320, 24 dB/oct)
        float cutoff = 0.52f;        // 0..1
        float resonance = 0.12f;     // 0..1
        float filterEnv = 0.35f;     // ENVELOPE AMOUNT
        bool  filterKbd = true;      // KEYBOARD tracking
        float fA = 0.02f, fD = 0.35f, fS = 0.25f, fR = 0.30f;

        // Amplifier envelope
        bool  ampRelease = true;     // RELEASE switch (off = fast release)
        float aA = 0.02f, aD = 0.35f, aS = 0.85f, aR = 0.35f;
    };

    namespace ids
    {
        static constexpr const char* volume = "volume";
        static constexpr const char* masterTune = "masterTune";
        static constexpr const char* a440 = "a440";

        static constexpr const char* polyFilterEnv = "polyFilterEnv";
        static constexpr const char* polyOscB = "polyOscB";
        static constexpr const char* polyFreqA = "polyFreqA";
        static constexpr const char* polyPwA = "polyPwA";
        static constexpr const char* polyFilter = "polyFilter";

        static constexpr const char* lfoRate = "lfoRate";
        static constexpr const char* lfoShape = "lfoShape";

        static constexpr const char* wheelLfo = "wheelLfo";
        static constexpr const char* wheelNoise = "wheelNoise";
        static constexpr const char* wheelFreqA = "wheelFreqA";
        static constexpr const char* wheelFreqB = "wheelFreqB";
        static constexpr const char* wheelPwA = "wheelPwA";
        static constexpr const char* wheelPwB = "wheelPwB";
        static constexpr const char* wheelFilter = "wheelFilter";

        static constexpr const char* oscAFreq = "oscAFreq";
        static constexpr const char* oscAFine = "oscAFine";
        static constexpr const char* oscASaw = "oscASaw";
        static constexpr const char* oscAPulse = "oscAPulse";
        static constexpr const char* oscAPw = "oscAPw";
        static constexpr const char* oscASync = "oscASync";

        static constexpr const char* oscBFreq = "oscBFreq";
        static constexpr const char* oscBFine = "oscBFine";
        static constexpr const char* oscBSaw = "oscBSaw";
        static constexpr const char* oscBTri = "oscBTri";
        static constexpr const char* oscBPulse = "oscBPulse";
        static constexpr const char* oscBPw = "oscBPw";
        static constexpr const char* oscBLo = "oscBLo";
        static constexpr const char* oscBKbd = "oscBKbd";

        static constexpr const char* mixA = "mixA";
        static constexpr const char* mixB = "mixB";
        static constexpr const char* mixNoise = "mixNoise";

        static constexpr const char* glide = "glide";
        static constexpr const char* unison = "unison";

        static constexpr const char* cutoff = "cutoff";
        static constexpr const char* resonance = "resonance";
        static constexpr const char* filterEnv = "filterEnv";
        static constexpr const char* filterKbd = "filterKbd";
        static constexpr const char* fA = "fA";
        static constexpr const char* fD = "fD";
        static constexpr const char* fS = "fS";
        static constexpr const char* fR = "fR";

        static constexpr const char* ampRelease = "ampRelease";
        static constexpr const char* aA = "aA";
        static constexpr const char* aD = "aD";
        static constexpr const char* aS = "aS";
        static constexpr const char* aR = "aR";
    }

    // ---- normalized-to-physical mappings ----
    inline float mapAttack (float x)
    {
        return comp::envMinT * std::pow (5.0f / comp::envMinT, x);       // 0.5 ms .. 5 s
    }
    inline float mapDecay (float x)
    {
        const float t0 = 0.0015f;
        return t0 * std::pow (10.0f / t0, x);                             // 1.5 ms .. 10 s
    }
    inline float mapRelease (float x)
    {
        const float t0 = 0.0015f;
        return t0 * std::pow (10.0f / t0, x);
    }
    inline float mapGlide (float x) { return x * x * 2.0f; }             // 0 .. 2 s
    inline float mapLfoRate (float x) { return 0.05f * std::pow (600.0f, x); } // 0.05 .. 30 Hz
    inline float mapCutoffHz (float x) { return 16.0f * std::pow (2.0f, x * 10.2f); } // 16 Hz .. ~19 kHz
    inline float mapPulseWidth (float x) { return 0.04f + 0.92f * x; }   // 4 .. 96 %

    // Factory patches
    struct Patch
    {
        const char* name;
        Params p;
    };
    const Patch* factoryPatches();   // 40 entries, banks 1..5 x programs 1..8
    int numFactoryPatches();
}