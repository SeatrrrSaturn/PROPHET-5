#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <cstring>

using namespace juce;
using APVTS = juce::AudioProcessorValueTreeState;
using namespace p5;

namespace
{
    AudioParameterFloat* fP (const char* id, const char* name, float lo, float hi, float def, float interval = 0.0f)
    {
        return new juce::AudioParameterFloat (id, name, juce::NormalisableRange<float> (lo, hi, interval), def);
    }
    AudioParameterChoice* cP (const char* id, const char* name, const char* const* choices, int count, int def)
    {
        juce::StringArray sa;
        for (int i = 0; i < count; ++i) sa.add (choices[i]);
        return new juce::AudioParameterChoice (id, name, sa, def);
    }
    AudioParameterBool* bP (const char* id, const char* name, bool def)
    {
        return new juce::AudioParameterBool (id, name, def);
    }
}

Prophet5Processor::Prophet5Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    refreshPatchTable();
    loadPatch (0);
}

void Prophet5Processor::refreshPatchTable()
{
    const Patch* f = factoryPatches();
    const int n = numFactoryPatches();
    for (int i = 0; i < kNumPatches; ++i)
    {
        if (i < n)
        {
            memory[(size_t) i] = f[i].p;
            patchNames[(size_t) i] = f[i].name;
        }
        else
        {
            memory[(size_t) i] = Params();
            patchNames[(size_t) i] = "INIT";
        }
    }
    userPatch.fill (false);
}

APVTS::ParameterLayout Prophet5Processor::createLayout()
{
    APVTS::ParameterLayout l;
    auto add = [&l](juce::RangedAudioParameter* p) { l.add (std::unique_ptr<juce::RangedAudioParameter> (p)); };

    add (fP (ids::volume, "Volume", 0.0f, 1.0f, 0.72f));
    add (fP (ids::masterTune, "Master Tune", -50.0f, 50.0f, 0.0f));
    add (bP (ids::a440, "A-440", false));

    // Poly-Mod
    add (fP (ids::polyFilterEnv, "Poly-Mod Filter Env Amount", 0.0f, 1.0f, 0.0f));
    add (fP (ids::polyOscB, "Poly-Mod Osc B Amount", 0.0f, 1.0f, 0.0f));
    add (bP (ids::polyFreqA, "Poly-Mod Freq A", false));
    add (bP (ids::polyPwA, "Poly-Mod PW A", false));
    add (bP (ids::polyFilter, "Poly-Mod Filter", false));

    // LFO
    add (fP (ids::lfoRate, "LFO Frequency", 0.0f, 1.0f, 0.45f));
    {
        static const char* const ch[] = { "SAW", "TRIANGLE", "SQUARE" };
        add (cP (ids::lfoShape, "LFO Shape", ch, 3, 1));
    }

    // Wheel-Mod
    add (fP (ids::wheelLfo, "Wheel-Mod LFO", 0.0f, 1.0f, 0.0f));
    add (fP (ids::wheelNoise, "Wheel-Mod Noise", 0.0f, 1.0f, 0.0f));
    add (bP (ids::wheelFreqA, "Wheel-Mod Freq A", false));
    add (bP (ids::wheelFreqB, "Wheel-Mod Freq B", false));
    add (bP (ids::wheelPwA, "Wheel-Mod PW A", false));
    add (bP (ids::wheelPwB, "Wheel-Mod PW B", false));
    add (bP (ids::wheelFilter, "Wheel-Mod Filter", false));

    // Oscillator A
    add (fP (ids::oscAFreq, "Osc A Frequency", -12.0f, 12.0f, 0.0f));
    add (fP (ids::oscAFine, "Osc A Fine", -50.0f, 50.0f, 0.0f));
    add (bP (ids::oscASaw, "Osc A Saw", true));
    add (bP (ids::oscAPulse, "Osc A Pulse", false));
    add (fP (ids::oscAPw, "Osc A Pulse Width", 0.0f, 1.0f, 0.5f));
    add (bP (ids::oscASync, "Osc A Sync", false));

    // Oscillator B
    add (fP (ids::oscBFreq, "Osc B Frequency", -24.0f, 24.0f, 0.0f));
    add (fP (ids::oscBFine, "Osc B Fine", -50.0f, 50.0f, 0.0f));
    add (bP (ids::oscBSaw, "Osc B Saw", true));
    add (bP (ids::oscBTri, "Osc B Triangle", false));
    add (bP (ids::oscBPulse, "Osc B Pulse", false));
    add (fP (ids::oscBPw, "Osc B Pulse Width", 0.0f, 1.0f, 0.5f));
    add (bP (ids::oscBLo, "Osc B Low Freq", false));
    add (bP (ids::oscBKbd, "Osc B Keyboard", true));

    // Mixer
    add (fP (ids::mixA, "Mixer Osc A", 0.0f, 1.0f, 0.80f));
    add (fP (ids::mixB, "Mixer Osc B", 0.0f, 1.0f, 0.0f));
    add (fP (ids::mixNoise, "Mixer Noise", 0.0f, 1.0f, 0.0f));

    // Glide & Unison
    add (fP (ids::glide, "Glide", 0.0f, 1.0f, 0.0f));
    add (bP (ids::unison, "Unison", false));

    // Filter
    add (fP (ids::cutoff, "Filter Cutoff", 0.0f, 1.0f, 0.52f));
    add (fP (ids::resonance, "Filter Resonance", 0.0f, 1.0f, 0.12f));
    add (fP (ids::filterEnv, "Filter Envelope Amount", 0.0f, 1.0f, 0.35f));
    add (bP (ids::filterKbd, "Filter Keyboard", true));
    add (fP (ids::fA, "Filter Attack", 0.0f, 1.0f, 0.02f));
    add (fP (ids::fD, "Filter Decay", 0.0f, 1.0f, 0.35f));
    add (fP (ids::fS, "Filter Sustain", 0.0f, 1.0f, 0.25f));
    add (fP (ids::fR, "Filter Release", 0.0f, 1.0f, 0.30f));

    // Amplifier
    add (bP (ids::ampRelease, "Amp Release", true));
    add (fP (ids::aA, "Amp Attack", 0.0f, 1.0f, 0.02f));
    add (fP (ids::aD, "Amp Decay", 0.0f, 1.0f, 0.35f));
    add (fP (ids::aS, "Amp Sustain", 0.0f, 1.0f, 0.85f));
    add (fP (ids::aR, "Amp Release Time", 0.0f, 1.0f, 0.35f));

    return l;
}

