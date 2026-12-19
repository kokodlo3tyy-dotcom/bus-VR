#pragma once
#include <JuceHeader.h>
#include "Region.h"

class VocalRegionFXProcessor : public juce::AudioProcessor
{
public:
    VocalRegionFXProcessor();
    ~VocalRegionFXProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VocalRegionFX"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // --- واجهة برمجية للمقاطع ---
    std::vector<Region>& getRegions() { return regions; }
    const std::vector<Region>& getRegions() const { return regions; }

    double getTotalDuration() const
    {
        return capturedLength.load() / juce::jmax(1.0, getSampleRate());
    }

    // مخزن الالتقاط (يُقرأ من خيط الواجهة أيضاً)
    juce::AudioBuffer<float> captureBuffer;
    std::atomic<int> capturedLength { 0 };
    std::atomic<bool> isCapturing { false };

    void clearCapture();

private:
    std::vector<Region> regions;
    int writeIndex = 0;

    // إفكتات مشتركة (سنعيد ضبطها لكل مقطع)
    juce::dsp::Reverb reverb;
    juce::dsp::DelayLine<float> delayLine;
    juce::dsp::Distortion<float> distortion;

    void processRegionAudio(Region& region,
                            juce::AudioBuffer<float>& buffer,
                            int startSample,
                            int numSamples);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VocalRegionFXProcessor)
};
