#include "VerticalMeter.h"

VerticalMeter::VerticalMeter (MeterPersonale::MeteringDsp& s) : source (s)
{
    startTimerHz (fps);
}

VerticalMeter::~VerticalMeter()
{
    stopTimer();
}

float VerticalMeter::dbToY (float db, juce::Rectangle<float> r) const
{
    return juce::jmap (juce::jlimit (minDb, maxDb, db), minDb, maxDb, r.getBottom(), r.getY());
}

void VerticalMeter::timerCallback()
{
    constexpr float dt = 1.0f / (float) fps;

    for (int i = 0; i < 2; ++i)
    {
        auto& c = ch[(size_t) i];

        const float pk  = juce::Decibels::gainToDecibels (source.fetchPeak (i), minDb);
        const float rms = juce::Decibels::gainToDecibels (source.getRms (i),   minDb);

        c.rmsDb  = rms;
        c.peakDb = (pk > c.peakDb) ? pk : juce::jmax (pk, c.peakDb - 30.0f * dt);   // cade a 30 dB/s

        if (pk >= c.holdDb)      { c.holdDb = pk; c.holdLeft = holdFrames; }
        else if (c.holdLeft > 0) { --c.holdLeft; }
        else                     { c.holdDb = juce::jmax (minDb, c.holdDb - 20.0f * dt); }

        if (pk >= 0.0f)
            clipped = true;
    }

    repaint();
}

void VerticalMeter::mouseDown (const juce::MouseEvent&)
{
    clipped = false;
    for (auto& c : ch) { c.holdDb = minDb; c.holdLeft = 0; }
}

void VerticalMeter::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    auto readout = area.removeFromTop (16.0f);
    area.removeFromTop (3.0f);

    // gradiente scala db
    auto pos = [] (float db) { return (maxDb - db) / (maxDb - minDb); };

    juce::ColourGradient grad (juce::Colour (0xffe53935), 0.0f, area.getY(),
                               juce::Colour (0xff2e7d32), 0.0f, area.getBottom(), false);
    grad.addColour (pos (0.0f),   juce::Colour (0xffe53935));
    grad.addColour (pos (-9.0f),  juce::Colour (0xffe6d94a));
    grad.addColour (pos (-24.0f), juce::Colours::yellowgreen);

    // sfondo
    g.setColour (juce::Colour (0xff0f1114));
    g.fillRoundedRectangle (area, 2.0f);

    // rientro barra
    const float inset = 6.0f;                                   // stacco ai lati
    const float gap   = 20.0f;                                   // stacco tra le due barre
    const auto  inner = area.reduced (inset, 0.0f);
    const float barW  = (inner.getWidth() - gap) * 0.5f;

    std::array<juce::Rectangle<float>, 2> bars {
        juce::Rectangle<float> (inner.getX(),                 inner.getY(), barW, inner.getHeight()),
        juce::Rectangle<float> (inner.getRight() - barW,      inner.getY(), barW, inner.getHeight())
    };

    // linee e numeri sbarra
    const float dbMarks[] = { 0.0f, -6.0f, -12.0f, -24.0f, -36.0f, -48.0f };

    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));

    for (float db : dbMarks)
    {
        const float y = dbToY (db, area);

        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawHorizontalLine ((int) y, area.getX(), area.getRight());

        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.drawText (juce::String ((int) db),
                    juce::Rectangle<float> (area.getCentreX() - 14.0f, y - 6.0f, 28.0f, 12.0f),
                    juce::Justification::centred);
    }

    // barre
    for (int i = 0; i < 2; ++i)
    {
        const auto& c   = ch[(size_t) i];
        const auto& bar = bars[(size_t) i];

        // picco: tenue
        g.setGradientFill (grad);
        g.setOpacity (0.30f);
        g.fillRect (bar.withTop (dbToY (c.peakDb, bar)));

        // RMS: pieno, sovrapposto
        g.setGradientFill (grad);
        g.fillRect (bar.withTop (dbToY (c.rmsDb, bar)));

        // peak hold: colore del gradiente al livello raggiunto
        if (c.holdDb > minDb + 1.0f)
        {
            const float t = juce::jlimit (0.0f, 1.0f, (maxDb - c.holdDb) / (maxDb - minDb));
            g.setColour (grad.getColourAtPosition ((double) t));
            g.fillRect (bar.getX(), dbToY (c.holdDb, bar) - 1.0f, bar.getWidth(), 2.0f);
        }
    }

    // peak hold
    const float maxHold = juce::jmax (ch[0].holdDb, ch[1].holdDb);

    g.setColour (clipped ? juce::Colour (0xffc62828) : juce::Colour (0xff0f1114));
    g.fillRoundedRectangle (readout, 3.0f);
    g.setColour (clipped ? juce::Colours::white : juce::Colour (0xffc8c8d0));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (maxHold <= minDb + 0.1f ? juce::String ("-inf") : juce::String (maxHold, 1),
                readout, juce::Justification::centred);
}
