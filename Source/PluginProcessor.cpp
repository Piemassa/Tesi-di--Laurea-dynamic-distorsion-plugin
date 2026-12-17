 
#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
Primo_distoAudioProcessor::Primo_distoAudioProcessor()

: AudioProcessor (BusesProperties() .withInput  ("Input",  juce::AudioChannelSet::stereo(), true) .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
parameters(*this, nullptr, "DIST", Parameters::createParameterLayout()),
m_Oversampler(2,2, juce::dsp::Oversampling<float>::FilterType::filterHalfBandPolyphaseIIR)

{
    
    Parameters::addListenerToAllParameters(parameters, this);
    
    distorsione_low.writeDistType(1);
    distorsione_mid.writeDistType(1);
    distorsione_high.writeDistType(1);
    
    driveCircuitState_low = 1;
    driveCircuitState_mid = 1;
    driveCircuitState_high = 1;
    
    transientCircuitState_low = 1;
    transientCircuitState_mid = 1;
    transientCircuitState_high = 1;
    
}

Primo_distoAudioProcessor::~Primo_distoAudioProcessor()
{
}

//==============================================================================
void Primo_distoAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int    factor  = (int) m_Oversampler.getOversamplingFactor();   // 4 con Oversampling (2, 2, ...)
    const double osRate  = sampleRate * factor;
    const int    osBlock = samplesPerBlock * factor;
    
    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = osRate;
    spec.maximumBlockSize = (juce::uint32) osBlock;
    spec.numChannels      = 2;
    
    //inizializzazione filtri oversample
    lowCrossoverLowPass.prepare(spec);
    lowCrossoverHighPass.prepare(spec);
    highCrossoverLowPass.prepare(spec);
    highCrossoverHighPass.prepare(spec);
    
    lowCrossoverLowPass.setType(juce::dsp::LinkwitzRileyFilterType::lowpass);
    lowCrossoverHighPass.setType(juce::dsp::LinkwitzRileyFilterType::highpass);
    highCrossoverLowPass.setType(juce::dsp::LinkwitzRileyFilterType::lowpass);
    highCrossoverHighPass.setType(juce::dsp::LinkwitzRileyFilterType::highpass);
    
    //in questo momento le frequenze vengono aggiornate dai parametri
    updateCrossoverFreq();
    
    lowBuffer.setSize(spec.numChannels, osBlock);
    midBuffer.setSize(spec.numChannels, osBlock);
    highBuffer.setSize(spec.numChannels, osBlock);
    
    //meter
    meterInput.prepareToPlay  (sampleRate);
    meterOutput.prepareToPlay (sampleRate);
    
    //oversample
    m_Oversampler.reset();
    m_Oversampler.initProcessing(samplesPerBlock);
    setLatencySamples ((int) std::ceil (m_Oversampler.getLatencyInSamples()));
    
    //gain knob
    smoothInput.reset(sampleRate, 0.025f);
    smoothOutput.reset(sampleRate, 0.025f);
    smoothOutput.setCurrentAndTargetValue(1.0f);
    smoothInput.setCurrentAndTargetValue(1.0f);
    
    //transient
    transientShaper_low.prepareToPlay(osRate, osBlock);
    transientShaper_mid.prepareToPlay(osRate, osBlock);
    transientShaper_high.prepareToPlay(osRate, osBlock);
    
    synchAllParameters();
    
    spectrum.prepareToPlay(sampleRate);
}

void Primo_distoAudioProcessor::releaseResources()
{

}

