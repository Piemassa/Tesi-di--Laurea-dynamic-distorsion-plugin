
#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "VerticalMeter.h"
#include "BandComponent.h"
//#include "CrossOverKnob.h"
#include "LabeledKnob.h"
#include "SpectrumPanel.h"

typedef AudioProcessorValueTreeState::SliderAttachment SliderAttachment;
typedef AudioProcessorValueTreeState::ButtonAttachment ButtonAttachment;

//==============================================================================

class Primo_distoAudioProcessorEditor  : public juce::AudioProcessorEditor 
{
public:
    Primo_distoAudioProcessorEditor (Primo_distoAudioProcessor&, AudioProcessorValueTreeState& );
    ~Primo_distoAudioProcessorEditor() override;

    
    void paint (juce::Graphics&) override;
    void resized() override;

private:

    Primo_distoAudioProcessor& audioProcessor;
    AudioProcessorValueTreeState& parameters;
    
    std::unique_ptr<SpectrumPanel> spectrumView;
    
    void updateModeButtons (float newValue);
    
    VerticalMeter meterIn, meterOut;
    
    std::unique_ptr<BandComponent> bandLow, bandMid, bandHigh;

    juce::ComboBox driveMode;
    juce::ComboBox moduleOrder;
    
    std::unique_ptr<LabeledKnob> inputGainKnob, outputGainKnob;
    
    //void enforceCrossoverOrder (bool lowMoved);
    //bool isEnforcingCrossover = false;
    //std::unique_ptr<CrossoverKnob> crossLowKnob, crossMidKnob;
    

    //gli attachment vanno dichiarati per ultimi in modo che vengano distrutti prima degli slider
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> moduleOrderAttachment;
    
    
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> driveModeAttachment; //attachment per la selezione della modalità di distorsione
    

    
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Primo_distoAudioProcessorEditor)
};
