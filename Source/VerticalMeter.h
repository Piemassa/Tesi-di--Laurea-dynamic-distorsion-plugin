#pragma once
#include <JuceHeader.h>
#include <array>
#include "MeteringProcess.h"

class VerticalMeter : public juce::Component, private juce::Timer
{
public:
    explicit VerticalMeter (MeterPersonale::MeteringDsp& s);
    ~VerticalMeter() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;     // click = reset di hold e clip

private:
    void timerCallback() override;
    float dbToY (float db, juce::Rectangle<float> r) const;

    static constexpr float minDb = -60.0f, maxDb = 6.0f;
    static constexpr int   fps = 30;
    static constexpr int   holdFrames = 45;                // 1.5 s

    struct Channel
    {
        float rmsDb = minDb, peakDb = minDb, holdDb = minDb;
        int holdLeft = 0;
    };

    MeterPersonale::MeteringDsp& source;
    std::array<Channel, 2> ch;
    bool clipped = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VerticalMeter)
};
