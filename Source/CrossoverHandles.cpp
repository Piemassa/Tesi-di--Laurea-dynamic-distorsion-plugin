#include "CrossoverHandles.h"


CrossoverHandles::CrossoverHandles (SpectrumAnalyzer& a, juce::AudioProcessorValueTreeState& apvts) : analyzer (a)
{
    const juce::String ids[2] = { Parameters::nameFreqCrossLow, Parameters::nameFreqCrossMid };

    for (int i = 0; i < 2; ++i)
    {
        handles[i].param = apvts.getParameter (ids[i]);
        jassert (handles[i].param != nullptr);

        handles[i].attachment = std::make_unique<juce::ParameterAttachment> (
            *handles[i].param,
            [this, i] (float v) { handles[i].freq = v; repaint(); });

        handles[i].attachment->sendInitialUpdate();
    }

    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
}

bool CrossoverHandles::hitTest(int x, int y)
{
    juce::ignoreUnused (y);
    return indexAt ((float) x) >= 0;
}

void CrossoverHandles::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    for (int i = 0; i < 2; ++i)
    {
        const float x      = xForFreq (handles[i].freq);
        const float cy     = b.getCentreY();
        const bool  active = (i == hovered || i == dragging);
        const float r      = active ? dotRadiusActive : dotRadius;

        // LINEA PALLINO
        g.setColour (lineColour.withAlpha (active ? lineAlphaActive : lineAlpha));
        g.fillRect (x - lineThickness * 0.5f, b.getY(), lineThickness, b.getHeight());

        // PALLINO
        g.setColour (dotColour);
        g.fillEllipse (x - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (borderColour.withAlpha (0.9f));
        g.drawEllipse (x - r, cy - r, r * 2.0f, r * 2.0f, dotBorderWidth);

        if (active)
        {
            auto box = juce::Rectangle<float> (70.0f, 16.0f)
                           .withCentre ({ x, cy - 22.0f })
                           .constrainedWithin (b);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.fillRoundedRectangle (box, 4.0f);
            g.setColour (juce::Colours::white);
            g.setFont (juce::FontOptions (12.0f));
            g.drawText (formatFreq (handles[i].freq), box.toNearestInt(), juce::Justification::centred);
        }
    }
}

void CrossoverHandles::mouseMove(const juce::MouseEvent& e)
{
    const int h = indexAt (e.position.x);
    if(h != hovered)
    {
        hovered = h;
        repaint();
    }
}

void CrossoverHandles::mouseExit(const juce::MouseEvent&)
{
    hovered = -1;
    repaint();
}

void CrossoverHandles::mouseDown(const juce::MouseEvent& e)
{
    dragging = indexAt(e.position.x);
    if(dragging >= 0)
    {
        handles[dragging].attachment->beginGesture();
    }
}

void CrossoverHandles::mouseDrag(const juce::MouseEvent& e)
{
    {
        if (dragging < 0)
            return;

        handles[dragging].attachment->setValueAsPartOfGesture (
            constrained (dragging, freqForX (e.position.x)));
    }
    
}

void CrossoverHandles::mouseUp(const juce::MouseEvent&)
{
    if(dragging >= 0)
    {
        handles[dragging].attachment->endGesture();
    }
    dragging = -1;
    repaint();
}

void CrossoverHandles::mouseDoubleClick(const juce::MouseEvent &e)
{
    const int i = indexAt (e.position.x);
    if (i < 0) return;

    auto* p = handles[i].param;
    const float def = p->convertFrom0to1 (p->getDefaultValue());
    handles[i].attachment->setValueAsCompleteGesture (constrained (i, def));
}

float CrossoverHandles::xForFreq(float f) const
{
    const auto  b      = getLocalBounds().toFloat();
    const float logMin = std::log10 (20.0f);
    const float logMax = std::log10 ((float) analyzer.getSampleRate() * 0.5f);
    return b.getX() + (std::log10 (juce::jmax (20.0f, f)) - logMin) / (logMax - logMin) * b.getWidth();
}

float CrossoverHandles::freqForX(float x) const
{
    const auto  b      = getLocalBounds().toFloat();
    const float logMin = std::log10 (20.0f);
    const float logMax = std::log10 ((float) analyzer.getSampleRate() * 0.5f);
    const float t      = juce::jlimit (0.0f, 1.0f, (x - b.getX()) / b.getWidth());
    return std::pow (10.0f, logMin + t * (logMax - logMin));
}

int CrossoverHandles::indexAt(float x) const
{
    int   best = -1;
    float bestDist = 10.0f;                     // raggio di presa in pixel

    for (int i = 0; i < 2; ++i)
    {
        const float d = std::abs (x - xForFreq (handles[i].freq));
        if (d < bestDist) { bestDist = d; best = i; }
    }
    return best;
}

float CrossoverHandles::currentFreq(int i) const
{
    auto* p = handles[i].param;
    
    return p->convertFrom0to1(p->getValue());
}

float CrossoverHandles::constrained(int indx, float f) const
{
    const float ratio = Parameters::crossMinRatio;
    
    if(indx == 0)
    {
        const float maxLow = currentFreq (1) / ratio;
        return juce::jlimit (20.0f, juce::jmax (20.0f, maxLow), f);
        
    }
    
    const float minMid = currentFreq (0) * ratio;
    return juce::jlimit (juce::jmin (minMid, 20000.0f), 20000.0f, f);
    
}

float CrossoverHandles::shownFreq (int i) const
{
    const float low = handles[0].freq;
    return i == 0 ? low
                  : juce::jmax (handles[1].freq, low * Parameters::crossMinRatio);
}
