
#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
Primo_distoAudioProcessorEditor::Primo_distoAudioProcessorEditor (Primo_distoAudioProcessor& p, AudioProcessorValueTreeState& vts)
    : AudioProcessorEditor (&p), audioProcessor (p), parameters(vts), meterIn(p.linkMeter(0)), meterOut(p.linkMeter(1))
{
    spectrumView = std::make_unique<SpectrumPanel>(audioProcessor.spectrum, parameters);
    addAndMakeVisible(*spectrumView);
    
    //module order button
    addAndMakeVisible(moduleOrder);
    moduleOrder.setTooltip("module order");
    moduleOrder.addItem("Transient --> Distorsion", 1);
    moduleOrder.addItem("Distorsion --> Transient", 2);
    moduleOrderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(parameters,Parameters::nameOrder, moduleOrder);
  
    //driveMode button
    addAndMakeVisible(driveMode);
    driveMode.setTooltip("drive mode");
    driveMode.addItem("DRIVE 1", 1);
    driveMode.addItem("DRIVE 2", 2);
    driveMode.addItem("DRIVE 3", 3);
    driveMode.addItem("DRIVE 4", 4);
    driveMode.addItem("DRIVE 5", 5);
    driveModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(parameters,Parameters::nameMode,driveMode);
    
    // METER
    addAndMakeVisible(meterIn);
    addAndMakeVisible(meterOut);
    
    
    //BAND
    bandLow = std::make_unique<BandComponent>(parameters, 0);
    bandMid = std::make_unique<BandComponent>(parameters, 1);
    bandHigh = std::make_unique<BandComponent>(parameters, 2);
    
    addAndMakeVisible(*bandLow);
    addAndMakeVisible(*bandMid);
    addAndMakeVisible(*bandHigh);
    
    //GAIN KNOB
    inputGainKnob  = std::make_unique<LabeledKnob> (parameters, Parameters::nameGainIn,  "GainIn");
    outputGainKnob = std::make_unique<LabeledKnob> (parameters, Parameters::nameGainOut, "GainOut");
    addAndMakeVisible(*inputGainKnob);
    addAndMakeVisible(*outputGainKnob);
    
    setResizable (true, true);
    setResizeLimits (800, 650, 1600, 900);
    setSize (1000, 720);
};

Primo_distoAudioProcessorEditor::~Primo_distoAudioProcessorEditor()
{
};

//==============================================================================
void Primo_distoAudioProcessorEditor::paint (juce::Graphics& g)
{
   
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

};

void Primo_distoAudioProcessorEditor::resized()
{
    
    auto area = getLocalBounds().reduced (20);

    // SPETTRO (in alto, a tutta larghezza)
    if (spectrumView != nullptr)
    {
        const int specH = area.getHeight() / 2.7;
        spectrumView->setBounds (area.removeFromTop (specH));
        area.removeFromTop (8);
    }

    const int knobH = juce::jlimit (80, 120, area.getHeight() / 4);
    const int colW  = juce::jlimit (60, 90, getWidth() / 14);
    const int meterW = colW - 20;                       // larghezza comune di meter e knob

    auto leftCol  = area.removeFromLeft  (colW);
    auto rightCol = area.removeFromRight (colW);

    // KNOB VOLUME (sotto i meter)
    auto leftKnobArea  = leftCol.removeFromBottom  (knobH);
    auto rightKnobArea = rightCol.removeFromBottom (knobH);

    if (inputGainKnob != nullptr)
        inputGainKnob->setBounds (leftKnobArea.withSizeKeepingCentre (colW, knobH));

    if (outputGainKnob != nullptr)
        outputGainKnob->setBounds (rightKnobArea.withSizeKeepingCentre (colW, knobH));

    // METER (stesso centro orizzontale dei knob)
    meterIn.Component::setBounds  (leftCol.withTrimmedBottom (6));
    meterOut.Component::setBounds (rightCol.withTrimmedBottom (6));

    area.reduce (10, 0);
    
    
    auto bottom = area.removeFromBottom (40);

    //MODULE ORDER
    moduleOrder.setBounds (bottom.withSizeKeepingCentre (150, 30));

    //DRIVE MODE
    driveMode.setBounds (bottom.withSizeKeepingCentre(150, 30).withX(bottom.getX()));
    
    //BANDE SENZA KNOB
    const int bandWidth = area.getWidth() / 3;
    bandLow->setBounds  (area.removeFromLeft (bandWidth));
    bandMid->setBounds  (area.removeFromLeft (bandWidth));
    bandHigh->setBounds (area);
    
    
}


 
