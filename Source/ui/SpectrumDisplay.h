#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../dsp/VocalNoiseReducer.h"
#include "StudioLookAndFeel.h"
#include "Localization.h"
#include <array>
#include <cmath>

namespace vocalpure
{

class SpectrumDisplay : public juce::Component
{
public:
    explicit SpectrumDisplay(VocalNoiseReducer& engine)
        : dsp(engine)
    {
        preDb.fill(-96.0f);
        postDb.fill(-96.0f);
        noiseDb.fill(-96.0f);
    }

    void setStrings(const UIStrings& newStrings)
    {
        strings = newStrings;
        repaint();
    }

    void updateData()
    {
        dsp.copySpectrumData(preDb, postDb, noiseDb);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        g.setColour(Palette::panelBg);
        g.fillRoundedRectangle(bounds, 10.0f);
        g.setColour(Palette::panelBorder);
        g.drawRoundedRectangle(bounds.reduced(0.5f), 10.0f, 1.0f);

        const auto plotArea = bounds.reduced(38.0f, 28.0f).withTrimmedTop(8.0f);
        if (plotArea.getWidth() <= 20.0f || plotArea.getHeight() <= 20.0f)
            return;

        g.setFont(juce::FontOptions(10.5f));
        for (int db = 0; db >= -84; db -= 12)
        {
            const float normY = juce::jmap(static_cast<float>(db), 0.0f, -84.0f, 0.0f, 1.0f);
            const float y = plotArea.getY() + normY * plotArea.getHeight();

            g.setColour(Palette::panelBorder.withAlpha(db == 0 ? 0.8f : 0.45f));
            g.drawHorizontalLine(static_cast<int>(y), plotArea.getX(), plotArea.getRight());

            g.setColour(Palette::textMuted);
            g.drawText(juce::String(db) + " dB",
                       juce::Rectangle<float>(bounds.getX() + 4.0f, y - 7.0f, 32.0f, 14.0f),
                       juce::Justification::centredRight, false);
        }

        constexpr std::array<float, 9> gridFreqs { 50.0f, 100.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f, 8000.0f, 16000.0f };
        constexpr const char* gridLabels[9] = { "50", "100", "250", "500", "1k", "2k", "4k", "8k", "16k" };
        const float logMin = std::log10(20.0f);
        const float logMax = std::log10(20000.0f);

        for (size_t i = 0; i < gridFreqs.size(); ++i)
        {
            const float normX = (std::log10(gridFreqs[i]) - logMin) / (logMax - logMin);
            const float x = plotArea.getX() + normX * plotArea.getWidth();

            g.setColour(Palette::panelBorder.withAlpha(0.45f));
            g.drawVerticalLine(static_cast<int>(x), plotArea.getY(), plotArea.getBottom());

            g.setColour(Palette::textMuted);
            g.drawText(gridLabels[i],
                       juce::Rectangle<float>(x - 16.0f, plotArea.getBottom() + 3.0f, 32.0f, 14.0f),
                       juce::Justification::centred, false);
        }

        auto buildCurvePath = [&](const std::array<float, VocalNoiseReducer::kSpectrumBands>& data, bool closeFill)
        {
            juce::Path p;
            for (int b = 0; b < VocalNoiseReducer::kSpectrumBands; ++b)
            {
                const float normX = static_cast<float>(b) / static_cast<float>(VocalNoiseReducer::kSpectrumBands - 1);
                const float clampedDb = juce::jlimit(-84.0f, 0.0f, data[static_cast<size_t>(b)]);
                const float normY = juce::jmap(clampedDb, 0.0f, -84.0f, 0.0f, 1.0f);
                const float px = plotArea.getX() + normX * plotArea.getWidth();
                const float py = plotArea.getY() + normY * plotArea.getHeight();

                if (b == 0)
                    p.startNewSubPath(px, py);
                else
                    p.lineTo(px, py);
            }

            if (closeFill)
            {
                p.lineTo(plotArea.getRight(), plotArea.getBottom());
                p.lineTo(plotArea.getX(), plotArea.getBottom());
                p.closeSubPath();
            }
            return p;
        };

        auto preStroke = buildCurvePath(preDb, false);
        g.setColour(Palette::accentAmber.withAlpha(0.55f));
        g.strokePath(preStroke, juce::PathStrokeType(1.4f));

        auto postFill = buildCurvePath(postDb, true);
        juce::ColourGradient fillGrad(Palette::accentCyan.withAlpha(0.24f), 0.0f, plotArea.getY(),
                                      Palette::accentCyan.withAlpha(0.02f), 0.0f, plotArea.getBottom(), false);
        g.setGradientFill(fillGrad);
        g.fillPath(postFill);

        auto postStroke = buildCurvePath(postDb, false);
        g.setColour(Palette::accentCyan);
        g.strokePath(postStroke, juce::PathStrokeType(2.0f));

        auto noiseStroke = buildCurvePath(noiseDb, false);
        juce::Path dashedNoise;
        const float dashLengths[2] = { 5.0f, 4.0f };
        juce::PathStrokeType(1.4f).createDashedStroke(dashedNoise, noiseStroke, dashLengths, 2);
        g.setColour(Palette::accentRed.withAlpha(0.85f));
        g.fillPath(dashedNoise);

        const float legendY = bounds.getY() + 8.0f;
        float cursorX = plotArea.getRight() - 375.0f;
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));

        auto drawLegendItem = [&](juce::Colour col, const juce::String& text, float width)
        {
            g.setColour(col);
            g.fillRoundedRectangle(cursorX, legendY + 4.0f, 12.0f, 4.0f, 2.0f);
            g.setColour(Palette::textPrimary.withAlpha(0.88f));
            g.drawText(text, juce::Rectangle<float>(cursorX + 16.0f, legendY - 1.0f, width - 16.0f, 15.0f),
                       juce::Justification::centredLeft, true);
            cursorX += width;
        };

        drawLegendItem(Palette::accentAmber, strings.legendBefore, 125.0f);
        drawLegendItem(Palette::accentCyan, strings.legendAfter, 135.0f);
        drawLegendItem(Palette::accentRed, strings.legendNoiseFloor, 115.0f);
    }

private:
    VocalNoiseReducer& dsp;
    UIStrings strings = getLocalizedStrings(true);
    std::array<float, VocalNoiseReducer::kSpectrumBands> preDb {};
    std::array<float, VocalNoiseReducer::kSpectrumBands> postDb {};
    std::array<float, VocalNoiseReducer::kSpectrumBands> noiseDb {};
};

} // namespace vocalpure