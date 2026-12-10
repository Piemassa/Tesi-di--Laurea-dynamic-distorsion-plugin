#pragma once
#include <JuceHeader.h>
#include "SpectrumGrid.h"
#include "SpectrumView.h"

class SpectrumPanel : public juce::Component
{
public:
    explicit SpectrumPanel (SpectrumAnalyzer& a)
        : grid (a.getSampleRate()),
          view (a, juce::Colours::yellowgreen.darker (0.6f))
    {
        addAndMakeVisible (grid);    // prima = sotto
        addAndMakeVisible (view);    // dopo = sopra
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (juce::Colour (0xff15171b));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 6.0f);
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 6.0f, 1.0f);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (2);
        grid.setBounds (r);
        view.setBounds (r);
    }

private:
    SpectrumGrid grid;
    SpectrumView view;
};