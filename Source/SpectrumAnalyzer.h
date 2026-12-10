#pragma once
#include <JuceHeader.h>
#include "ExtraDef.h"

class SpectrumAnalyzer
{
    public:
        
        static constexpr int   fftOrder = 13;              // 2^13 = 8192 punti
        static constexpr int   fftSize  = 1 << fftOrder;
        static constexpr int   numBins  = fftSize / 2;     // bin utili (fino a Nyquist)
        static constexpr int   fifoSize = 16384;           // capienza della FIFO
        static constexpr float floorDb  = -100.0f;         // "silenzio" nel grafico
        static constexpr float tiltDbPerOct = 4.5f;        //tilt della curva
        
        SpectrumAnalyzer();
    
        void prepareToPlay(double newSampleRate);
    
        void pushBlock(const juce::AudioBuffer<float>& buffer); //mi serve per pushare il blocco dal processor all buffer circolare
        
        void update(); //viene usato lato gui per leggere i valori
    
        float getLevelDb (float fLow, float fHigh) const;
    
        const std::array<float, numBins>& getLevels() const;
        
        double getSampleRate() const;
    
    
    private:
    
        juce::dsp::FFT fft { fftOrder };
        juce::dsp::WindowingFunction<float> window { (size_t) fftSize,  juce::dsp::WindowingFunction<float>::hann };
    
        //array circolare
        juce::AbstractFifo abstractFifo { fifoSize }; //ricordati che abstract fifo contiene solo dove scrivere e dove leggere
    
        std::array<float,(size_t)fifoSize>          fifoBuffer;
        std::array<float,(size_t)fftSize>           ring;
        std::array<float,(size_t)fftSize * 2>       fftData;
        std::array<float,(size_t)numBins>           levels;
        int writePos = 0;
        std::atomic<double> sampleRate { 44100.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectrumAnalyzer)
        
};
