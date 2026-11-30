#include "PluginEditor.h"

using namespace vocalpure;

VocalPureNRProcessorEditor::VocalPureNRProcessorEditor(VocalPureNRProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      spectrumDisplay(p.dspEngine),
      levelMeters(p.dspEngine)
{
    setLookAndFeel(&studioLnf);

    powerButton.setClickingTogglesState(true);
    powerButton.setColour(juce::TextButton::buttonOnColourId, Palette::accentGreen.withAlpha(0.75f));
    addAndMakeVisible(powerButton);
    powerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "active", powerButton);

    bypassButton.setClickingTogglesState(true);
    bypassButton.setColour(juce::TextButton::buttonOnColourId, Palette::accentAmber.withAlpha(0.85f));
    addAndMakeVisible(bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "bypass", bypassButton);

    slotAButton.setClickingTogglesState(true);
    slotBButton.setClickingTogglesState(true);
    slotAButton.setColour(juce::TextButton::buttonOnColourId, Palette::accentCyan.withAlpha(0.75f));
    slotBButton.setColour(juce::TextButton::buttonOnColourId, Palette::accentCyan.withAlpha(0.75f));
    slotAButton.setToggleState(audioProcessor.getActiveABSlot() == 0, juce::dontSendNotification);
    slotBButton.setToggleState(audioProcessor.getActiveABSlot() == 1, juce::dontSendNotification);
    slotAButton.onClick = [this]
    {
        audioProcessor.switchABSlot(0);
        slotAButton.setToggleState(true, juce::dontSendNotification);
        slotBButton.setToggleState(false, juce::dontSendNotification);
    };
    slotBButton.onClick = [this]
    {
        audioProcessor.switchABSlot(1);
        slotAButton.setToggleState(false, juce::dontSendNotification);
        slotBButton.setToggleState(true, juce::dontSendNotification);
    };
    addAndMakeVisible(slotAButton);
    addAndMakeVisible(slotBButton);

    copyABButton.onClick = [this] { audioProcessor.copyActiveSlotToOther(); };
    addAndMakeVisible(copyABButton);

    undoButton.onClick = [this] { audioProcessor.undoManager.undo(); };
    redoButton.onClick = [this] { audioProcessor.undoManager.redo(); };
    addAndMakeVisible(undoButton);
    addAndMakeVisible(redoButton);

    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0 && idx < audioProcessor.getNumPrograms())
            audioProcessor.loadFactoryPreset(idx);
    };
    addAndMakeVisible(presetBox);

    savePresetButton.onClick = [this] { saveUserPresetToFile(); };
    loadPresetButton.onClick = [this] { loadUserPresetFromFile(); };
    addAndMakeVisible(savePresetButton);
    addAndMakeVisible(loadPresetButton);

    resetButton.onClick = [this]
    {
        audioProcessor.resetToDefault();
        presetBox.setSelectedItemIndex(0, juce::dontSendNotification);
    };
    addAndMakeVisible(resetButton);

    langToggleButton.onClick = [this]
    {
        audioProcessor.setLanguageVietnamese(!audioProcessor.isLanguageVietnamese());
        applyLocalization();
        repaint();
    };
    addAndMakeVisible(langToggleButton);

    addAndMakeVisible(spectrumDisplay);
    addAndMakeVisible(levelMeters);

    setupKnob(knobNoiseReduction,     "noiseReduction",     Palette::accentCyan);
    setupKnob(knobVocalProtection,    "vocalProtection",    Palette::accentAmber);
    setupKnob(knobSensitivity,        "sensitivity",        Palette::accentCyan);
    setupKnob(knobLowCleanup,         "lowCleanup",         Palette::accentGreen);
    setupKnob(knobHighCleanup,        "highCleanup",        Palette::accentGreen);
    setupKnob(knobBreathPreservation, "breathPreservation", Palette::accentAmber);
    setupKnob(knobArtifactControl,    "artifactControl",    Palette::accentCyan);
    setupKnob(knobMix,                "mix",                Palette::accentGreen);

    adaptiveToggle.setColour(juce::ToggleButton::tickColourId, Palette::accentCyan);
    addAndMakeVisible(adaptiveToggle);
    adaptiveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "adaptiveMode", adaptiveToggle);

    learnNoiseToggle.setColour(juce::ToggleButton::tickColourId, Palette::accentRed);
    addAndMakeVisible(learnNoiseToggle);
    learnNoiseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "learnNoise", learnNoiseToggle);

    clearNoiseButton.onClick = [this] { audioProcessor.dspEngine.clearLearnedNoiseProfile(); };
    addAndMakeVisible(clearNoiseButton);

    gainCompToggle.setColour(juce::ToggleButton::tickColourId, Palette::accentGreen);
    addAndMakeVisible(gainCompToggle);
    gainCompAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "gainComp", gainCompToggle);

    for (auto* lbl : { &secDetectionLabel, &secVocalCoreLabel, &secCleanupOutLabel })
    {
        lbl->setFont(juce::FontOptions(11.5f, juce::Font::bold));
        lbl->setColour(juce::Label::textColourId, Palette::textMuted);
        lbl->setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(lbl);
    }

    applyLocalization();

    setResizable(true, true);
    setResizeLimits(860, 560, 1800, 1150);
    setSize(1060, 680);

    startTimerHz(30);
}

