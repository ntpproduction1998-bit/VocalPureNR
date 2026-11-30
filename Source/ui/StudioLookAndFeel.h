#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace vocalpure
{

namespace Palette
{
    inline const juce::Colour bgDark       { 0xFF0C0F14 };
    inline const juce::Colour panelBg      { 0xFF141923 };
    inline const juce::Colour panelBorder  { 0xFF232C3D };
    inline const juce::Colour headerBg     { 0xFF10151E };
    inline const juce::Colour accentCyan   { 0xFF22D3EE };
    inline const juce::Colour accentAmber  { 0xFFF59E0B };
    inline const juce::Colour accentGreen  { 0xFF10B981 };
    inline const juce::Colour accentRed    { 0xFFEF4444 };
    inline const juce::Colour textPrimary  { 0xFFF1F5F9 };
    inline const juce::Colour textMuted    { 0xFF8B99AE };
    inline const juce::Colour trackDark    { 0xFF1E2634 };
}

class StudioLookAndFeel : public juce::LookAndFeel_V4
{
public:
    StudioLookAndFeel()
    {
        setColour(juce::ResizableWindow::backgroundColourId, Palette::bgDark);
        setColour(juce::ComboBox::backgroundColourId, Palette::trackDark);
        setColour(juce::ComboBox::textColourId, Palette::textPrimary);
        setColour(juce::ComboBox::outlineColourId, Palette::panelBorder);
        setColour(juce::PopupMenu::backgroundColourId, Palette::panelBg);
        setColour(juce::PopupMenu::textColourId, Palette::textPrimary);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, Palette::accentCyan.withAlpha(0.25f));
        setColour(juce::PopupMenu::highlightedTextColourId, Palette::textPrimary);
        setColour(juce::TooltipWindow::backgroundColourId, Palette::panelBg);
        setColour(juce::TooltipWindow::textColourId, Palette::textPrimary);
        setColour(juce::TooltipWindow::outlineColourId, Palette::accentCyan.withAlpha(0.5f));
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(6.0f);
        const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto center = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        const juce::Colour arcColour = slider.findColour(juce::Slider::rotarySliderFillColourId);
        const float arcThickness = std::max(3.0f, radius * 0.11f);
        const float arcRadius = radius - arcThickness * 0.5f;

        juce::Path bgArc;
        bgArc.addCentredArc(center.x, center.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(Palette::trackDark);
        g.strokePath(bgArc, juce::PathStrokeType(arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (sliderPosProportional > 0.001f)
        {
            juce::Path valArc;
            valArc.addCentredArc(center.x, center.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
            g.setColour(arcColour);
            g.strokePath(valArc, juce::PathStrokeType(arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        const float bodyRadius = radius * 0.74f;
        juce::ColourGradient grad(juce::Colour(0xFF283244), center.x - bodyRadius * 0.4f, center.y - bodyRadius * 0.5f,
                                  juce::Colour(0xFF131822), center.x + bodyRadius * 0.5f, center.y + bodyRadius * 0.6f, false);
        g.setGradientFill(grad);
        g.fillEllipse(center.x - bodyRadius, center.y - bodyRadius, bodyRadius * 2.0f, bodyRadius * 2.0f);

        g.setColour(Palette::panelBorder.brighter(0.25f));
        g.drawEllipse(center.x - bodyRadius, center.y - bodyRadius, bodyRadius * 2.0f, bodyRadius * 2.0f, 1.2f);

        juce::Path pointer;
        const float pointerLength = bodyRadius * 0.55f;
        const float pointerThickness = std::max(2.2f, radius * 0.07f);
        pointer.addRoundedRectangle(-pointerThickness * 0.5f, -bodyRadius + 3.5f, pointerThickness, pointerLength, 1.2f);
        pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(center.x, center.y));

        g.setColour(arcColour);
        g.fillPath(pointer);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(1.5f);
        const bool isOn = button.getToggleState();
        const juce::Colour activeCol = button.findColour(juce::ToggleButton::tickColourId);

        g.setColour(isOn ? activeCol.withAlpha(0.22f) : Palette::trackDark);
        g.fillRoundedRectangle(bounds, 6.0f);

        g.setColour(isOn ? activeCol : (shouldDrawButtonAsHighlighted ? Palette::panelBorder.brighter(0.4f) : Palette::panelBorder));
        g.drawRoundedRectangle(bounds, 6.0f, isOn ? 1.5f : 1.0f);

        const float dotSize = 7.0f;
        const float dotX = bounds.getX() + 10.0f;
        const float dotY = bounds.getCentreY() - dotSize * 0.5f;
        g.setColour(isOn ? activeCol : Palette::textMuted.withAlpha(0.4f));
        g.fillEllipse(dotX, dotY, dotSize, dotSize);

        g.setColour(isOn ? Palette::textPrimary : Palette::textMuted);
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText(button.getButtonText(), bounds.withTrimmedLeft(22.0f).withTrimmedRight(6.0f),
                   juce::Justification::centredLeft, true);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
        const bool toggled = button.getToggleState();

        juce::Colour base = toggled ? backgroundColour : Palette::trackDark;
        if (shouldDrawButtonAsDown)
            base = base.brighter(0.18f);
        else if (shouldDrawButtonAsHighlighted)
            base = base.brighter(0.08f);

        g.setColour(base);
        g.fillRoundedRectangle(bounds, 6.0f);

        g.setColour(toggled ? backgroundColour.brighter(0.35f) : Palette::panelBorder);
        g.drawRoundedRectangle(bounds, 6.0f, 1.0f);
    }
};

} // namespace vocalpure