void Primo_distoAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto numCh  = buffer.getNumChannels();
    auto numSample = buffer.getNumSamples();
    
    //safe mono-in
    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());
    
    //gain in knob
    smoothInput.applyGain(buffer, numSample);
    
    //meterINPUT
    meterInput.processBlock(buffer);
    
    //sampleUp
    auto block =  juce::dsp::AudioBlock<float>(buffer);
    auto upBlock = m_Oversampler.processSamplesUp(block);
    const int numSampleUp = (int) upBlock.getNumSamples();
    
    //aggiorno i valori dei filtri
    updateCrossoverFreq();
    
    //divide il segnae in 3 bande
    splitBand(numSampleUp, upBlock, numCh);
    
    
    //processi sulle singole bande
    processBand(lowBuffer, numSampleUp, transientShaper_low, distorsione_low, numCh, transientCircuitState_low, driveCircuitState_low, moduleOrder); //banda bassa
    processBand(midBuffer, numSampleUp, transientShaper_mid, distorsione_mid, numCh, transientCircuitState_mid, driveCircuitState_mid, moduleOrder); //banda media
    processBand(highBuffer, numSampleUp, transientShaper_high, distorsione_high, numCh, transientCircuitState_high, driveCircuitState_high, moduleOrder); //banda alta

    //risommo il segnale delle 3 bande
    sumBand(numSampleUp, upBlock, numCh);
    
    //downsample
    m_Oversampler.processSamplesDown (block);
    
    //spettro
    spectrum.pushBlock(buffer);
    
    //gain out knob
    smoothOutput.applyGain(buffer, numSample);
    
    //meterOut
    meterOutput.processBlock(buffer);
    
}

void Primo_distoAudioProcessor::splitBand(const int numSampleUp, juce::dsp::AudioBlock<float>& upBlock,const int numCh)
{
        for(int ch = 0; ch < numCh; ++ch)
        {
            lowBuffer.copyFrom(ch, 0, upBlock.getChannelPointer((size_t) ch), numSampleUp);
            midBuffer.copyFrom(ch, 0, upBlock.getChannelPointer((size_t) ch), numSampleUp);
        }
    
        juce::dsp::AudioBlock<float> lowBlock (lowBuffer);
        juce::dsp::AudioBlock<float> midBlock (midBuffer);
    
        lowCrossoverLowPass.process (juce::dsp::ProcessContextReplacing<float>(lowBlock));
        lowCrossoverHighPass.process (juce::dsp::ProcessContextReplacing<float>(midBlock));
    
        //secondo split
    
        for (int ch = 0; ch < numCh; ++ch)
        {
            highBuffer.copyFrom( ch, 0, midBuffer, ch, 0, numSampleUp);
        }
    
        juce::dsp::AudioBlock<float> highBlock (highBuffer);
    
        highCrossoverLowPass.process (juce::dsp::ProcessContextReplacing<float>(midBlock));
        highCrossoverHighPass.process (juce::dsp::ProcessContextReplacing<float>(highBlock));
}

void Primo_distoAudioProcessor::sumBand(const int numSampleUp, juce::dsp::AudioBlock<float>& upBlock, const int numCh)
{
        upBlock.clear(); // Pulisce il buffer di output
        for (size_t ch = 0; ch < (size_t)numCh; ++ch)
        {
            auto* dest = upBlock.getChannelPointer (ch);
            const auto* srcL = lowBuffer.getReadPointer (static_cast<int>(ch));
            const auto* srcM = midBuffer.getReadPointer (static_cast<int>(ch));
            const auto* srcH = highBuffer.getReadPointer (static_cast<int>(ch));
    
            for (int smp = 0; smp < numSampleUp; ++smp)
            {
                dest[smp] = srcL[smp] + srcM[smp] + srcH[smp];
            }
        }
}

void Primo_distoAudioProcessor::processBand(juce::AudioBuffer<float>& band, int numSamples, Transient_Shaper& tranShape, Distorsion_P& distoP, int numCh, bool transientOn, bool distoON, juce::Atomic<size_t>& moduleOrder)
{
    auto* l = band.getWritePointer(0);
    auto* r = numCh > 1 ? band.getWritePointer(1) : nullptr; // controllo sempre che il canale destro esista
    
    for(int i = 0; i < numSamples; ++i)
    {
        float det = std::abs(l[i]);
        if(r)
        {
            det = std::max(det, std::abs(r[i]));
        }
        
        tranShape.processBlock(det); //analisi del transient shaper
        
        float gainMod = tranShape.getGainValue();
        
        //lambda per processare transiente
        auto doTransient = [&]
        {
            if(transientOn)
            {
                l[i] *= gainMod;
                if(r)
                {
                    r[i] *= gainMod;
                }
            }
        };
        //lambda per processare distorsione
        auto doDisto = [&]
        {
            if(distoON)
            {
                distoP.processBlock(l[i]);
                if(r)
                {
                    distoP.processBlock(r[i]);
                }
            }
        };
        
        if(moduleOrder.get() == 0)
        {
            doTransient();
            doDisto();
        } else if(moduleOrder.get() == 1) {
            doDisto();
            doTransient();
        }
    }
}

