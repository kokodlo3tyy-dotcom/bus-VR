#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "WaveformRegionComponent.h"

class VocalRegionFXEditor : public juce::AudioProcessorEditor
{
public:
    explicit VocalRegionFXEditor(VocalRegionFXProcessor&);
    ~VocalRegionFXEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    VocalRegionFXProcessor& processor;
    WaveformRegionComponent waveform;
    juce::TextButton captureButton   { "Capture" };
    juce::TextButton clearButton     { "Clear" };
    juce::TextButton clearRegionsButton { "Clear Regions" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VocalRegionFXEditor)
};
