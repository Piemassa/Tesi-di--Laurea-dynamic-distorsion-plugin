#include "SpectrumAnalyzer.h"


SpectrumAnalyzer::SpectrumAnalyzer()
{
    levels.fill(floorDb);
}

void SpectrumAnalyzer::prepareToPlay(double newSampleRate)
{
    sampleRate.store(newSampleRate);
}

void SpectrumAnalyzer::pushBlock(const juce::AudioBuffer<float> &buffer)
{
    const int numCh = buffer.getNumChannels();
    
    const int n = juce::jmin(buffer.getNumSamples(), abstractFifo.getFreeSpace());
    
    if(numCh == 0 || n <= 0)
    {
        return;
    }
    
    int s1,z1,s2,z2;
    abstractFifo.prepareToWrite(n, s1, z1, s2, z2);
    
    
    int src = 0;
    auto copyRegion = [&] (int start, int size) //labda è molto più efficente di una funzione in questo caso
    {
        for (int i = 0; i < size; ++i, ++src)
        {
            float sum = 0.0f;
            for (int c = 0; c < numCh; ++c) //ciclo sui canali
            {
                sum += buffer.getReadPointer(c)[src];
            }
            fifoBuffer[(size_t) (start + i)] = sum / (float) numCh; //mono
        }
    };
    
    copyRegion(s1, z1);
    copyRegion(s2, z2);
    
    abstractFifo.finishedWrite(n);
}

void SpectrumAnalyzer::update()
{
    const int ready = abstractFifo.getNumReady();
    
    //se non c'è niente da leggere lo spettro scende piano
    if(ready == 0)
    {
        for(auto& l : levels)
        {
            l = juce::jmax(floorDb, l - 2.0f);
        }
        return;
    }
        
    int s1,z1,s2,z2;
    
    abstractFifo.prepareToRead(ready, s1, z1, s2, z2);
    
    auto consume = [this] (int start, int size)
    {
        for(int i = 0; i < size; ++i)
        {
            ring[(size_t) writePos] = fifoBuffer[(size_t) start + i];
            writePos = (writePos + 1) % fftSize;
        }
    };
    
    consume(s1,z1);
    consume(s2,z2);
    
    abstractFifo.finishedRead(ready);
    
    // ultimi fftSize campioni in ordine cronologico
    for (int i = 0; i < fftSize; ++i)
        fftData[(size_t) i] = ring[(size_t) ((writePos + i) & (fftSize - 1))];
    std::fill (fftData.begin() + fftSize, fftData.end(), 0.0f);

    window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    const float norm  = (float) fftSize * 0.25f;    // 0 dBFS sinusoidale -> ~0 dB (finestra Hann)
    const float binW  = (float) sampleRate.load() / (float) fftSize;

    levels[0] = floorDb;
    for (int i = 1; i < numBins; ++i)
    {
        float db = juce::Decibels::gainToDecibels (fftData[(size_t) i] / norm, floorDb);
        db += tiltDbPerOct * std::log2 ((float) i * binW / 1000.0f);

        const float coef = (db > levels[(size_t) i]) ? 0.6f : 0.12f;   // attacco veloce, rilascio lento
        levels[(size_t) i] += coef * (db - levels[(size_t) i]);
    }
        
}

// livello (dB) tra due frequenze: interpola se i bin sono radi, prende il massimo se sono fitti
float SpectrumAnalyzer::getLevelDb(float fLow, float fHigh) const
{
    const float binW = (float) sampleRate.load() / (float) fftSize;
    const float bLow  = fLow / binW;
    const float bHigh  = fHigh / binW;

    if (bHigh - bLow <= 1.0f)
    {
        const float b = 0.5f * (bLow + bHigh);
        const int   i = juce::jlimit (0, numBins - 2, (int) b);
        return juce::jmap (juce::jlimit (0.0f, 1.0f, b - (float) i),
                           levels[(size_t) i], levels[(size_t) i + 1]);
    }

    const int i0 = juce::jlimit (0, numBins - 1, (int) std::floor (bLow));
    const int i1 = juce::jlimit (0, numBins - 1, (int) std::ceil  (bHigh));
    float m = floorDb;
    for (int i = i0; i <= i1; ++i)
        m = juce::jmax (m, levels[(size_t) i]);
    return m;
}

const std::array<float, SpectrumAnalyzer::numBins>& SpectrumAnalyzer::getLevels() const
{
    return levels;
}

double SpectrumAnalyzer::getSampleRate() const
{
    return sampleRate.load();
}
