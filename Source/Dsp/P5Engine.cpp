#include "P5Engine.h"
#include <cmath>
#include <cstring>
#include <algorithm>

namespace p5
{
namespace
{
    inline float clampf (float x, float a, float b) { return x < a ? a : (x > b ? b : x); }

    inline float fastTanh (float x)
    {
        if (x > 3.0f) return 1.0f;
        if (x < -3.0f) return -1.0f;
        const float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    inline float polyBlep (float t, float dt)
    {
        if (dt <= 0.0f) return 0.0f;
        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            t = (t - 1.0f) / dt;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    }

    inline float sawOsc (float phase, float dt)
    {
        return 2.0f * phase - 1.0f - polyBlep (phase, dt);
    }
    inline float pulseOsc (float phase, float duty, float dt)
    {
        float q = phase - duty;
        if (q < 0.0f) q += 1.0f;
        return ((phase < duty ? 1.0f : -1.0f) + polyBlep (phase, dt) - polyBlep (q, dt)) * 0.85f;
    }
    inline float triOsc (float phase)
    {
        return 1.0f - 4.0f * std::fabs (phase - 0.5f);
    }
    inline void sm (float& a, float b, float k) { a += (b - a) * k; }

    constexpr float kTwoPi = 6.28318530718f;
    const float kUnisonCents[kNumVoices] = { -5.5f, -2.8f, 0.0f, 2.8f, 5.5f };
}

// ---------------------------------------------------------------------------
// Voice
// ---------------------------------------------------------------------------
void Voice::trigger (int midiNote, bool legato)
{
    note = midiNote;
    targetNote = (float) midiNote;
    gate = true;
    if (! used)
    {
        used = true;
        curNote = targetNote;
    }
    if (! legato)
    {
        fenv.trigger();
        aenv.trigger();
    }
}

void Voice::release()
{
    gate = false;
    fenv.release();
    aenv.release();
}

void Voice::kill()
{
    gate = false;
    note = -1;
    fenv.reset();
    aenv.reset();
    used = false;
    std::memset (flt, 0, sizeof (flt));
    lastB = 0.0f;
}

void Voice::updateEnvRates (const Params& p, double sr)
{
    const float fa = mapAttack (p.fA), fd = mapDecay (p.fD), fr = mapRelease (p.fR);
    const float aa = mapAttack (p.aA), ad = mapDecay (p.aD);
    const float ar = p.ampRelease ? mapRelease (p.aR) : 0.004f;

    fenv.sustain = p.fS;
    aenv.sustain = p.aS;
    fenv.ca = std::exp (-2.2f / (float) (fa * sr));
    fenv.cd = std::exp (-2.2f / (float) (fd * sr));
    fenv.cr = std::exp (-2.2f / (float) (fr * sr));
    aenv.ca = std::exp (-2.2f / (float) (aa * sr));
    aenv.cd = std::exp (-2.2f / (float) (ad * sr));
    aenv.cr = std::exp (-2.2f / (float) (ar * sr));
}

float Voice::render (const Params& p, float lfoV, float pitchBendSemi, float sr)
{
    if (! gate && ! fenv.active() && ! aenv.active())
        return 0.0f;

    // Portamento (constant time, linear in semitones)
    const float porta = mapGlide (p.glide);
    if (porta > 0.002f)
    {
        const float step = 1.0f / (porta * sr);
        const float d = targetNote - curNote;
        if (std::fabs (d) <= step) curNote = targetNote;
        else curNote += (d > 0.0f ? step : -step);
    }
    else
    {
        curNote = targetNote;
    }

    const float pe = fenv.step();
    const float ae = aenv.step();

    // Slow analog drift of the CEM3340 exponentiators / timing caps.
    driftPhaseA += driftRateA / sr;
    if (driftPhaseA >= 1.0f) driftPhaseA -= 1.0f;
    driftPhaseB += driftRateB / sr;
    if (driftPhaseB >= 1.0f) driftPhaseB -= 1.0f;
    const float driftA = std::sin (kTwoPi * driftPhaseA) * 1.3f;
    const float driftB = std::sin (kTwoPi * driftPhaseB) * 1.3f;

    const float noise = nextRand();     // white noise source
    const float bSrc = lastB;           // Osc B audio signal

    // Wheel-Mod source mix, scaled by the mod wheel.
    const float wheel = modWheelValue;
    const float wSrc = wheel * (p.wheelLfo * lfoV + p.wheelNoise * noise * 0.85f);

    // Poly-Mod (filter env & Osc B) to Freq A / PW A / Filter.
    float polyPitch = 0.0f;
    float polyPw = 0.0f;
    if (p.polyFreqA)
        polyPitch += 36.0f * p.polyFilterEnv * pe + 24.0f * p.polyOscB * bSrc;
    if (p.polyPwA)
        polyPw += 0.45f * p.polyFilterEnv * pe + 0.40f * p.polyOscB * bSrc;

    // Master tune (A-440 switch locks to concert pitch).
    const float tuneSemi = (p.a440 ? 0.0f : p.masterTune) * 0.01f;
    const float bend = pitchBendSemi;

    // ---------------- Oscillator B (advances first as sync master) ----------------
    const float noteB = p.oscBKbd ? curNote : 60.0f;
    const float semiB = noteB + bend + tuneSemi
                      + p.oscBFreq + p.oscBFine * 0.01f
                      + (p.oscBLo ? -36.0f : 0.0f)
                      + (p.wheelFreqB ? wSrc * 12.0f : 0.0f)
                      + (detuneB + driftB + (p.unison ? unisonCents : 0.0f)) * 0.01f;
    const float fB = 8.1757989f * std::exp (semiB * (0.69314718f / 12.0f));
    float dtB = clampf (fB / sr, 0.0f, 0.45f);

    phB += dtB;
    bool wrapB = false;
    if (phB >= 1.0) { phB -= 1.0; wrapB = true; }
    const float pB = (float) phB;

    float dutyB = mapPulseWidth (p.oscBPw);
    if (p.wheelPwB) dutyB += wSrc * 0.45f;
    dutyB = clampf (dutyB, 0.04f, 0.96f);

    int activeB = 0;
    float oscB = 0.0f;
    if (p.oscBSaw)   { oscB += sawOsc (pB, dtB);   ++activeB; }
    if (p.oscBTri)   { oscB += triOsc (pB);        ++activeB; }
    if (p.oscBPulse) { oscB += pulseOsc (pB, dutyB, dtB); ++activeB; }
    if (activeB > 1) oscB *= 0.72f;

    // ---------------- Oscillator A ----------------
    const float semiA = curNote + bend + tuneSemi
                      + p.oscAFreq + p.oscAFine * 0.01f
                      + polyPitch
                      + (p.wheelFreqA ? wSrc * 12.0f : 0.0f)
                      + (detuneA + driftA + (p.unison ? unisonCents : 0.0f)) * 0.01f;
    const float fA = 8.1757989f * std::exp (semiA * (0.69314718f / 12.0f));
    float dtA = clampf (fA / sr, 0.0f, 0.45f);

    phA += dtA;
    if (phA >= 1.0) phA -= 1.0;
    if (p.oscASync && wrapB) phA = 0.0;     // hard sync: A resets on every B cycle
    const float pA = (float) phA;

    float dutyA = mapPulseWidth (p.oscAPw) + polyPw;
    if (p.wheelPwA) dutyA += wSrc * 0.45f;
    dutyA = clampf (dutyA, 0.04f, 0.96f);

    int activeA = 0;
    float oscA = 0.0f;
    if (p.oscASaw)   { oscA += sawOsc (pA, dtA); ++activeA; }
    if (p.oscAPulse) { oscA += pulseOsc (pA, dutyA, dtA); ++activeA; }
    if (activeA > 1) oscA *= 0.78f;

    lastB = oscB;

    // ---------------- Mixer ----------------
    const float mix = oscA * p.mixA + oscB * p.mixB + noise * p.mixNoise * 0.72f;

    // ---------------- CEM3320 4-pole OTA-C lowpass filter ----------------
    float octMod = 0.0f;
    if (p.filterKbd) octMod += (curNote - 60.0f) / 12.0f;
    octMod += p.filterEnv * 7.2f * pe;
    if (p.polyFilter)
        octMod += 5.2f * p.polyFilterEnv * pe + 2.6f * p.polyOscB * bSrc;
    if (p.wheelFilter)
        octMod += wSrc * 4.5f;
    octMod += filterOffset;

    float fc = mapCutoffHz (p.cutoff) * std::exp (octMod * 0.69314718f);
    fc = clampf (fc, 12.0f, 0.24f * sr);

    const float g = 1.0f - std::exp (-kTwoPi * fc / sr);
    const float k = p.resonance * 4.25f;
    const float drive = 0.72f + 0.55f * p.resonance; // input gain compensation with resonance
    float u = fastTanh ((mix * drive + noise * 2.0e-5f) - k * flt[3]);
    for (int i = 0; i < 4; ++i)
    {
        const float in = (i == 0) ? u : flt[i - 1];
        flt[i] += g * (fastTanh (in) - fastTanh (flt[i]));
    }
    float y = flt[3] * (1.0f + 0.24f * k);
    y = fastTanh (y * 1.06f) / 1.06f;

    // ---------------- VCA ----------------
    return y * ae * ampGain;
}

// ---------------------------------------------------------------------------
// Engine
// ---------------------------------------------------------------------------
Engine::Engine()
{
    for (auto& l : leds) l.store (0.0f);
    for (auto& e : keyEnv) e.store (0.0f);
    lfoMeter.store (0.0f);
    reset();
}

void Engine::prepare (double hostSampleRate)
{
    hostSr = hostSampleRate > 1000.0 ? hostSampleRate : 48000.0;
    sr = hostSr * 2.0;
    reset();
}

void Engine::reset()
{
    for (int i = 0; i < kNumVoices; ++i)
    {
        Voice& v = voices[i];
        v.kill();
        v.phA = 0.0; v.phB = 0.0;

        uint32_t s = 0x13579bdfu + (uint32_t) i * 0x9e3779b9u;
        auto rnd = [&s]() -> float
        {
            s ^= s << 13; s ^= s >> 17; s ^= s << 5;
            return (float) (int32_t) s * (1.0f / 2147483648.0f);
        };
        v.detuneA = rnd() * 1.7f;
        v.detuneB = rnd() * 1.7f;
        v.filterOffset = rnd() * 0.035f;
        v.ampGain = 1.0f + rnd() * 0.05f;
        v.driftRateA = 0.05f + std::fabs (rnd()) * 0.13f;
        v.driftRateB = 0.05f + std::fabs (rnd()) * 0.13f;
        v.driftPhaseA = rnd() * 0.5f + 0.5f;
        v.driftPhaseB = rnd() * 0.5f + 0.5f;
        v.phA = 0.25 + rnd() * 0.5;
        v.phB = 0.25 + rnd() * 0.5;
        v.unisonCents = kUnisonCents[i];
        v.rng = (s ^ 0x5bd1e995u) | 1u;
        leds[i].store (0.0f);
    }

    std::memset (keyDown, 0, sizeof (keyDown));
    held.clear();
    for (auto& e : keyEnv) e.store (0.0f);
    lfoMeter.store (0.0f);
    lfoPhase = 0.0f; lfoOut = 0.0f;
    pitchBend.store (0.0f);
    decPrev = 0.0f;
    ageCounter = 0;

    cur = tgt;
    updateVoiceRates();
}

void Engine::autoTune()
{
    for (auto& v : voices)
    {
        v.detuneA = 0.0f;
        v.detuneB = 0.0f;
        v.driftPhaseA = 0.0f;
        v.driftPhaseB = 0.0f;
    }
}

void Engine::setParams (const Params& p)
{
    const bool unisonChanged = (p.unison != tgt.unison);
    const bool lfoShapeChanged = (p.lfoShape != tgt.lfoShape);
    const bool a440Changed = (p.a440 != tgt.a440);

    tgt = p;

    // Discrete states take effect immediately.
    cur.lfoShape = p.lfoShape;
    cur.a440 = p.a440;
    cur.ampRelease = p.ampRelease;
    cur.polyFreqA = p.polyFreqA;
    cur.polyPwA = p.polyPwA;
    cur.polyFilter = p.polyFilter;
    cur.wheelFreqA = p.wheelFreqA;
    cur.wheelFreqB = p.wheelFreqB;
    cur.wheelPwA = p.wheelPwA;
    cur.wheelPwB = p.wheelPwB;
    cur.wheelFilter = p.wheelFilter;
    cur.oscASaw = p.oscASaw;
    cur.oscAPulse = p.oscAPulse;
    cur.oscASync = p.oscASync;
    cur.oscBSaw = p.oscBSaw;
    cur.oscBTri = p.oscBTri;
    cur.oscBPulse = p.oscBPulse;
    cur.oscBLo = p.oscBLo;
    cur.oscBKbd = p.oscBKbd;
    cur.unison = p.unison;
    cur.filterKbd = p.filterKbd;

    if (unisonChanged)
        allNotesOff();

    (void) lfoShapeChanged; (void) a440Changed;
}

void Engine::smoothParams (float k)
{
    sm (cur.volume, tgt.volume, k);
    sm (cur.masterTune, tgt.masterTune, k);
    sm (cur.polyFilterEnv, tgt.polyFilterEnv, k);
    sm (cur.polyOscB, tgt.polyOscB, k);
    sm (cur.lfoRate, tgt.lfoRate, k);
    sm (cur.wheelLfo, tgt.wheelLfo, k);
    sm (cur.wheelNoise, tgt.wheelNoise, k);
    sm (cur.oscAFreq, tgt.oscAFreq, k);
    sm (cur.oscAFine, tgt.oscAFine, k);
    sm (cur.oscAPw, tgt.oscAPw, k);
    sm (cur.oscBFreq, tgt.oscBFreq, k);
    sm (cur.oscBFine, tgt.oscBFine, k);
    sm (cur.oscBPw, tgt.oscBPw, k);
    sm (cur.mixA, tgt.mixA, k);
    sm (cur.mixB, tgt.mixB, k);
    sm (cur.mixNoise, tgt.mixNoise, k);
    sm (cur.glide, tgt.glide, k);
    sm (cur.cutoff, tgt.cutoff, k);
    sm (cur.resonance, tgt.resonance, k);
    sm (cur.filterEnv, tgt.filterEnv, k);
    sm (cur.fA, tgt.fA, k); sm (cur.fD, tgt.fD, k); sm (cur.fS, tgt.fS, k); sm (cur.fR, tgt.fR, k);
    sm (cur.aA, tgt.aA, k); sm (cur.aD, tgt.aD, k); sm (cur.aS, tgt.aS, k); sm (cur.aR, tgt.aR, k);
}

void Engine::updateVoiceRates()
{
    for (int i = 0; i < kNumVoices; ++i)
        voices[i].updateEnvRates (cur, sr);
}

void Engine::updateLfo (float dt)
{
    lfoPhase += mapLfoRate (cur.lfoRate) * dt;
    if (lfoPhase >= 1.0f) lfoPhase -= std::floor (lfoPhase);
    switch (cur.lfoShape)
    {
        case LFO_SAW:    lfoOut = 2.0f * lfoPhase - 1.0f; break;
        case LFO_SQUARE: lfoOut = lfoPhase < 0.5f ? 1.0f : -1.0f; break;
        default:         lfoOut = 1.0f - 4.0f * std::fabs (lfoPhase - 0.5f); break; // triangle -1..1
    }
}

void Engine::addHeld (int note)
{
    for (int n : held) if (n == note) return;
    held.push_back (note);
}

void Engine::removeHeld (int note)
{
    for (size_t i = 0; i < held.size();)
    {
        if (held[i] == note) held.erase (held.begin() + (long) i);
        else ++i;
    }
}

int Engine::allocateVoice()
{
    for (int i = 0; i < kNumVoices; ++i)
        if (! voices[i].used) return i;

    int best = -1;
    float bestLevel = 1.0e9f;
    for (int i = 0; i < kNumVoices; ++i)
    {
        Voice& v = voices[i];
        if (! v.gate && ! v.fenv.active() && ! v.aenv.active())
            return i;
        if (! v.gate && v.aenv.level < bestLevel) { bestLevel = v.aenv.level; best = i; }
    }
    if (best >= 0) return best;

    uint32_t bestAge = 0xffffffffu;
    for (int i = 0; i < kNumVoices; ++i)
        if (voices[i].age < bestAge) { bestAge = voices[i].age; best = i; }
    return best < 0 ? 0 : best;
}

void Engine::unisonNoteOn (int note)
{
    const bool anyDownBefore = ! held.empty();
    addHeld (note);
    const bool legato = anyDownBefore && (cur.glide > 0.003f);

    for (int i = 0; i < kNumVoices; ++i)
    {
        Voice& v = voices[i];
        const bool wasUsed = v.used;
        v.note = note;
        v.targetNote = (float) note;
        v.gate = true;
        v.age = ++ageCounter;
        if (! wasUsed) { v.used = true; v.curNote = (float) note; }
        if (! legato)
        {
            v.fenv.trigger();
            v.aenv.trigger();
        }
    }
}

void Engine::unisonNoteOff (int note)
{
    removeHeld (note);
    if (held.empty())
    {
        for (int i = 0; i < kNumVoices; ++i)
            if (voices[i].gate) voices[i].release();
        return;
    }
    const int top = held.back();
    for (int i = 0; i < kNumVoices; ++i)
    {
        Voice& v = voices[i];
        if (! v.used) { v.used = true; v.curNote = (float) top; }
        v.note = top;
        v.targetNote = (float) top;
        v.gate = true;
    }
}

void Engine::noteOn (int note)
{
    if (note < 0 || note > 127) return;
    keyDown[note] = true;

    if (cur.unison)
    {
        unisonNoteOn (note);
        return;
    }

    addHeld (note);
    Voice& v = voices[allocateVoice()];
    v.age = ++ageCounter;
    v.trigger (note, false);
}

void Engine::noteOff (int note)
{
    if (note < 0 || note > 127) return;
    keyDown[note] = false;

    if (cur.unison)
    {
        unisonNoteOff (note);
        return;
    }

    removeHeld (note);
    for (int i = 0; i < kNumVoices; ++i)
    {
        Voice& v = voices[i];
        if (v.gate && v.note == note)
            v.release();
    }
}

void Engine::allNotesOff()
{
    std::memset (keyDown, 0, sizeof (keyDown));
    held.clear();
    for (int i = 0; i < kNumVoices; ++i)
        if (voices[i].gate) voices[i].release();
}

void Engine::process (float* outL, float* outR, int numSamples)
{
    if (numSamples <= 0) return;

    const float k = 1.0f - std::exp (-(float) numSamples / (0.010f * (float) hostSr));
    smoothParams (k);
    updateVoiceRates();

    const float dt = (float) (1.0 / sr);
    const float mw = modWheel.load (std::memory_order_relaxed);
    for (int v = 0; v < kNumVoices; ++v) voices[v].modWheelValue = mw;

    for (int i = 0; i < numSamples; ++i)
    {
        float sum = 0.0f;
        for (int s = 0; s < 2; ++s)
        {
            updateLfo (dt);
            float vs = 0.0f;
            for (int v = 0; v < kNumVoices; ++v)
                vs += voices[v].render (cur, lfoOut, pitchBend.load (std::memory_order_relaxed), (float) sr);
            sum = 0.5f * (vs + decPrev);
            decPrev = vs;
        }

        const float x = sum * cur.volume * 0.58f;
        const float out = fastTanh (x * 1.05f) / 1.05f;
        outL[i] = out;
        if (outR != nullptr) outR[i] = out;
    }

    for (int v = 0; v < kNumVoices; ++v)
    {
        const Voice& vo = voices[v];
        const float lv = (vo.gate || vo.aenv.active()) ? clampf (vo.aenv.level, 0.0f, 1.0f) : 0.0f;
        leds[v].store (lv, std::memory_order_relaxed);
    }

    float ke[128] = {};
    for (int v = 0; v < kNumVoices; ++v)
    {
        const Voice& vo = voices[v];
        if (vo.note < 0 || vo.note >= 128) continue;
        if (! vo.gate && ! vo.aenv.active()) continue;
        const float lv = clampf (vo.aenv.level, 0.0f, 1.0f);
        if (lv > ke[vo.note]) ke[vo.note] = lv;
    }
    for (int n = 0; n < 128; ++n)
        keyEnv[n].store (ke[n], std::memory_order_relaxed);

    lfoMeter.store (lfoOut, std::memory_order_relaxed);
}
}