VocalPureNRProcessorEditor::~VocalPureNRProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void VocalPureNRProcessorEditor::setupKnob(LabeledKnob& k, const juce::String& paramID, juce::Colour accentColour)
{
    k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    k.slider.setColour(juce::Slider::rotarySliderFillColourId, accentColour);
    addAndMakeVisible(k.slider);

    k.titleLabel.setFont(juce::FontOptions(12.5f, juce::Font::bold));
    k.titleLabel.setColour(juce::Label::textColourId, Palette::textPrimary);
    k.titleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(k.titleLabel);

    k.valueLabel.setFont(juce::FontOptions(11.5f));
    k.valueLabel.setColour(juce::Label::textColourId, accentColour);
    k.valueLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(k.valueLabel);

    k.slider.onValueChange = [&k]
    {
        k.valueLabel.setText(juce::String(k.slider.getValue(), 1) + " %", juce::dontSendNotification);
    };

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, paramID, k.slider);

    k.valueLabel.setText(juce::String(k.slider.getValue(), 1) + " %", juce::dontSendNotification);
}

void VocalPureNRProcessorEditor::applyLocalization()
{
    const bool isVI = audioProcessor.isLanguageVietnamese();
    const auto s = getLocalizedStrings(isVI);

    langToggleButton.setButtonText(isVI ? "VI | EN" : "EN | VI");

    powerButton.setButtonText(s.btnPower);
    bypassButton.setButtonText(s.btnBypass);
    copyABButton.setButtonText(s.btnCopyAB);
    undoButton.setButtonText(s.btnUndo);
    redoButton.setButtonText(s.btnRedo);
    savePresetButton.setButtonText(s.btnSavePreset);
    loadPresetButton.setButtonText(s.btnLoadPreset);
    resetButton.setButtonText(s.btnReset);

    secDetectionLabel.setText(s.secDetection, juce::dontSendNotification);
    secVocalCoreLabel.setText(s.secVocalCore, juce::dontSendNotification);
    secCleanupOutLabel.setText(s.secCleanupOut, juce::dontSendNotification);

    knobNoiseReduction.titleLabel.setText(s.lblNoiseReduction, juce::dontSendNotification);
    knobVocalProtection.titleLabel.setText(s.lblVocalProtection, juce::dontSendNotification);
    knobSensitivity.titleLabel.setText(s.lblSensitivity, juce::dontSendNotification);
    knobLowCleanup.titleLabel.setText(s.lblLowCleanup, juce::dontSendNotification);
    knobHighCleanup.titleLabel.setText(s.lblHighCleanup, juce::dontSendNotification);
    knobBreathPreservation.titleLabel.setText(s.lblBreathPreservation, juce::dontSendNotification);
    knobArtifactControl.titleLabel.setText(s.lblArtifactControl, juce::dontSendNotification);
    knobMix.titleLabel.setText(s.lblMix, juce::dontSendNotification);

    knobNoiseReduction.slider.setTooltip(s.tipNoiseReduction);
    knobVocalProtection.slider.setTooltip(s.tipVocalProtection);
    knobSensitivity.slider.setTooltip(s.tipSensitivity);
    knobLowCleanup.slider.setTooltip(s.tipLowCleanup);
    knobHighCleanup.slider.setTooltip(s.tipHighCleanup);
    knobBreathPreservation.slider.setTooltip(s.tipBreathPreservation);
    knobArtifactControl.slider.setTooltip(s.tipArtifactControl);
    knobMix.slider.setTooltip(s.tipMix);

    adaptiveToggle.setButtonText(s.lblAdaptiveMode);
    adaptiveToggle.setTooltip(s.tipAdaptiveMode);
    learnNoiseToggle.setButtonText(s.lblLearnNoise);
    learnNoiseToggle.setTooltip(s.tipLearnNoise);
    clearNoiseButton.setButtonText(s.lblClearNoise);
    gainCompToggle.setButtonText(s.lblGainComp);
    gainCompToggle.setTooltip(s.tipGainComp);

    const int currentSel = std::max(0, presetBox.getSelectedItemIndex());
    presetBox.clear(juce::dontSendNotification);
    for (int i = 0; i < 7; ++i)
        presetBox.addItem(s.presetNames[i], i + 1);
    presetBox.setSelectedItemIndex(currentSel, juce::dontSendNotification);

    spectrumDisplay.setStrings(s);
    levelMeters.setStrings(s);
}

