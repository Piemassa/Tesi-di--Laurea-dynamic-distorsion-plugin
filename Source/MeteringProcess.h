#pragma once

#include <JuceHeader.h>

namespace MeterPersonale {

class MeteringDsp
{
public:
    
    MeteringDsp();
    ~MeteringDsp();

    void prepareToPlay (double newSampleRate);

    // AUDIO solo lettura del buffer
    void processBlock (const juce::AudioBuffer<float>& buffer);

    // GUI (valori lineari)
    float getRms (int channel) const;
    float fetchPeak (int channel);
    
    
private:
    
    static constexpr float rmsWindowSeconds = 0.3f;

    std::array<std::atomic<float>, 2>    peak, rms;
    std::array<float, 2>                 meanSquare { 0.0f, 0.0f };
    double sampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeteringDsp)
};


}



// i valori a cui si accede da questa classe sono sempre in dB
