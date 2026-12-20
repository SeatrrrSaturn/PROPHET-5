#include <juce_gui_basics/juce_gui_basics.h>
#include "../Source/Plugin/PluginProcessor.h"
#include <iostream>

static bool savePng (const juce::Image& img, const juce::File& f)
{
    // Write to a fresh temp sibling first, then swap it in. Writing directly to
    // a file that an image previewer currently has open can leave the old bytes
    // in front of the new ones.
    auto tmp = f.getSiblingFile (f.getFileNameWithoutExtension() + "_tmp_" + juce::String::toHexString (juce::Time::currentTimeMillis()) + ".png");
    tmp.deleteFile();
    bool ok = false;
    {
        juce::FileOutputStream os (tmp);
        if (os.openedOk())
        {
            juce::PNGImageFormat png;
            png.writeImageToStream (img, os);
            os.flush();
            ok = os.getStatus().wasOk();
        }
    }
    if (! ok) { tmp.deleteFile(); return false; }

    f.deleteFile();
    if (! tmp.moveFileTo (f))
    {
        // Target may be held open by a viewer; overwrite contents in place.
        juce::FileInputStream in (tmp);
        juce::FileOutputStream out (f);
        if (out.openedOk())
        {
            out.setPosition (0);
            out.truncate();
            out.writeFromInputStream (in, -1);
            out.flush();
        }
        tmp.deleteFile();
    }
    return f.exists() && f.getSize() > 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    juce::String outDir = "D:/work/prophet/build/out";
    if (argc > 1) outDir = juce::String (argv[1]);
    juce::File dir (outDir);
    dir.createDirectory();

    Prophet5Processor proc;
    proc.prepareToPlay (48000.0, 512);

    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1960, 860);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile ("p5_ui.png");
        std::cout << "snapshot " << (savePng (img, f) ? "ok" : "FAILED") << " " << f.getFullPathName() << std::endl;
    }

    // Second shot: load bank 3 program 1 (SYNC LEAD) to verify UI sync.
    proc.loadPatch (16);
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1960, 860);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile ("p5_ui_sync.png");
        std::cout << "snapshot2 " << (savePng (img, f) ? "ok" : "FAILED") << " " << f.getFullPathName() << std::endl;
    }

    // Third shot: notes sounding, keyboard highlight driven by envelope state.
    proc.loadPatch (0);
    proc.uiNoteOn (48); proc.uiNoteOn (55); proc.uiNoteOn (60);
    {
        juce::AudioBuffer<float> audio (2, 512);
        juce::MidiBuffer midi;
        for (int i = 0; i < 18; ++i) { audio.clear(); proc.processBlock (audio, midi); }
        proc.uiNoteOn (64);
        for (int i = 0; i < 3; ++i) { audio.clear(); proc.processBlock (audio, midi); }
    }
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1960, 860);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile ("p5_ui_keys.png");
        std::cout << "snapshot3 " << (savePng (img, f) ? "ok" : "FAILED") << " " << f.getFullPathName() << std::endl;
    }
    // Fourth shot: pitch bend + mod wheel coming from MIDI move the UI wheels.
    proc.loadPatch (0);
    {
        juce::AudioBuffer<float> audio (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::pitchWheel (1, 8192 + 4096), 0);   // +1 semitone
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, 100), 0);   // mod wheel 100/127
        audio.clear();
        proc.processBlock (audio, midi);
    }
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1960, 860);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile ("p5_ui_midi.png");
        std::cout << "snapshot4 " << (savePng (img, f) ? "ok" : "FAILED") << " " << f.getFullPathName() << std::endl;
    }

    proc.uiAllNotesOff();
    return 0;
}