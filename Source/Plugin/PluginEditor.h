#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class Prophet5Editor : public juce::AudioProcessorEditor
{
public:
    explicit Prophet5Editor (Prophet5Processor&);
    ~Prophet5Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    Prophet5Processor& proc;
    struct Impl;
    std::unique_ptr<Impl> impl;
};