Params Prophet5Processor::readParams() const
{
    Params p;
    auto F = [this](const char* id) { return apvts.getRawParameterValue (id)->load(); };
    auto B = [&F](const char* id) { return F (id) >= 0.5f; };
    auto I = [&F](const char* id) { return (int) std::lround (F (id)); };

    p.volume = F (ids::volume);
    p.masterTune = F (ids::masterTune);
    p.a440 = B (ids::a440);

    p.polyFilterEnv = F (ids::polyFilterEnv);
    p.polyOscB = F (ids::polyOscB);
    p.polyFreqA = B (ids::polyFreqA);
    p.polyPwA = B (ids::polyPwA);
    p.polyFilter = B (ids::polyFilter);

    p.lfoRate = F (ids::lfoRate);
    p.lfoShape = I (ids::lfoShape);

    p.wheelLfo = F (ids::wheelLfo);
    p.wheelNoise = F (ids::wheelNoise);
    p.wheelFreqA = B (ids::wheelFreqA);
    p.wheelFreqB = B (ids::wheelFreqB);
    p.wheelPwA = B (ids::wheelPwA);
    p.wheelPwB = B (ids::wheelPwB);
    p.wheelFilter = B (ids::wheelFilter);

    p.oscAFreq = F (ids::oscAFreq);
    p.oscAFine = F (ids::oscAFine);
    p.oscASaw = B (ids::oscASaw);
    p.oscAPulse = B (ids::oscAPulse);
    p.oscAPw = F (ids::oscAPw);
    p.oscASync = B (ids::oscASync);

    p.oscBFreq = F (ids::oscBFreq);
    p.oscBFine = F (ids::oscBFine);
    p.oscBSaw = B (ids::oscBSaw);
    p.oscBTri = B (ids::oscBTri);
    p.oscBPulse = B (ids::oscBPulse);
    p.oscBPw = F (ids::oscBPw);
    p.oscBLo = B (ids::oscBLo);
    p.oscBKbd = B (ids::oscBKbd);

    p.mixA = F (ids::mixA);
    p.mixB = F (ids::mixB);
    p.mixNoise = F (ids::mixNoise);

    p.glide = F (ids::glide);
    p.unison = B (ids::unison);

    p.cutoff = F (ids::cutoff);
    p.resonance = F (ids::resonance);
    p.filterEnv = F (ids::filterEnv);
    p.filterKbd = B (ids::filterKbd);
    p.fA = F (ids::fA); p.fD = F (ids::fD); p.fS = F (ids::fS); p.fR = F (ids::fR);

    p.ampRelease = B (ids::ampRelease);
    p.aA = F (ids::aA); p.aD = F (ids::aD); p.aS = F (ids::aS); p.aR = F (ids::aR);
    return p;
}

