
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
    moduleOrderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(parameters,"ORDER", moduleOrder);
  
    
    
    const int driveModeID = 1001;
    //recuperiamo il parametro mode tramite parameters
    auto* modeParam = parameters.getParameter("MODE");
    
    for(int i = 0; i < 5; ++i)
    {
        driveButton[i].setButtonText("MODE " + juce::String( i + 1) );
        driveButton[i].setClickingTogglesState(true);
        driveButton[i].setRadioGroupId(driveModeID);
        driveButton[i].setTooltip("Distorsion circuit " + juce::String(i + 1));
        addAndMakeVisible(driveButton[i]);
        
    }
    
    if(modeParam !=nullptr)
    {
        modeAttachment = std::make_unique<juce::ParameterAttachment>(*modeParam, [this] (float value) { updateModeButtons (value); },nullptr);
        
        for (int i = 0; i < 5; ++i)
            {
                driveButton[i].onClick = [this, i]()
                {
                    if (driveButton[i].getToggleState())
                    {
                        modeAttachment->setValueAsPartOfGesture (static_cast<float> (i + 1));
                    }
                };
            }
        modeAttachment->sendInitialUpdate();
        
    }
    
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
    //CROSSOVER KNOB
//    crossLowKnob = std::make_unique<CrossoverKnob> (parameters, Parameters::nameFreqCrossLow, "Low / Mid");
//    crossMidKnob = std::make_unique<CrossoverKnob> (parameters, Parameters::nameFreqCrossMid, "Mid / High");
//    addAndMakeVisible (*crossLowKnob);
//    addAndMakeVisible (*crossMidKnob);
//    crossLowKnob->getSlider().onValueChange = [this] {  enforceCrossoverOrder(true);  };
//    crossMidKnob->getSlider().onValueChange = [this] {  enforceCrossoverOrder(false);  };
    
    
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

    auto leftCol  = area.removeFromLeft  (colW);
    auto rightCol = area.removeFromRight (colW);

    // KNOB VOLUME (sotto i meter)
    if (inputGainKnob != nullptr)
        inputGainKnob->setBounds (leftCol.removeFromBottom (knobH));

    if (outputGainKnob != nullptr)
        outputGainKnob->setBounds (rightCol.removeFromBottom (knobH));

    // METER
    meterIn.Component::setBounds  (leftCol.withTrimmedBottom (6));
    meterOut.Component::setBounds (rightCol.withTrimmedBottom (6));

    area.reduce (10, 0);
    
    
    auto bottom = area.removeFromBottom (40);

    //MODULE ORDER
    moduleOrder.setBounds (bottom.withSizeKeepingCentre (150, 30));

    //DRIVE MODE
    for (auto& button : driveButton)
    button.setBounds (bottom.removeFromLeft (60).reduced (2, 5));
    
    //BANDE SENZA KNOB
    const int bandWidth = area.getWidth() / 3;
    bandLow->setBounds  (area.removeFromLeft (bandWidth));
    bandMid->setBounds  (area.removeFromLeft (bandWidth));
    bandHigh->setBounds (area);
//    // BANDE
//    const int cw = juce::jlimit (70, 100, getWidth() / 12);          // larghezza bolla
//    const int ch = juce::jlimit (100, 130, area.getHeight() / 3);    // altezza bolla
//    const int inset = cw / 2;
//
//    auto bandsArea = area;
//    const int bandWidth = bandsArea.getWidth() / 3;
//
//    bandLow->setBounds  (bandsArea.removeFromLeft (bandWidth));
//    bandMid->setBounds  (bandsArea.removeFromLeft (bandWidth));
//    bandHigh->setBounds (bandsArea);
//
//    bandLow->setSideInsets  (0, inset);
//    bandMid->setSideInsets  (inset, inset);
//    bandHigh->setSideInsets (inset, 0);
//
//    const int cy = area.getCentreY();
//    crossLowKnob->setBounds (juce::Rectangle<int> (cw, ch).withCentre ({ bandMid->getX(),  cy }));
//    crossMidKnob->setBounds (juce::Rectangle<int> (cw, ch).withCentre ({ bandHigh->getX(), cy }));
    
    
    
}


void Primo_distoAudioProcessorEditor::updateModeButtons (float newValue)
{
    const int index = juce::roundToInt (newValue) - 1;

    if (juce::isPositiveAndBelow (index, 5))
    {
        driveButton[index].setToggleState (true, juce::dontSendNotification);
    }
}

//void Primo_distoAudioProcessorEditor::enforceCrossoverOrder (bool lowMoved)
//{
//    if (isEnforcingCrossover)
//        return;
//
//    const juce::ScopedValueSetter<bool> guard (isEnforcingCrossover, true);
//
//    auto* pLow = parameters.getParameter (Parameters::nameFreqCrossLow);
//    auto* pMid = parameters.getParameter (Parameters::nameFreqCrossMid);
//    if (pLow == nullptr || pMid == nullptr)
//        return;
//
//    const float ratio = Parameters::crossMinRatio;
//
//    if (lowMoved)
//    {
//        const float low = (float) crossLowKnob->getSlider().getValue();
//        const float mid = pMid->convertFrom0to1 (pMid->getValue());
//
//        if (mid < low * ratio)
//        {
//            pMid->beginChangeGesture();
//            pMid->setValueNotifyingHost (pMid->convertTo0to1 (low * ratio));
//            pMid->endChangeGesture();
//        }
//    }
//    else
//    {
//        const float mid = (float) crossMidKnob->getSlider().getValue();
//        const float low = pLow->convertFrom0to1 (pLow->getValue());
//
//        if (low > mid / ratio)
//        {
//            pLow->beginChangeGesture();
//            pLow->setValueNotifyingHost (pLow->convertTo0to1 (mid / ratio));
//            pLow->endChangeGesture();
//        }
//    }
//}
