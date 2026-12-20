#pragma once
#include "P5Params.h"
#include <cstdint>
#include <atomic>
#include <vector>

namespace p5
{
    struct Env
    {
        float level = 0.0f;
        float sustain = 0.8f;
        float ca = 0.999f, cd = 0.999f, cr = 0.999f;
        int   stage = 0; // 0 idle, 1 attack, 2 decay, 3 sustain, 4 release

        bool  active() const { return stage != 0 || level > 1e-5f; }
        void  trigger() { stage = 1; }
        void  release() { if (stage != 0) stage = 4; }
        void  reset() { level = 0.0f; stage = 0; }
        inline float step()
        {
            switch (stage)
            {
                case 1:
                    level += (1.15f - level) * (1.0f - ca);
                    if (level >= 1.0f) { level = 1.0f; stage = 2; }
                    break;
                case 2:
                    level += (sustain - level) * (1.0f - cd);
                    if (std::fabs (level - sustain) < 5.0e-4f)
                    {
                        level = sustain;
                        stage = (sustain > 1.0e-4f) ? 3 : 0;
                    }
                    break;
                case 3:
                    level = sustain;
                    break;
                case 4:
                    level -= level * (1.0f - cr);
                    if (level < 1.0e-4f) { level = 0.0f; stage = 0; }
                    break;
                default: break;
            }
            return level;
        }
    };

    struct Voice
    {
        int   note = -1;
        bool  gate = false;
        bool  used = false;
        uint32_t age = 0;
        float targetNote = 60.0f;
        float curNote = 60.0f;

        double phA = 0.0, phB = 0.0;       // CEM3340 core phases
        float  lastB = 0.0f;               // previous Osc B output (Poly-Mod source)
        float  flt[4] = { 0, 0, 0, 0 };    // CEM3320 four OTA-C stages

        Env fenv, aenv;                    // filter env / amplifier env

        // per-voice analog spreads (deterministic board calibration)
        float detuneA = 0.0f, detuneB = 0.0f; // cents
        float filterOffset = 0.0f;            // octaves
        float ampGain = 1.0f;
        float driftRateA = 0.11f, driftRateB = 0.17f, driftPhaseA = 0.0f, driftPhaseB = 0.0f;
        float unisonCents = 0.0f;
        float modWheelValue = 0.0f;
        uint32_t rng = 0x12345678u;

        inline float nextRand()
        {
            rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
            return (float) (int32_t) rng * (1.0f / 2147483648.0f);
        }

        void trigger (int midiNote, bool legato);
        void release();
        void kill();
        void updateEnvRates (const Params& p, double sr);
        float render (const Params& p, float lfoV, float pitchBendSemi, float sr);
    };

    class Engine
    {
    public:
        Engine();

        void prepare (double hostSampleRate);
        void reset();
        void setParams (const Params& p);
        const Params& params() const { return tgt; }

        void noteOn (int note);
        void noteOff (int note);
        void allNotesOff();
        void setPitchBend (float semitones) { pitchBend = semitones; }
        void setModWheel (float w) { modWheel.store (w < 0.0f ? 0.0f : (w > 1.0f ? 1.0f : w)); }
        void autoTune();

        void process (float* outL, float* outR, int numSamples);

        float voiceLed (int i) const { return leds[i].load (std::memory_order_relaxed); }
        float keyEnvValue (int note) const
        {
            return (note >= 0 && note < 128) ? keyEnv[note].load (std::memory_order_relaxed) : 0.0f;
        }
        float lfoMeterValue() const { return lfoMeter.load (std::memory_order_relaxed); }
        float modWheelValue() const { return modWheel.load (std::memory_order_relaxed); }
        float pitchBendValue() const { return pitchBend.load (std::memory_order_relaxed); }

    private:
        void smoothParams (float k);
        void updateLfo (float dt);
        void updateVoiceRates();
        int  allocateVoice();
        void addHeld (int note);
        void removeHeld (int note);
        void unisonNoteOn (int note);
        void unisonNoteOff (int note);

        double hostSr = 48000.0, sr = 96000.0;
        Params tgt, cur;
        Voice voices[kNumVoices];
        std::atomic<float> leds[kNumVoices];
        std::atomic<float> keyEnv[128];
        std::atomic<float> lfoMeter { 0.0f };
        std::atomic<float> modWheel { 0.0f };

        // LFO / modulation
        float lfoPhase = 0.0f, lfoOut = 0.0f;
        std::atomic<float> pitchBend { 0.0f };
        float decPrev = 0.0f;

        // key state
        bool keyDown[128] = {};
        std::vector<int> held;
        uint32_t ageCounter = 0;
    };
}