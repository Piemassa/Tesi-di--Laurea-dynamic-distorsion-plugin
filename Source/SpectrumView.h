#pragma once
#include <JuceHeader.h>
#include "SpectrumAnalyzer.h"
#include "PluginParameters.h"
#include "UIutilities.h"

class SpectrumView : public juce::Component, private juce::Timer
{
public:
    SpectrumView (SpectrumAnalyzer& a, juce::Colour c);

    ~SpectrumView() override;

    void resized() override;

    void paint (juce::Graphics& g) override;


private:
    void timerCallback() override;


    // stessa mappatura della griglia: da 20 Hz a Nyquist, asse logaritmico
    void rebuildBinToX();

    SpectrumAnalyzer& analyzer;
    juce::Colour colour;
    std::vector<juce::Point<float>> points;
    std::vector<float> binToX;
    size_t firstBin = 1;
    double lastSampleRate = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectrumView)
};
