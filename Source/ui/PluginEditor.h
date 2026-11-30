#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../PluginProcessor.h"
#include "StudioLookAndFeel.h"
#include "SpectrumDisplay.h"
#include "LevelMeters.h"
#include "Localization.h"

class VocalPureNRProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    explicit VocalPureNRProcessorEditor(VocalPureNRProcessor& processor);
    ~VocalPureNRProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void applyLocalization();
    void saveUserPresetToFile();
    void loadUserPresetFromFile();

    struct LabeledKnob
    {
        juce::Slider slider;
        juce::Label titleLabel;
        juce::Label valueLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void setupKnob(LabeledKnob& k, const juce::String& paramID, juce::Colour accentColour);

    VocalPureNRProcessor& audioProcessor;
    vocalpure::StudioLookAndFeel studioLnf;
    juce::TooltipWindow tooltipWindow { this, 500 };

    juce::TextButton powerButton;
    juce::TextButton bypassButton;
    juce::TextButton slotAButton { "A" };
    juce::TextButton slotBButton { "B" };
    juce::TextButton copyABButton;
    juce::TextButton undoButton;
    juce::TextButton redoButton;
    juce::ComboBox presetBox;
    juce::TextButton savePresetButton;
    juce::TextButton loadPresetButton;
    juce::TextButton resetButton;
    juce::TextButton langToggleButton;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    vocalpure::SpectrumDisplay spectrumDisplay;
    vocalpure::LevelMeters levelMeters;

    LabeledKnob knobNoiseReduction;
    LabeledKnob knobVocalProtection;
    LabeledKnob knobSensitivity;
    LabeledKnob knobLowCleanup;
    LabeledKnob knobHighCleanup;
    LabeledKnob knobBreathPreservation;
    LabeledKnob knobArtifactControl;
    LabeledKnob knobMix;

    juce::ToggleButton adaptiveToggle;
    juce::ToggleButton learnNoiseToggle;
    juce::TextButton clearNoiseButton;
    juce::ToggleButton gainCompToggle;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> adaptiveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> learnNoiseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> gainCompAttachment;

    juce::Label secDetectionLabel;
    juce::Label secVocalCoreLabel;
    juce::Label secCleanupOutLabel;

    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VocalPureNRProcessorEditor)
};