void Primo_distoAudioProcessor::parameterChanged(const String& paramID, float newValue)
{
    
    
    if(paramID == Parameters::nameDriveLow)
    {
        /*
         il valore di driveamount si deve aggirare da 0 a 5. Il valore che ricevo dal parametro è una percentuale.
         quello che ho bisogno di fare prima di poter mettere il valore all'interno di DriveAmount è rimapparlo in modo
         che sia espresso da 0 a 5. Passaggio fondamentale aggiungerei.
         Per farlo prendo ogni valore del parametro (che vanno da 0 a 100) e lo moltiplico per 0.05
         Dopodichè sommo + 1 in modo da non avere dei valori di driveamount < 1
        */
        distorsione_low.write_DriveAmount(newValue * 0.05f);
    }
    
    if(paramID == Parameters::nameDriveMid)
    {
        distorsione_mid.write_DriveAmount(newValue * 0.05f);
    }
    
    if(paramID == Parameters::nameDriveHigh)
    {
        distorsione_high.write_DriveAmount(newValue * 0.05f);
    }
    
    if(paramID == Parameters::nameMode)
    {
        distorsione_low.writeDistType(newValue);
        distorsione_mid.writeDistType(newValue);
        distorsione_high.writeDistType(newValue);
    }
    
    if(paramID == Parameters::nameAttackLow)
    {
        transientShaper_low.writeAttackKnob(newValue);
    }
    if(paramID == Parameters::nameAttackMid)
    {
        transientShaper_mid.writeAttackKnob(newValue);
    }
    if(paramID == Parameters::nameAttackHigh)
    {
        transientShaper_high.writeAttackKnob(newValue);
    }
    
    if(paramID == Parameters::nameSustainLow)
    {
        transientShaper_low.writeSustainKnob(newValue);
    }
    if(paramID == Parameters::nameSustainMid)
    {
        transientShaper_mid.writeSustainKnob(newValue);
    }
    if(paramID == Parameters::nameSustainHigh)
    {
        transientShaper_high.writeSustainKnob(newValue);
    }
    
    if(paramID == Parameters::nameDriveBypassLow)
    {
        driveCircuitState_low = newValue;
    }
    
    if(paramID == Parameters::nameDriveBypassMid)
    {
        driveCircuitState_mid = newValue;
    }
    
    if(paramID == Parameters::nameDriveBypassHigh)
    {
        driveCircuitState_high = newValue;
    }
    
    if(paramID == Parameters::nameTransientBypassLow)
    {
        transientCircuitState_low = newValue;
    }
    
    if(paramID == Parameters::nameTransientBypassMid)
    {
        transientCircuitState_mid = newValue;
    }
    
    if(paramID == Parameters::nameTransientBypassHigh)
    {
        transientCircuitState_high = newValue;
    }
    
    if(paramID == Parameters::nameOrder)
    {
        updateModuleOrder(newValue);
    }
    
    if(paramID == Parameters::nameGainIn)
    {
        smoothInput.setTargetValue(juce::Decibels::decibelsToGain(newValue));
    }
    if(paramID == Parameters::nameGainOut)
    {
        smoothOutput.setTargetValue(juce::Decibels::decibelsToGain(newValue));
    }
    if(paramID == Parameters::nameFreqCrossLow)
    {
        if(newValue * Parameters::crossMinRatio < highFreq.get())
        {
            lowFreq.set(newValue);
        }

    }
    if(paramID == Parameters::nameFreqCrossMid)
    {
        if(newValue > lowFreq.get() * Parameters::crossMinRatio)
        {
            highFreq.set(newValue);
        }

    }
    
    
}

