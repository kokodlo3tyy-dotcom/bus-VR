#include "WaveformRegionComponent.h"

WaveformRegionComponent::WaveformRegionComponent(VocalRegionFXProcessor& p)
    : processor(p)
{
    setOpaque(true);
}

float WaveformRegionComponent::timeToX(double time) const
{
    const double total = processor.getTotalDuration();
    if (total <= 0.0) return 0.0f;
    return static_cast<float>(time / total * getWidth());
}

double WaveformRegionComponent::xToTime(float x) const
{
    const double total = processor.getTotalDuration();
    return juce::jlimit(0.0, total, static_cast<double>(x) / getWidth() * total);
}

void WaveformRegionComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);

    // ---- رسم الـ Waveform ----
    const auto& buf = processor.captureBuffer;
    const int totalSamples = processor.capturedLength.load();

    if (totalSamples > 0 && buf.getNumChannels() > 0)
    {
        g.setColour(juce::Colours::limegreen);
        const float midY = getHeight() * 0.5f;
        const float scaleY = getHeight() * 0.4f;

        for (int x = 0; x < getWidth(); ++x)
        {
            const int startSample = static_cast<int>((static_cast<double>(x) / getWidth()) * totalSamples);
            const int endSample   = static_cast<int>((static_cast<double>(x + 1) / getWidth()) * totalSamples);

            float minVal = 0.0f, maxVal = 0.0f;
            for (int s = startSample; s < endSample && s < totalSamples; ++s)
            {
                const float v = buf.getSample(0, s);
                minVal = juce::jmin(minVal, v);
                maxVal = juce::jmax(maxVal, v);
            }

            g.drawVerticalLine(x, midY - maxVal * scaleY, midY - minVal * scaleY);
        }
    }

    // ---- رسم المقاطع ----
    for (const auto& r : processor.getRegions())
    {
        const float x1 = timeToX(r.startTime);
        const float x2 = timeToX(r.endTime);

        g.setColour(r.colour.withAlpha(0.25f));
        g.fillRect(x1, 0.0f, x2 - x1, static_cast<float>(getHeight()));

        g.setColour(r.colour);
        g.drawRect(x1, 0.0f, x2 - x1, static_cast<float>(getHeight()), 2.0f);

        g.setColour(juce::Colours::white);
        g.drawText(r.name, static_cast<int>(x1) + 4, 4, 120, 20,
                   juce::Justification::left, false);
    }

    // ---- خط الـ Playhead (اختياري: نرسمه إذا عندنا موقع) ----
    if (auto* ph = processor.getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (pos->getIsPlaying())
            {
                const double t = pos->getTimeInSeconds().orFallback(0.0);
                const float x = timeToX(t);
                g.setColour(juce::Colours::red);
                g.drawVerticalLine(static_cast<int>(x), 0.0f, static_cast<float>(getHeight()));
            }
        }
    }
}

void WaveformRegionComponent::mouseDown(const juce::MouseEvent& e)
{
    isDragging = true;
    dragStartTime = xToTime(static_cast<float>(e.x));
}

void WaveformRegionComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (!isDragging) return;
    repaint(); // لتحديث المعاينة أثناء السحب
}

void WaveformRegionComponent::mouseUp(const juce::MouseEvent& e)
{
    if (!isDragging) return;
    isDragging = false;

    const double dragEndTime = xToTime(static_cast<float>(e.x));
    const double start = juce::jmin(dragStartTime, dragEndTime);
    const double end   = juce::jmax(dragStartTime, dragEndTime);

    if (end - start > 0.05) // تجاهل النقرات القصيرة جداً
    {
        Region r;
        r.name = "Region " + juce::String(processor.getRegions().size() + 1);
        r.startTime = start;
        r.endTime = end;
        r.colour = juce::Colours::orange.withAlpha(0.8f);
        processor.getRegions().push_back(r);
        repaint();
    }
}
