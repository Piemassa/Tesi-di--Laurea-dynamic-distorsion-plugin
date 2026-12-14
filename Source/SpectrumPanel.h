#pragma once
#include <JuceHeader.h>
#include "SpectrumGrid.h"
#include "SpectrumView.h"
#include "CrossoverHandles.h"

class SpectrumPanel : public juce::Component
{
public:
    explicit SpectrumPanel (SpectrumAnalyzer& a, juce::AudioProcessorValueTreeState& apvts)
        : grid (a.getSampleRate()),
          view (a, juce::Colours::yellowgreen.darker (0.6f)),
          handles (a, apvts)
    {
        addAndMakeVisible (grid);
        addAndMakeVisible (view);
        addAndMakeVisible (handles);     // per ultimo così rimane sopra tutto quanto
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
        handles.setBounds (r);           // stessi bounds, così le mappature coincidono
    }

private:
    SpectrumGrid grid;
    SpectrumView view;
    CrossoverHandles handles;
};