void Primo_distoAudioProcessor::synchAllParameters()
{
    auto get = [this] (const juce::String& id)
    {
        return parameters.getRawParameterValue(id)->load();
    };

    parameterChanged(Parameters::nameDriveLow,              get(Parameters::nameDriveLow));
    parameterChanged(Parameters::nameDriveMid,              get(Parameters::nameDriveMid));
    parameterChanged(Parameters::nameDriveHigh,             get(Parameters::nameDriveHigh));
    
    parameterChanged(Parameters::nameMode,                  get(Parameters::nameMode));
    
    parameterChanged(Parameters::nameAttackLow,             get(Parameters::nameAttackLow));
    parameterChanged(Parameters::nameAttackMid,             get(Parameters::nameAttackMid));
    parameterChanged(Parameters::nameAttackHigh,            get(Parameters::nameAttackHigh));
    
    parameterChanged(Parameters::nameSustainLow,            get(Parameters::nameSustainLow));
    parameterChanged(Parameters::nameSustainMid,            get(Parameters::nameSustainMid));
    parameterChanged(Parameters::nameSustainHigh,           get(Parameters::nameSustainHigh));
    

    parameterChanged(Parameters::nameDriveBypassLow,        get(Parameters::nameDriveBypassLow));
    parameterChanged(Parameters::nameDriveBypassMid,        get(Parameters::nameDriveBypassMid));
    parameterChanged(Parameters::nameDriveBypassHigh,       get(Parameters::nameDriveBypassHigh));
    
    parameterChanged(Parameters::nameTransientBypassLow,    get(Parameters::nameTransientBypassLow));
    parameterChanged(Parameters::nameTransientBypassMid,    get(Parameters::nameTransientBypassMid));
    parameterChanged(Parameters::nameTransientBypassHigh,   get(Parameters::nameTransientBypassHigh));
    
    parameterChanged(Parameters::nameFreqCrossLow,          get(Parameters::nameFreqCrossLow));
    parameterChanged(Parameters::nameFreqCrossMid,          get(Parameters::nameFreqCrossMid));
    
    parameterChanged(Parameters::nameGainIn,                get(Parameters::nameGainIn));
    parameterChanged(Parameters::nameGainOut,               get(Parameters::nameGainOut));
    
    parameterChanged(Parameters::nameOrder,                 get(Parameters::nameOrder));
    
}

MeterPersonale::MeteringDsp& Primo_distoAudioProcessor::linkMeter(int meterNumber)
{
    switch (meterNumber) {
        case 0:
            return meterInput;
            break;
        case 1:
            return meterOutput;
        default:
            break;
    }
    return meterInput;
}


void Primo_distoAudioProcessor::updateModuleOrder(int orderChoice)
{
        // 0 = transientShaper -> distorsion
        // 1 = distorsion -> transientShaper
        
        moduleOrder.set(size_t(orderChoice));
}

void Primo_distoAudioProcessor::updateCrossoverFreq()
{
    lowCrossoverLowPass.setCutoffFrequency(lowFreq.get());
    lowCrossoverHighPass.setCutoffFrequency(lowFreq.get());
    
    highCrossoverLowPass.setCutoffFrequency(highFreq.get());
    highCrossoverHighPass.setCutoffFrequency(highFreq.get());
}


//==============================================================================

bool Primo_distoAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

juce::AudioProcessorEditor* Primo_distoAudioProcessor::createEditor()
{
    return new Primo_distoAudioProcessorEditor (*this, parameters);
}

//==============================================================================
void Primo_distoAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<XmlElement> xml (state.createXml());
    copyXmlToBinary(*xml, destData);
}

void Primo_distoAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<XmlElement> xmlState(getXmlFromBinary(data,sizeInBytes));
    if (xmlState.get() != nullptr)
    {
        if (xmlState -> hasTagName(parameters.state.getType()))
        {
            parameters.replaceState(ValueTree::fromXml(*xmlState));
        }
    }
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Primo_distoAudioProcessor();
}