void Prophet5Processor::writeParams (const Params& p)
{
    auto S = [this](const char* id, float actual)
    {
        if (auto* par = apvts.getParameter (id))
        {
            par->beginChangeGesture();
            par->setValueNotifyingHost (par->convertTo0to1 (actual));
            par->endChangeGesture();
        }
    };
    auto SB = [&S](const char* id, bool v) { S (id, v ? 1.0f : 0.0f); };

    S (ids::volume, p.volume);
    S (ids::masterTune, p.masterTune);
    SB (ids::a440, p.a440);

    S (ids::polyFilterEnv, p.polyFilterEnv);
    S (ids::polyOscB, p.polyOscB);
    SB (ids::polyFreqA, p.polyFreqA);
    SB (ids::polyPwA, p.polyPwA);
    SB (ids::polyFilter, p.polyFilter);

    S (ids::lfoRate, p.lfoRate);
    S (ids::lfoShape, (float) p.lfoShape);

    S (ids::wheelLfo, p.wheelLfo);
    S (ids::wheelNoise, p.wheelNoise);
    SB (ids::wheelFreqA, p.wheelFreqA);
    SB (ids::wheelFreqB, p.wheelFreqB);
    SB (ids::wheelPwA, p.wheelPwA);
    SB (ids::wheelPwB, p.wheelPwB);
    SB (ids::wheelFilter, p.wheelFilter);

    S (ids::oscAFreq, p.oscAFreq);
    S (ids::oscAFine, p.oscAFine);
    SB (ids::oscASaw, p.oscASaw);
    SB (ids::oscAPulse, p.oscAPulse);
    S (ids::oscAPw, p.oscAPw);
    SB (ids::oscASync, p.oscASync);

    S (ids::oscBFreq, p.oscBFreq);
    S (ids::oscBFine, p.oscBFine);
    SB (ids::oscBSaw, p.oscBSaw);
    SB (ids::oscBTri, p.oscBTri);
    SB (ids::oscBPulse, p.oscBPulse);
    S (ids::oscBPw, p.oscBPw);
    SB (ids::oscBLo, p.oscBLo);
    SB (ids::oscBKbd, p.oscBKbd);

    S (ids::mixA, p.mixA);
    S (ids::mixB, p.mixB);
    S (ids::mixNoise, p.mixNoise);

    S (ids::glide, p.glide);
    SB (ids::unison, p.unison);

    S (ids::cutoff, p.cutoff);
    S (ids::resonance, p.resonance);
    S (ids::filterEnv, p.filterEnv);
    SB (ids::filterKbd, p.filterKbd);
    S (ids::fA, p.fA); S (ids::fD, p.fD); S (ids::fS, p.fS); S (ids::fR, p.fR);

    SB (ids::ampRelease, p.ampRelease);
    S (ids::aA, p.aA); S (ids::aD, p.aD); S (ids::aS, p.aS); S (ids::aR, p.aR);
}

void Prophet5Processor::loadPatch (int idx)
{
    if (idx < 0 || idx >= kNumPatches) return;
    writeParams (memory[(size_t) idx]);
    currentPatch.store (idx);
    manual.store (false);
}

void Prophet5Processor::writePatch()
{
    const int idx = currentPatch.load();
    if (idx < 0 || idx >= kNumPatches) return;
    memory[(size_t) idx] = readParams();
    userPatch[(size_t) idx] = true;
    manual.store (false);
}

void Prophet5Processor::setManual (bool m)
{
    manual.store (m);
}

bool Prophet5Processor::saveToTape()
{
    tapeSlot = readParams();
    tapeValid = true;
    return true;
}

bool Prophet5Processor::loadFromTape()
{
    if (! tapeValid) return false;
    writeParams (tapeSlot);
    manual.store (true);
    return true;
}

void Prophet5Processor::pushParams()
{
    engine.setParams (readParams());
}

void Prophet5Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    fs = sampleRate > 1000.0 ? sampleRate : 48000.0;
    engine.prepare (fs);
    monoScratch.setSize (1, std::max (64, samplesPerBlock));
    pushParams();
}

