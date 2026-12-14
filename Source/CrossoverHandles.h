#pragma once
#include <JuceHeader.h>
#include "SpectrumAnalyzer.h"
#include "PluginParameters.h"

// Due pallini trascinabili (crossover) disegnati sopra lo spettro.
class CrossoverHandles : public juce::Component
{
public:
    CrossoverHandles (SpectrumAnalyzer& a, juce::AudioProcessorValueTreeState& apvts);


    // solo vicino alle linee il componente intercetta il mouse
    bool hitTest (int x, int y) override;

    void paint (juce::Graphics& g) override;

    void mouseMove (const juce::MouseEvent& e) override;

    void mouseExit (const juce::MouseEvent&) override;

    void mouseDown (const juce::MouseEvent& e) override;
    
    void mouseDrag (const juce::MouseEvent& e) override;

    void mouseUp (const juce::MouseEvent&) override;

    void mouseDoubleClick (const juce::MouseEvent& e) override;

private:
    
    //CONST PER MODIFICARE ASPETTO PALLINO
    static constexpr float dotRadius        = 8.0f;    // raggio non selezionato
    static constexpr float dotRadiusActive  = 10.0f;    // raggio con mouse sopra
    static constexpr float lineThickness    = 1.5f;    // spessore linea pallino
    static constexpr float lineAlpha        = 0.5f;   // trasparenza linea non selezionato
    static constexpr float lineAlphaActive  = 0.9f;    // trasparenza linea selezionato
    static constexpr float dotBorderWidth   = 1.5f;

    const juce::Colour dotColour    { juce::Colours::yellowgreen };
    const juce::Colour borderColour { juce::Colours::transparentWhite };
    const juce::Colour lineColour   { juce::Colours::white };
    
    
    struct Handle
    {
        juce::RangedAudioParameter* param = nullptr;
        std::unique_ptr<juce::ParameterAttachment> attachment;
        float freq = 1000.0f;
    };
    
    float shownFreq (int i) const;
    
    float currentFreq(int i) const;
    
    float constrained(int indx, float f) const;

    // stessa mappatura di griglia e curva: da 20 Hz a Nyquist, asse logaritmico
    float xForFreq (float f) const;

    float freqForX (float x) const;

    int indexAt (float x) const;

    static juce::String formatFreq (float f)
    {
        return f >= 1000.0f ? juce::String (f / 1000.0f, 2) + " kHz"
                            : juce::String (juce::roundToInt (f)) + " Hz";
    }

    SpectrumAnalyzer& analyzer;
    std::array<Handle, 2> handles;
    int hovered = -1, dragging = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrossoverHandles)
};
