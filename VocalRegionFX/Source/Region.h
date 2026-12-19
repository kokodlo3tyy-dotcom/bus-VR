#pragma once
#include <JuceHeader.h>

struct Region
{
    juce::String name;
    double startTime = 0.0;   // بالثواني
    double endTime   = 0.0;   // بالثواني
    juce::Colour colour = juce::Colours::orange;

    // بارامترات الإفكتات الخاصة بهذا المقطع فقط
    float drive     = 0.0f;   // 0..1
    float delayMix  = 0.0f;   // 0..1
    float reverbMix = 0.0f;   // 0..1
    float reverbSize = 0.5f;  // 0..1
};
