#include "PluginEditor.h"

VocalRegionFXEditor::VocalRegionFXEditor(VocalRegionFXProcessor& p)
    : AudioProcessorEditor(&p),
      processor(p),
      waveform(p)
{
    addAndMakeVisible(waveform);
    addAndMakeVisible(captureButton);
    addAndMakeVisible(clearButton);
    addAndMakeVisible(clearRegionsButton);

    captureButton.onClick = [this]
    {
        processor.isCapturing.store(!processor.isCapturing.load());
        captureButton.setButtonText(processor.isCapturing.load() ? "Stop Capture" : "Capture");
    };

    clearButton.onClick = [this]
    {
        processor.clearCapture();
        waveform.repaint();
    };

    clearRegionsButton.onClick = [this]
    {
        processor.getRegions().clear();
        waveform.repaint();
    };

    setSize(800, 400);
}

void VocalRegionFXEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::darkgrey);
}

void VocalRegionFXEditor::resized()
{
    auto area = getLocalBounds().reduced(8);
    auto top = area.removeFromTop(32);
    captureButton.setBounds(top.removeFromLeft(120));
    top.removeFromLeft(8);
    clearButton.setBounds(top.removeFromLeft(100));
    top.removeFromLeft(8);
    clearRegionsButton.setBounds(top.removeFromLeft(120));

    waveform.setBounds(area);
}
