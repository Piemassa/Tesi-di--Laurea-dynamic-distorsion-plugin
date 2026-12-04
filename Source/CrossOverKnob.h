#pragma once
#include <JuceHeader.h>
#include "LabeledKnob.h"

// Knob "a bolla": copre il bordo delle bande che gli passano dietro.
class CrossoverKnob : public juce::Component
{
public:
    CrossoverKnob (juce::AudioProcessorValueTreeState& apvts,
                   const juce::String& paramID, const juce::String& text)
        : knob (apvts, paramID, text)
    {
        knob.getSlider().setTextValueSuffix (" Hz");
        knob.getSlider().setNumDecimalPlacesToDisplay (0);
        addAndMakeVisible (knob);
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);

        g.setColour (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
        g.fillRoundedRectangle (r, 10.0f);                 // nasconde il bordo delle bande
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.fillRoundedRectangle (r, 10.0f);                 // stesso riempimento delle bande
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawRoundedRectangle (r, 10.0f, 1.0f);           // stesso bordo delle bande
    }

    void resized() override { knob.setBounds (getLocalBounds().reduced (6)); }
    
    juce::Slider& getSlider() {
        return knob.getSlider();
    }

private:
    LabeledKnob knob;
};
