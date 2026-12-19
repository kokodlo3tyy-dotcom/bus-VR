#include "PluginProcessor.h"
#include "PluginEditor.h"

VocalRegionFXProcessor::VocalRegionFXProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

void VocalRegionFXProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);

    // خصص مخزن التقاط كبير: 10 دقائق تقديرياً
    const int maxSamples = static_cast<int>(sampleRate * 600.0);
    captureBuffer.setSize(2, maxSamples);
    captureBuffer.clear();
    capturedLength.store(0);
    writeIndex = 0;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = 2;

    reverb.prepare(spec);
    distortion.prepare(spec);

    delayLine.setMaximumDelayInSamples(static_cast<int>(sampleRate * 2.0));
    delayLine.prepare(spec);
}

void VocalRegionFXProcessor::clearCapture()
{
    captureBuffer.clear();
    capturedLength.store(0);
    writeIndex = 0;
    isCapturing.store(false);
}

void VocalRegionFXProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    // ---- 1) الالتقاط (إذا كان المستخدم مفعّلاً الالتقاط) ----
    if (isCapturing.load())
    {
        const int maxSamples = captureBuffer.getNumSamples();
        if (writeIndex + numSamples <= maxSamples)
        {
            for (int ch = 0; ch < juce::jmin(numChannels, captureBuffer.getNumChannels()); ++ch)
                captureBuffer.copyFrom(ch, writeIndex, buffer, ch, 0, numSamples);

            writeIndex += numSamples;
            capturedLength.store(writeIndex);
        }
        else
        {
            isCapturing.store(false); // المخزن امتلأ
        }
    }

    // ---- 2) تحديد المقطع النشط حسب موقع الـ Playhead ----
    auto* playHead = getPlayHead();
    if (playHead == nullptr)
        return;

    auto pos = playHead->getPosition();
    if (!pos.hasValue())
        return;

    if (!pos->getIsPlaying())
        return;

    const double currentTime = pos->getTimeInSeconds().orFallback(0.0);

    Region* active = nullptr;
    for (auto& r : regions)
    {
        if (currentTime >= r.startTime && currentTime < r.endTime)
        {
            active = &r;
            break;
        }
    }

    if (active == nullptr)
        return;

    // ---- 3) معالجة الكتلة كاملة بالإفكتات الخاصة بالمقطع النشط ----
    // (لتبسيط الكود، نطبّق على الكتلة كاملة؛ لاحقاً يمكن تقسيمها عند حدود المقاطع)
    processRegionAudio(*active, buffer, 0, numSamples);
}

void VocalRegionFXProcessor::processRegionAudio(Region& region,
                                                juce::AudioBuffer<float>& buffer,
                                                int startSample,
                                                int numSamples)
{
    juce::dsp::AudioBlock<float> block(buffer);
    auto subBlock = block.getSubBlock(static_cast<size_t>(startSample),
                                       static_cast<size_t>(numSamples));
    juce::dsp::ProcessContextReplacing<float> context(subBlock);

    // 1) Distortion (Drive)
    distortion.functionToUse = [] (float x) { return std::tanh(x); };
    distortion.setDrive(1.0f + region.drive * 9.0f);
    distortion.setMix(region.drive);
    distortion.process(context);

    // 2) Delay
    if (region.delayMix > 0.001f)
    {
        // تأخير بسيط: 250ms
        const int delaySamples = static_cast<int>(getSampleRate() * 0.25);
        delayLine.setDelay(static_cast<float>(delaySamples));

        // نسخة مؤقتة من الإشارة الأصلية للخلط
        juce::AudioBuffer<float> dry;
        dry.makeCopyOf(buffer);

        delayLine.process(context);

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            buffer.applyGain(ch, startSample, numSamples, region.delayMix);
            buffer.addFrom(ch, startSample, dry, ch, startSample, numSamples, 1.0f - region.delayMix);
        }
    }

    // 3) Reverb
    if (region.reverbMix > 0.001f)
    {
        juce::Reverb::Parameters params;
        params.roomSize = region.reverbSize;
        params.wetLevel = region.reverbMix;
        params.dryLevel = 1.0f - region.reverbMix;
        reverb.setParameters(params);
        reverb.process(context);
    }
}

juce::AudioProcessorEditor* VocalRegionFXProcessor::createEditor()
{
    return new VocalRegionFXEditor(*this);
}

void VocalRegionFXProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ValueTree root("VocalRegionFXState");
    juce::ValueTree regionsTree("REGIONS");

    for (auto& r : regions)
    {
        juce::ValueTree rt("REGION");
        rt.setProperty("name", r.name, nullptr);
        rt.setProperty("start", r.startTime, nullptr);
        rt.setProperty("end", r.endTime, nullptr);
        rt.setProperty("drive", r.drive, nullptr);
        rt.setProperty("delayMix", r.delayMix, nullptr);
        rt.setProperty("reverbMix", r.reverbMix, nullptr);
        rt.setProperty("reverbSize", r.reverbSize, nullptr);
        regionsTree.appendChild(rt, nullptr);
    }

    root.appendChild(regionsTree, nullptr);

    if (auto xml = root.createXml())
        copyXmlToBinary(*xml, destData);
}

void VocalRegionFXProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        auto root = juce::ValueTree::fromXml(*xml);
        if (!root.isValid())
            return;

        auto regionsTree = root.getChildWithName("REGIONS");
        regions.clear();

        for (auto rt : regionsTree)
        {
            Region r;
            r.name       = rt.getProperty("name", "Region").toString();
            r.startTime  = rt.getProperty("start", 0.0);
            r.endTime    = rt.getProperty("end", 0.0);
            r.drive      = rt.getProperty("drive", 0.0f);
            r.delayMix   = rt.getProperty("delayMix", 0.0f);
            r.reverbMix  = rt.getProperty("reverbMix", 0.0f);
            r.reverbSize = rt.getProperty("reverbSize", 0.5f);
            regions.push_back(r);
        }
    }
}
