#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Dsp/P5Engine.h"

class Prophet5Processor : public juce::AudioProcessor
{
public:
    Prophet5Processor();
    ~Prophet5Processor() override = default;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "PROPHET-5"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return p5::kNumPatches; }
    int getCurrentProgram() override { return currentPatch.load(); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- UI / preset API ----
    p5::Params readParams() const;
    void writeParams (const p5::Params& p);
    void loadPatch (int idx);
    void writePatch();
    void setManual (bool m);
    bool isManual() const { return manual.load(); }
    int  getCurrentPatchIndex() const { return currentPatch.load(); }
    const juce::String& getPatchName (int idx) const { return patchNames[(size_t) idx]; }
    bool isPatchUser (int idx) const { return userPatch[(size_t) idx]; }
    bool saveToTape();
    bool loadFromTape();
    p5::Engine& getEngine() { return engine; }
    float uiVoiceLed (int i) const { return engine.voiceLed (i); }
    float uiKeyEnv (int note) const { return engine.keyEnvValue (note); }
    float uiLfo() const { return engine.lfoMeterValue(); }
    float uiModWheel() const { return engine.modWheelValue(); }
    float uiPitchBend() const { return engine.pitchBendValue(); }

    void uiNoteOn (int note);
    void uiNoteOff (int note);
    void uiAllNotesOff();
    void uiSetModWheel (float w) { engine.setModWheel (w); }
    void uiSetPitchBend (float semitones) { engine.setPitchBend (semitones); }

    p5::Engine engine;
    juce::AudioProcessorValueTreeState apvts;
    double fs = 48000.0;

private:
    void pushParams();
    void refreshPatchTable();

    std::array<p5::Params, p5::kNumPatches> memory;
    std::array<bool, p5::kNumPatches> userPatch {};
    std::array<juce::String, p5::kNumPatches> patchNames;

    p5::Params tapeSlot;
    bool tapeValid = false;

    std::atomic<int>  currentPatch { 0 };
    std::atomic<bool> manual { false };

    juce::SpinLock uiLock;
    juce::MidiBuffer uiMidi;
    juce::AudioBuffer<float> monoScratch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Prophet5Processor)
};