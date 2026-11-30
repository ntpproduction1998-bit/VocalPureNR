#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../dsp/VocalNoiseReducer.h"
#include "StudioLookAndFeel.h"
#include "Localization.h"

namespace vocalpure
{

class LevelMeters : public juce::Component
{
public:
    explicit LevelMeters(VocalNoiseReducer& engine)
        : dsp(engine)
    {
    }

    void setStrings(const UIStrings& newStrings)
    {
        strings = newStrings;
        repaint();
    }

    void updateData()
    {
        const float rawInL = dsp.getInputLevelL();
        const float rawInR = dsp.getInputLevelR();
        const float rawOutL = dsp.getOutputLevelL();
        const float rawOutR = dsp.getOutputLevelR();
        const float rawNr = dsp.getNoiseReductionDb();

        inL = std::max(rawInL, inL * 0.86f);
        inR = std::max(rawInR, inR * 0.86f);
        outL = std::max(rawOutL, outL * 0.86f);
        outR = std::max(rawOutR, outR * 0.86f);
        nrDb = 0.72f * nrDb + 0.28f * rawNr;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        g.setColour(Palette::panelBg);
        g.fillRoundedRectangle(bounds, 10.0f);
        g.setColour(Palette::panelBorder);
        g.drawRoundedRectangle(bounds.reduced(0.5f), 10.0f, 1.0f);

        const auto inner = bounds.reduced(10.0f, 10.0f);
        const float colWidth = inner.getWidth() / 3.0f;

        auto drawStereoBar = [&](juce::Rectangle<float> col, float peakL, float peakR,
                                 const juce::String& label, juce::Colour barCol)
        {
            g.setColour(Palette::textMuted);
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.drawText(label, col.removeFromTop(16.0f), juce::Justification::centred, false);

            const float dbMax = std::max(juce::Decibels::gainToDecibels(std::max(peakL, peakR), -60.0f), -60.0f);
            g.setColour(Palette::textPrimary);
            g.setFont(juce::FontOptions(10.5f));
            g.drawText(dbMax <= -59.5f ? "-inf" : juce::String(dbMax, 1),
                       col.removeFromBottom(16.0f), juce::Justification::centred, false);

            col = col.reduced(6.0f, 4.0f);
            const float halfW = (col.getWidth() - 3.0f) * 0.5f;

            auto drawSingle = [&](juce::Rectangle<float> r, float lin)
            {
                g.setColour(Palette::trackDark);
                g.fillRoundedRectangle(r, 3.0f);

                const float db = juce::jlimit(-60.0f, 0.0f, juce::Decibels::gainToDecibels(lin, -60.0f));
                const float norm = juce::jmap(db, -60.0f, 0.0f, 0.0f, 1.0f);
                const float fillH = r.getHeight() * norm;
                if (fillH > 1.0f)
                {
                    auto fillRect = r.withTop(r.getBottom() - fillH);
                    g.setColour(lin > 0.98f ? Palette::accentRed : barCol);
                    g.fillRoundedRectangle(fillRect, 3.0f);
                }
            };

            drawSingle(col.withWidth(halfW), peakL);
            drawSingle(col.withLeft(col.getX() + halfW + 3.0f), peakR);
        };

        auto drawNrBar = [&](juce::Rectangle<float> col, float reductionDb, const juce::String& label)
        {
            g.setColour(Palette::textMuted);
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.drawText(label, col.removeFromTop(16.0f), juce::Justification::centred, false);

            g.setColour(Palette::accentAmber);
            g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
            g.drawText("-" + juce::String(reductionDb, 1) + " dB",
                       col.removeFromBottom(16.0f), juce::Justification::centred, false);

            col = col.reduced(10.0f, 4.0f);
            g.setColour(Palette::trackDark);
            g.fillRoundedRectangle(col, 3.0f);

            const float norm = juce::jlimit(0.0f, 1.0f, reductionDb / 24.0f);
            const float fillH = col.getHeight() * norm;
            if (fillH > 1.0f)
            {
                g.setColour(Palette::accentAmber);
                g.fillRoundedRectangle(col.withHeight(fillH), 3.0f);
            }
        };

        drawStereoBar(inner.withWidth(colWidth), inL, inR, strings.meterIn, Palette::accentGreen);
        drawNrBar(inner.withX(inner.getX() + colWidth).withWidth(colWidth), nrDb, strings.meterNr);
        drawStereoBar(inner.withX(inner.getX() + colWidth * 2.0f).withWidth(colWidth), outL, outR, strings.meterOut, Palette::accentCyan);
    }

private:
    VocalNoiseReducer& dsp;
    UIStrings strings = getLocalizedStrings(true);
    float inL = 0.0f, inR = 0.0f, outL = 0.0f, outR = 0.0f, nrDb = 0.0f;
};

} // namespace vocalpure