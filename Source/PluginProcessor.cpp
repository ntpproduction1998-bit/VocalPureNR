#include "PluginProcessor.h"
#include "ui/PluginEditor.h"

const std::array<FactoryPreset, 7>& VocalPureNRProcessor::getFactoryPresets()
{
    static const std::array<FactoryPreset, 7> presets {{
        { "Gentle Vocal Cleanup", 32.0f, 85.0f, 45.0f, true, 30.0f, 25.0f, 85.0f, 75.0f, 100.0f, true  },
        { "Studio Vocal",         48.0f, 80.0f, 55.0f, true, 45.0f, 40.0f, 75.0f, 70.0f, 100.0f, true  },
        { "Heavy Noise Cleanup",  76.0f, 78.0f, 72.0f, true, 70.0f, 68.0f, 65.0f, 85.0f, 100.0f, true  },
        { "Hiss Removal",         55.0f, 82.0f, 60.0f, true, 15.0f, 85.0f, 70.0f, 78.0f, 100.0f, true  },
        { "Hum Removal",          52.0f, 88.0f, 58.0f, true, 90.0f, 15.0f, 85.0f, 75.0f, 100.0f, true  },
        { "Breath Friendly",      42.0f, 90.0f, 48.0f, true, 35.0f, 30.0f, 98.0f, 82.0f, 100.0f, true  },
        { "Transparent Mode",     22.0f, 95.0f, 38.0f, true, 20.0f, 20.0f, 95.0f, 90.0f,  85.0f, false }
    }};
    return presets;
}

juce::AudioProcessorValueTreeState::ParameterLayout VocalPureNRProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto pctRange = juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f);
    auto pctAttrs = juce::AudioParameterFloatAttributes().withLabel("%");

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("active", 1), "Plugin Active", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("bypass", 1), "Bypass", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("noiseReduction", 1), "Noise Reduction", pctRange, 32.0f, pctAttrs));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("vocalProtection", 1), "Vocal Protection", pctRange, 85.0f, pctAttrs));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("sensitivity", 1), "Sensitivity", pctRange, 45.0f, pctAttrs));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("adaptiveMode", 1), "Adaptive Mode", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("learnNoise", 1), "Learn Noise", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("lowCleanup", 1), "Low Frequency Cleanup", pctRange, 30.0f, pctAttrs));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("highCleanup", 1), "High Frequency Cleanup", pctRange, 25.0f, pctAttrs));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("breathPreservation", 1), "Breath Preservation", pctRange, 85.0f, pctAttrs));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("artifactControl", 1), "Artifact Control", pctRange, 75.0f, pctAttrs));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mix", 1), "Mix", pctRange, 100.0f, pctAttrs));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("gainComp", 1), "Gain Compensation", true));

    return { params.begin(), params.end() };
}

VocalPureNRProcessor::VocalPureNRProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, &undoManager, "VOCALPURE_NR_STATE", createParameterLayout())
{
    paramActive = apvts.getRawParameterValue("active");
    paramBypass = apvts.getRawParameterValue("bypass");
    paramNoiseReduction = apvts.getRawParameterValue("noiseReduction");
    paramVocalProtection = apvts.getRawParameterValue("vocalProtection");
    paramSensitivity = apvts.getRawParameterValue("sensitivity");
    paramAdaptiveMode = apvts.getRawParameterValue("adaptiveMode");
    paramLearnNoise = apvts.getRawParameterValue("learnNoise");
    paramLowCleanup = apvts.getRawParameterValue("lowCleanup");
    paramHighCleanup = apvts.getRawParameterValue("highCleanup");
    paramBreathPreservation = apvts.getRawParameterValue("breathPreservation");
    paramArtifactControl = apvts.getRawParameterValue("artifactControl");
    paramMix = apvts.getRawParameterValue("mix");
    paramGainComp = apvts.getRawParameterValue("gainComp");

    abStates[0] = apvts.copyState();
    abStates[1] = apvts.copyState();
    undoManager.clearUndoHistory();
}

bool VocalPureNRProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainIn = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainIn != mainOut)
        return false;

    return (mainIn == juce::AudioChannelSet::mono() || mainIn == juce::AudioChannelSet::stereo());
}

void VocalPureNRProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const int numChannels = std::max(getTotalNumInputChannels(), getTotalNumOutputChannels());
    syncParametersToDSP();
    dspEngine.prepare(sampleRate, samplesPerBlock, numChannels);
    setLatencySamples(dspEngine.getLatencySamples());
}

void VocalPureNRProcessor::releaseResources()
{
    dspEngine.reset();
}