bool Prophet5Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void Prophet5Processor::uiNoteOn (int note)
{
    const juce::SpinLock::ScopedLockType sl (uiLock);
    uiMidi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
}
void Prophet5Processor::uiNoteOff (int note)
{
    const juce::SpinLock::ScopedLockType sl (uiLock);
    uiMidi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
}
void Prophet5Processor::uiAllNotesOff()
{
    const juce::SpinLock::ScopedLockType sl (uiLock);
    uiMidi.addEvent (juce::MidiMessage::controllerEvent (1, 123, 0), 0);
}

void Prophet5Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nch = buffer.getNumChannels();
    if (nch == 0 || n <= 0) return;

    pushParams();

    float* L = buffer.getWritePointer (0);
    float* R = nch > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R == nullptr)
    {
        if (monoScratch.getNumSamples() < n) monoScratch.setSize (1, n, false, false, true);
        R = monoScratch.getWritePointer (0);
    }
    for (int c = 2; c < nch; ++c) buffer.clear (c, 0, n);

    {
        const juce::SpinLock::ScopedLockType sl (uiLock);
        for (const auto meta : uiMidi) midi.addEvent (meta.getMessage(), 0);
        uiMidi.clear();
    }

    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = juce::jlimit (pos, n, meta.samplePosition);
        if (t > pos)
        {
            engine.process (L + pos, R + pos, t - pos);
            pos = t;
        }
        const auto m = meta.getMessage();
        if (m.isNoteOn())
            engine.noteOn (m.getNoteNumber());
        else if (m.isNoteOff())
            engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            engine.allNotesOff();
        else if (m.isPitchWheel())
            engine.setPitchBend (((float) m.getPitchWheelValue() - 8192.0f) / 8192.0f * 2.0f);
        else if (m.isControllerOfType (1)) // mod wheel CC1
            engine.setModWheel ((float) m.getControllerValue() / 127.0f);
    }
    if (pos < n)
        engine.process (L + pos, R + pos, n - pos);
}

void Prophet5Processor::setCurrentProgram (int index)
{
    loadPatch (index);
}

const juce::String Prophet5Processor::getProgramName (int index)
{
    if (index < 0 || index >= kNumPatches) return {};
    return patchNames[(size_t) index];
}

void Prophet5Processor::changeProgramName (int index, const juce::String& newName)
{
    if (index >= 0 && index < kNumPatches)
        patchNames[(size_t) index] = newName;
}

void Prophet5Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (! xml) return;

    xml->setAttribute ("cur", currentPatch.load());
    xml->setAttribute ("manual", manual.load() ? 1 : 0);

    juce::MemoryBlock mb;
    mb.append (memory.data(), sizeof (Params) * kNumPatches);
    mb.append (userPatch.data(), (size_t) kNumPatches);
    xml->setAttribute ("mem", juce::Base64::toBase64 (mb.getData(), mb.getSize()));

    juce::MemoryOutputStream tb;
    tb.write (&tapeSlot, sizeof (Params));
    xml->setAttribute ("tape", juce::Base64::toBase64 (tb.getData(), tb.getDataSize()));
    xml->setAttribute ("tapev", tapeValid ? 1 : 0);

    copyXmlToBinary (*xml, destData);
}

void Prophet5Processor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (! xml || ! xml->hasTagName (apvts.state.getType()))
        return;

    apvts.replaceState (juce::ValueTree::fromXml (*xml));

    juce::MemoryOutputStream mos;
    if (juce::Base64::convertFromBase64 (mos, xml->getStringAttribute ("mem")))
    {
        const size_t need = sizeof (Params) * kNumPatches + (size_t) kNumPatches;
        if (mos.getDataSize() == need)
        {
            std::memcpy (memory.data(), mos.getData(), sizeof (Params) * kNumPatches);
            std::memcpy (userPatch.data(), (const char*) mos.getData() + sizeof (Params) * kNumPatches, (size_t) kNumPatches);
        }
    }
    juce::MemoryOutputStream tb;
    if (juce::Base64::convertFromBase64 (tb, xml->getStringAttribute ("tape")) && tb.getDataSize() == sizeof (Params))
        std::memcpy (&tapeSlot, tb.getData(), sizeof (Params));
    tapeValid = xml->getIntAttribute ("tapev", 0) != 0;

    currentPatch.store (juce::jlimit (0, kNumPatches - 1, xml->getIntAttribute ("cur", 0)));
    manual.store (xml->getIntAttribute ("manual", 0) != 0);
}

juce::AudioProcessorEditor* Prophet5Processor::createEditor()
{
    return new Prophet5Editor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Prophet5Processor();
}