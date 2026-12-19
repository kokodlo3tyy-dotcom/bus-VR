#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class WaveformRegionComponent : public juce::Component
{
public:
    explicit WaveformRegionComponent(VocalRegionFXProcessor& p);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    VocalRegionFXProcessor& processor;

    bool isDragging = false;
    double dragStartTime = 0.0;

    float timeToX(double time) const;
    double xToTime(float x) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformRegionComponent)
};
