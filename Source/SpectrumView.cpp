#include "SpectrumView.h"

SpectrumView::SpectrumView (SpectrumAnalyzer& a, juce::Colour c) : analyzer (a), colour (c)
{
    setInterceptsMouseClicks (false, false);
    points.reserve (2048);
    startTimerHz (30);
}

SpectrumView::~SpectrumView()
{
    stopTimer();
}

void SpectrumView::resized()
{
    rebuildBinToX();
}

void SpectrumView::paint(juce::Graphics& g)
{
    if (binToX.empty())
        return;

    const auto b = getLocalBounds().toFloat();
    const auto& levels = analyzer.getLevels();
    const float minDB = Parameters::minDBVisualizer;
    const float maxDB = Parameters::maxDBVisualizer;

    // un punto per pixel: in ogni colonna si tiene il livello massimo
    points.clear();
    points.emplace_back (b.getX(), b.getBottom());
    float lastX = -1000.0f;

    for (size_t i = firstBin; i < levels.size(); ++i)
    {
        const float db = juce::jlimit (minDB, maxDB, levels[i]);
        const float y  = juce::jmap (DBWarp (db), minDB, maxDB, b.getBottom(), b.getY());
        const float x  = binToX[i];

        if (x - lastX < 1.0f)
        {
            points.back().y = juce::jmin (points.back().y, y);   // y minore = livello maggiore
            continue;
        }
        points.emplace_back (x, y);
        lastX = x;
    }

    if (points.size() < 3)
        return;

    juce::Path path;
    path.startNewSubPath (points[0]);

    for (size_t i = 1; i < points.size(); ++i)
    {
        if (i == 1 || i == points.size() - 1)
            path.lineTo (points[i]);
        else
            path.quadraticTo (points[i - 1], { (points[i - 1].x + points[i].x) * 0.5f, (points[i - 1].y + points[i].y) * 0.5f });
    }

    g.setColour (colour.brighter());
    g.strokePath (path, juce::PathStrokeType (2.0f));

    path.lineTo (points.back().x, b.getBottom());
    path.lineTo (b.getX(), b.getBottom());
    path.closeSubPath();

    g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.6f), 0.0f, b.getY(), colour.withAlpha (0.0f), 0.0f, b.getBottom(), false));
    
    g.fillPath (path);
}

void SpectrumView::timerCallback()
{
    analyzer.update();

    if (analyzer.getSampleRate() != lastSampleRate)     // sample rate cambiato
        rebuildBinToX();

    repaint();
}

void SpectrumView::rebuildBinToX()
{
    const auto b = getLocalBounds().toFloat();
    const double sr = analyzer.getSampleRate();

    if (b.getWidth() <= 0.0f || sr <= 0.0)
    {
        binToX.clear();
        return;
    }

    lastSampleRate = sr;

    const float minF   = 20.0f;
    const float nyq    = (float) (sr * 0.5);
    const float logMin = std::log10 (minF);
    const float logMax = std::log10 (nyq);
    const float binW   = (float) sr / (float) SpectrumAnalyzer::fftSize;

    firstBin = (size_t) std::ceil (minF / binW);
    binToX.resize ((size_t) SpectrumAnalyzer::numBins);

    for (size_t i = 0; i < binToX.size(); ++i)
    {
        const float f = juce::jmax (minF, (float) i * binW);
        binToX[i] = b.getX() + (std::log10 (f) - logMin) / (logMax - logMin) * b.getWidth();
    }
}
