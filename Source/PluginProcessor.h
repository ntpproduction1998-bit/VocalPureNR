#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/VocalNoiseReducer.h"
#include <array>

struct FactoryPreset
{
    const char* name;
    float noiseReduction;
    float vocalProtection;
    float sensitivity;
    bool adaptiveMode;
    float lowCleanup;
    float highCleanup;
    float breathPreservation;
    float artifactControl;
    float mix;
    bool gainComp;
};

class VocalPureNRProcessor : public juce::AudioProcessor
{
public:
    VocalPureNRProcessor();
    ~VocalPureNRProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgramIndex; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    void loadFactoryPreset(int index);
    void resetToDefault();
    void switchABSlot(int slotIndex);
    void copyActiveSlotToOther();
    int getActiveABSlot() const noexcept { return activeABSlot; }

    void setLanguageVietnamese(bool isVietnamese) noexcept { vietnameseUI = isVietnamese; }
    bool isLanguageVietnamese() const noexcept { return vietnameseUI; }

    static const std::array<FactoryPreset, 7>& getFactoryPresets();
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;
    vocalpure::VocalNoiseReducer dspEngine;

private:
    void syncParametersToDSP();
    void saveStateToSlot(int slotIndex);
    void loadStateFromSlot(int slotIndex);

    int currentProgramIndex = 0;
    int activeABSlot = 0;
    bool vietnameseUI = true;

    std::array<juce::ValueTree, 2> abStates;

    std::atomic<float>* paramActive = nullptr;
    std::atomic<float>* paramBypass = nullptr;
    std::atomic<float>* paramNoiseReduction = nullptr;
    std::atomic<float>* paramVocalProtection = nullptr;
    std::atomic<float>* paramSensitivity = nullptr;
    std::atomic<float>* paramAdaptiveMode = nullptr;
    std::atomic<float>* paramLearnNoise = nullptr;
    std::atomic<float>* paramLowCleanup = nullptr;
    std::atomic<float>* paramHighCleanup = nullptr;
    std::atomic<float>* paramBreathPreservation = nullptr;
    std::atomic<float>* paramArtifactControl = nullptr;
    std::atomic<float>* paramMix = nullptr;
    std::atomic<float>* paramGainComp = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VocalPureNRProcessor)
};