void VocalPureNRProcessorEditor::timerCallback()
{
    spectrumDisplay.updateData();
    levelMeters.updateData();
    undoButton.setEnabled(audioProcessor.undoManager.canUndo());
    redoButton.setEnabled(audioProcessor.undoManager.canRedo());
    clearNoiseButton.setEnabled(audioProcessor.dspEngine.hasValidLearnedProfile());
    repaint(0, 0, getWidth(), 64);
}

void VocalPureNRProcessorEditor::saveUserPresetToFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Save VocalPure NR Preset",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        "*.vpnr");

    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file != juce::File{})
            {
                auto state = audioProcessor.apvts.copyState();
                std::unique_ptr<juce::XmlElement> xml(state.createXml());
                xml->writeTo(file.withFileExtension(".vpnr"));
            }
        });
}

void VocalPureNRProcessorEditor::loadUserPresetFromFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Load VocalPure NR Preset",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        "*.vpnr");

    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file.existsAsFile())
            {
                if (auto xml = juce::XmlDocument::parse(file))
                {
                    if (xml->hasTagName(audioProcessor.apvts.state.getType()))
                        audioProcessor.apvts.replaceState(juce::ValueTree::fromXml(*xml));
                }
            }
        });
}

void VocalPureNRProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(Palette::bgDark);

    const auto bounds = getLocalBounds().toFloat();
    const bool isVI = audioProcessor.isLanguageVietnamese();
    const auto s = getLocalizedStrings(isVI);

    auto headerArea = bounds.withHeight(62.0f);
    g.setColour(Palette::headerBg);
    g.fillRect(headerArea);
    g.setColour(Palette::panelBorder);
    g.drawHorizontalLine(62, 0.0f, bounds.getWidth());

    g.setColour(Palette::textPrimary);
    g.setFont(juce::FontOptions(19.0f, juce::Font::bold));
    g.drawText("VOCALPURE NR", 18, 10, 210, 24, juce::Justification::centredLeft, false);

    g.setColour(Palette::accentCyan);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText(s.subtitle, 18, 34, 340, 16, juce::Justification::centredLeft, true);

    const bool isActive = audioProcessor.apvts.getRawParameterValue("active")->load() >= 0.5f;
    const bool isBypass = audioProcessor.apvts.getRawParameterValue("bypass")->load() >= 0.5f;
    const bool isLearning = audioProcessor.apvts.getRawParameterValue("learnNoise")->load() >= 0.5f;
    const bool hasProfile = audioProcessor.dspEngine.hasValidLearnedProfile();

    juce::String statusText = s.statusActive;
    juce::Colour statusCol = Palette::accentGreen;

    if (!isActive)
    {
        statusText = s.statusOff;
        statusCol = Palette::textMuted;
    }
    else if (isBypass)
    {
        statusText = s.statusBypassed;
        statusCol = Palette::accentAmber;
    }
    else if (isLearning)
    {
        statusText = s.statusLearning;
        statusCol = Palette::accentRed;
    }
    else if (hasProfile)
    {
        statusText = s.statusProfileReady;
        statusCol = Palette::accentCyan;
    }

    if (getWidth() > 1020)
    {
        juce::Rectangle<float> pill(210.0f, 11.0f, 155.0f, 20.0f);
        g.setColour(statusCol.withAlpha(0.16f));
        g.fillRoundedRectangle(pill, 10.0f);
        g.setColour(statusCol);
        g.drawRoundedRectangle(pill, 10.0f, 1.0f);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText(statusText, pill, juce::Justification::centred, true);
    }

    const float topPanelsY = 74.0f + (bounds.getHeight() - 74.0f) * 0.43f + 12.0f;
    const float panelsH = bounds.getBottom() - topPanelsY - 14.0f;
    const float usableW = bounds.getWidth() - 28.0f;
    const float gap = 12.0f;

    const float leftW = (usableW - 2.0f * gap) * 0.25f;
    const float midW = (usableW - 2.0f * gap) * 0.46f;
    const float rightW = (usableW - 2.0f * gap) * 0.29f;

    auto drawCard = [&](float x, float w)
    {
        juce::Rectangle<float> r(x, topPanelsY, w, panelsH);
        g.setColour(Palette::panelBg);
        g.fillRoundedRectangle(r, 10.0f);
        g.setColour(Palette::panelBorder);
        g.drawRoundedRectangle(r, 10.0f, 1.0f);
    };

    drawCard(14.0f, leftW);
    drawCard(14.0f + leftW + gap, midW);
    drawCard(14.0f + leftW + midW + 2.0f * gap, rightW);
}