void VocalPureNRProcessor::syncParametersToDSP()
{
    vocalpure::DSPParameters p;
    p.active = paramActive->load(std::memory_order_relaxed) >= 0.5f;
    p.bypass = paramBypass->load(std::memory_order_relaxed) >= 0.5f;
    p.noiseReduction = paramNoiseReduction->load(std::memory_order_relaxed);
    p.vocalProtection = paramVocalProtection->load(std::memory_order_relaxed);
    p.sensitivity = paramSensitivity->load(std::memory_order_relaxed);
    p.adaptiveMode = paramAdaptiveMode->load(std::memory_order_relaxed) >= 0.5f;
    p.learnNoise = paramLearnNoise->load(std::memory_order_relaxed) >= 0.5f;
    p.lowCleanup = paramLowCleanup->load(std::memory_order_relaxed);
    p.highCleanup = paramHighCleanup->load(std::memory_order_relaxed);
    p.breathPreservation = paramBreathPreservation->load(std::memory_order_relaxed);
    p.artifactControl = paramArtifactControl->load(std::memory_order_relaxed);
    p.mix = paramMix->load(std::memory_order_relaxed);
    p.gainComp = paramGainComp->load(std::memory_order_relaxed) >= 0.5f;

    dspEngine.setParameters(p);
}

void VocalPureNRProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    midiMessages.clear();

    const int totalNumInputChannels = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    syncParametersToDSP();
    dspEngine.process(buffer);
}

juce::AudioProcessorParameter* VocalPureNRProcessor::getBypassParameter() const
{
    return apvts.getParameter("bypass");
}

int VocalPureNRProcessor::getNumPrograms()
{
    return static_cast<int>(getFactoryPresets().size());
}

const juce::String VocalPureNRProcessor::getProgramName(int index)
{
    const auto& presets = getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return {};
}

void VocalPureNRProcessor::changeProgramName(int /*index*/, const juce::String& /*newName*/)
{
}

void VocalPureNRProcessor::setCurrentProgram(int index)
{
    loadFactoryPreset(index);
}

void VocalPureNRProcessor::loadFactoryPreset(int index)
{
    const auto& presets = getFactoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size()))
        return;

    currentProgramIndex = index;
    const auto& pr = presets[static_cast<size_t>(index)];

    undoManager.beginNewTransaction("Load Preset");

    auto setFloat = [this](const char* id, float val)
    {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(val));
    };

    auto setBool = [this](const char* id, bool val)
    {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(val ? 1.0f : 0.0f);
    };

    setFloat("noiseReduction", pr.noiseReduction);
    setFloat("vocalProtection", pr.vocalProtection);
    setFloat("sensitivity", pr.sensitivity);
    setBool("adaptiveMode", pr.adaptiveMode);
    setBool("learnNoise", false);
    setFloat("lowCleanup", pr.lowCleanup);
    setFloat("highCleanup", pr.highCleanup);
    setFloat("breathPreservation", pr.breathPreservation);
    setFloat("artifactControl", pr.artifactControl);
    setFloat("mix", pr.mix);
    setBool("gainComp", pr.gainComp);
}

void VocalPureNRProcessor::resetToDefault()
{
    dspEngine.clearLearnedNoiseProfile();
    loadFactoryPreset(0);
    if (auto* p = apvts.getParameter("active"))
        p->setValueNotifyingHost(1.0f);
    if (auto* p = apvts.getParameter("bypass"))
        p->setValueNotifyingHost(0.0f);
}

void VocalPureNRProcessor::saveStateToSlot(int slotIndex)
{
    if (slotIndex == 0 || slotIndex == 1)
        abStates[static_cast<size_t>(slotIndex)] = apvts.copyState();
}

void VocalPureNRProcessor::loadStateFromSlot(int slotIndex)
{
    if ((slotIndex == 0 || slotIndex == 1) && abStates[static_cast<size_t>(slotIndex)].isValid())
    {
        undoManager.beginNewTransaction("Switch A/B");
        apvts.replaceState(abStates[static_cast<size_t>(slotIndex)].createCopy());
    }
}

void VocalPureNRProcessor::switchABSlot(int slotIndex)
{
    if (slotIndex == activeABSlot || (slotIndex != 0 && slotIndex != 1))
        return;

    saveStateToSlot(activeABSlot);
    activeABSlot = slotIndex;
    loadStateFromSlot(activeABSlot);
}

void VocalPureNRProcessor::copyActiveSlotToOther()
{
    const int otherSlot = 1 - activeABSlot;
    abStates[static_cast<size_t>(otherSlot)] = apvts.copyState();
}

void VocalPureNRProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    saveStateToSlot(activeABSlot);
    auto state = apvts.copyState();
    state.setProperty("uiLangVI", vietnameseUI, nullptr);
    state.setProperty("currentProgram", currentProgramIndex, nullptr);

    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void VocalPureNRProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xmlState);
        if (tree.hasProperty("uiLangVI"))
            vietnameseUI = static_cast<bool>(tree.getProperty("uiLangVI"));
        if (tree.hasProperty("currentProgram"))
            currentProgramIndex = static_cast<int>(tree.getProperty("currentProgram"));

        apvts.replaceState(tree);
        abStates[0] = apvts.copyState();
        abStates[1] = apvts.copyState();
    }
}

juce::AudioProcessorEditor* VocalPureNRProcessor::createEditor()
{
    return new VocalPureNRProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalPureNRProcessor();
}