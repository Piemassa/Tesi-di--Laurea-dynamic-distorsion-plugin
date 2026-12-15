#include "MeteringProcess.h"


MeterPersonale::MeteringDsp::MeteringDsp()
{
    for (auto& v : peak) v.store (0.0f);
    for (auto& v : rms)  v.store (0.0f);
}
MeterPersonale::MeteringDsp::~MeteringDsp()
{
    
}

void MeterPersonale::MeteringDsp::prepareToPlay(double newSampleRate)
{
    sampleRate = newSampleRate;
    meanSquare = { 0.0f, 0.0f };
    for (auto& v : peak) v.store (0.0f);
    for (auto& v : rms)  v.store (0.0f);
    
}

void MeterPersonale::MeteringDsp::processBlock(const AudioBuffer<float>& buffer)
{
    
    const int n     = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (n == 0 || numCh == 0)
        return;

    // coefficiente
    const float coef = std::exp (-(float) n / ((float) sampleRate * rmsWindowSeconds));

    for (int c = 0; c < 2; ++c)
    {
        const float* data = buffer.getReadPointer (juce::jmin (c, numCh - 1));   // mono: duplica

        float blockPeak = 0.0f, sumSq = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float s = data[i];
            blockPeak = juce::jmax (blockPeak, std::abs (s));
            sumSq    += s * s;
        }

        meanSquare[(size_t) c] = coef * meanSquare[(size_t) c] + (1.0f - coef) * (sumSq / (float) n);
        rms[(size_t) c].store (std::sqrt (meanSquare[(size_t) c]));

        // massimo accumulato finché la GUI non lo legge
        float old = peak[(size_t) c].load();
        while (blockPeak > old && ! peak[(size_t) c].compare_exchange_weak (old, blockPeak)) {}
    }
 
}

float MeterPersonale::MeteringDsp::getRms (int channel) const
{
    return rms[(size_t) juce::jlimit (0, 1, channel)].load();
}

float MeterPersonale::MeteringDsp::fetchPeak (int channel)
{
    return peak[(size_t) juce::jlimit (0, 1, channel)].exchange (0.0f);
}
