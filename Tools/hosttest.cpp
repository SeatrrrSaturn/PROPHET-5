// Loads the installed VST3 through JUCE's VST3 host and renders a test note.
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    juce::String path = argc > 1 ? juce::String::fromUTF8 (argv[1])
                                 : juce::String ("C:/Program Files/Common Files/VST3/Prophet5Plugin.vst3");
    juce::VST3PluginFormat format;
    juce::OwnedArray<juce::PluginDescription> descs;
    format.findAllTypesForFile (descs, path);
    if (descs.isEmpty()) { printf ("FAIL: no plugin types found in %s\n", path.toRawUTF8()); return 1; }
    auto* d = descs[0];
    printf ("found: %s | %s | %s | %s | version %s | uid %s\n",
            d->name.toRawUTF8(), d->manufacturerName.toRawUTF8(), d->pluginFormatName.toRawUTF8(),
            d->category.toRawUTF8(), d->version.toRawUTF8(), d->createIdentifierString().toRawUTF8());
    
    juce::String err;
    std::unique_ptr<juce::AudioPluginInstance> inst;
    bool done = false;
    format.createPluginInstanceAsync (*d, 48000.0, 256,
        [&] (std::unique_ptr<juce::AudioPluginInstance> p, const juce::String& e)
        {
            inst = std::move (p); err = e; done = true;
        });
    for (int i = 0; i < 300 && ! done; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    if (! done) { printf ("FAIL: createPluginInstance timed out\n"); return 2; }
    if (inst == nullptr) { printf ("FAIL: createPluginInstance: %s\n", err.toRawUTF8()); return 2; }
    printf ("loaded: %s | inputs %d outputs %d | programs %d | params %d\n",
            inst->getName().toRawUTF8(), inst->getTotalNumInputChannels(), inst->getTotalNumOutputChannels(),
            inst->getNumPrograms(), inst->getParameters().size());
    inst->enableAllBuses();
    inst->prepareToPlay (48000.0, 256);
    juce::String pn0 = inst->getProgramName (0), pn16 = inst->getProgramName (16), pn39 = inst->getProgramName (39), pnLast = inst->getProgramName (inst->getNumPrograms() - 1);
    printf ("programs: 1=%s 17=%s 40=%s last=%s\n", pn0.toRawUTF8(), pn16.toRawUTF8(), pn39.toRawUTF8(), pnLast.toRawUTF8());

    // state round trip
    juce::MemoryBlock state; inst->getStateInformation (state);
    printf ("state size: %d bytes\n", (int) state.getSize());
    inst->setStateInformation (state.getData(), (int) state.getSize());

    inst->setCurrentProgram (0);
    juce::AudioBuffer<float> buf (2, 256);
    juce::MidiBuffer midi;
    double peak = 0, sq = 0; long n = 0;
    for (int blk = 0; blk < (48000 * 2) / 256; ++blk)
    {
        buf.clear();
        midi.clear();
        if (blk == 10) midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        if (blk == 250) midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
        inst->processBlock (buf, midi);
        if (blk > 20 && blk < 200)
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 256; ++i)
                {
                    float v = buf.getReadPointer (c)[i];
                    peak = std::max (peak, (double) std::fabs (v));
                    sq += (double) v * v; ++n;
                }
    }
    double rms = std::sqrt (sq / (double) n);
    printf ("render 2s: peak %.4f rms %.4f -> %s\n", peak, rms, (rms > 0.01 ? "SOUND OK" : "SILENT"));

    // program/patch switch smoke test: load every program and render a short burst each
    int silent = 0;
    for (int p = 0; p < inst->getNumPrograms(); ++p)
    {
        inst->setCurrentProgram (p);
        buf.clear(); midi.clear();
        midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100), 0);
        double s2 = 0;
        for (int blk = 0; blk < 80; ++blk)
        {
            midi.clear(); buf.clear();
            if (blk == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100), 0);
            inst->processBlock (buf, midi);
            for (int i = 0; i < 256; ++i) { float v = buf.getReadPointer (0)[i]; s2 += (double) v * v; }
        }
        double r = std::sqrt (s2 / (80.0 * 256.0));
        if (r < 0.002) { ++silent; juce::String pn = inst->getProgramName (p); printf ("  quiet program %d (%s) rms %.5f\n", p, pn.toRawUTF8(), r); }
        // all-notes-off
        juce::MidiBuffer allOff; allOff.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        for (int blk = 0; blk < 4; ++blk) { buf.clear(); inst->processBlock (buf, allOff); }
    }
    printf ("%d-program smoke test: %d quiet\n", inst->getNumPrograms(), silent);
    inst->releaseResources();
    inst.reset();
    return (rms > 0.01 && silent <= 2) ? 0 : 3;
}