void VocalPureNRProcessorEditor::resized()
{
    const int w = getWidth();
    const int h = getHeight();

    const int btnH = 28;
    const int btnY = 17;
    int rx = w - 14;

    langToggleButton.setBounds(rx - 64, btnY, 64, btnH); rx -= 72;
    resetButton.setBounds(rx - 74, btnY, 74, btnH); rx -= 82;
    loadPresetButton.setBounds(rx - 46, btnY, 46, btnH); rx -= 50;
    savePresetButton.setBounds(rx - 46, btnY, 46, btnH); rx -= 52;
    presetBox.setBounds(rx - 205, btnY, 205, btnH); rx -= 215;

    redoButton.setBounds(rx - 64, btnY, 64, btnH); rx -= 68;
    undoButton.setBounds(rx - 64, btnY, 64, btnH); rx -= 74;

    copyABButton.setBounds(rx - 68, btnY, 68, btnH); rx -= 72;
    slotBButton.setBounds(rx - 28, btnY, 28, btnH); rx -= 30;
    slotAButton.setBounds(rx - 28, btnY, 28, btnH); rx -= 38;

    bypassButton.setBounds(rx - 88, btnY, 88, btnH); rx -= 94;
    powerButton.setBounds(rx - 72, btnY, 72, btnH);

    const int specTop = 74;
    const int specH = static_cast<int>((h - specTop) * 0.43f);
    const int meterW = 148;
    spectrumDisplay.setBounds(14, specTop, w - 28 - meterW - 12, specH);
    levelMeters.setBounds(w - 14 - meterW, specTop, meterW, specH);

    const int cardsTop = specTop + specH + 12;
    const int cardsH = h - cardsTop - 14;
    const int usableW = w - 28;
    const int gap = 12;

    const int leftW = static_cast<int>((usableW - 2 * gap) * 0.25f);
    const int midW = static_cast<int>((usableW - 2 * gap) * 0.46f);
    const int rightW = usableW - 2 * gap - leftW - midW;

    auto layoutKnob = [](LabeledKnob& k, juce::Rectangle<int> area)
    {
        k.titleLabel.setBounds(area.removeFromTop(20));
        k.valueLabel.setBounds(area.removeFromBottom(18));
        k.slider.setBounds(area.reduced(4));
    };

    juce::Rectangle<int> c1(14, cardsTop, leftW, cardsH);
    c1 = c1.reduced(12, 10);
    secDetectionLabel.setBounds(c1.removeFromTop(20));
    c1.removeFromTop(6);

    auto learnRow = c1.removeFromTop(32);
    clearNoiseButton.setBounds(learnRow.removeFromRight(66));
    learnRow.removeFromRight(6);
    learnNoiseToggle.setBounds(learnRow);
    c1.removeFromTop(8);

    adaptiveToggle.setBounds(c1.removeFromTop(32));
    c1.removeFromTop(8);
    layoutKnob(knobSensitivity, c1);

    juce::Rectangle<int> c2(14 + leftW + gap, cardsTop, midW, cardsH);
    c2 = c2.reduced(12, 10);
    secVocalCoreLabel.setBounds(c2.removeFromTop(20));
    c2.removeFromTop(6);

    const int halfMidW = c2.getWidth() / 2;
    const int halfMidH = c2.getHeight() / 2;
    layoutKnob(knobNoiseReduction,     juce::Rectangle<int>(c2.getX(),            c2.getY(),            halfMidW, halfMidH));
    layoutKnob(knobVocalProtection,    juce::Rectangle<int>(c2.getX() + halfMidW, c2.getY(),            halfMidW, halfMidH));
    layoutKnob(knobBreathPreservation, juce::Rectangle<int>(c2.getX(),            c2.getY() + halfMidH, halfMidW, halfMidH));
    layoutKnob(knobArtifactControl,    juce::Rectangle<int>(c2.getX() + halfMidW, c2.getY() + halfMidH, halfMidW, halfMidH));

    juce::Rectangle<int> c3(14 + leftW + midW + 2 * gap, cardsTop, rightW, cardsH);
    c3 = c3.reduced(12, 10);
    secCleanupOutLabel.setBounds(c3.removeFromTop(20));
    c3.removeFromTop(6);

    auto topCleanRow = c3.removeFromTop(static_cast<int>(c3.getHeight() * 0.52f));
    layoutKnob(knobLowCleanup,  topCleanRow.withWidth(topCleanRow.getWidth() / 2));
    layoutKnob(knobHighCleanup, topCleanRow.withLeft(topCleanRow.getX() + topCleanRow.getWidth() / 2));

    c3.removeFromTop(6);
    auto outLeft = c3.withWidth(static_cast<int>(c3.getWidth() * 0.52f));
    auto outRight = c3.withLeft(outLeft.getRight() + 6);
    layoutKnob(knobMix, outLeft);
    gainCompToggle.setBounds(outRight.withSizeKeepingCentre(outRight.getWidth(), 34));
}