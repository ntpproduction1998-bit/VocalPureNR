#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <vector>
#include <memory>

namespace vocalpure
{

struct DSPParameters
{
    bool active = true;
    bool bypass = false;
    float noiseReduction = 32.0f;
    float vocalProtection = 85.0f;
    float sensitivity = 45.0f;
    bool adaptiveMode = true;
    bool learnNoise = false;
    float lowCleanup = 30.0f;
    float highCleanup = 25.0f;
    float breathPreservation = 85.0f;
    float artifactControl = 75.0f;
    float mix = 100.0f;
    bool gainComp = true;
};

class VocalNoiseReducer
{
public:
    static constexpr int kSpectrumBands = 128;
    static constexpr int kMaxChannels = 2;

    VocalNoiseReducer() = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels);
    void reset();
    void setParameters(const DSPParameters& params);
    void clearLearnedNoiseProfile();
    bool hasValidLearnedProfile() const noexcept { return hasLearnedProfile.load(std::memory_order_acquire); }

    void process(juce::AudioBuffer<float>& buffer);

    int getLatencySamples() const noexcept { return latencySamples; }

    float getInputLevelL() const noexcept { return meterInL.load(std::memory_order_relaxed); }
    float getInputLevelR() const noexcept { return meterInR.load(std::memory_order_relaxed); }
    float getOutputLevelL() const noexcept { return meterOutL.load(std::memory_order_relaxed); }
    float getOutputLevelR() const noexcept { return meterOutR.load(std::memory_order_relaxed); }
    float getNoiseReductionDb() const noexcept { return meterNrDb.load(std::memory_order_relaxed); }

    void copySpectrumData(std::array<float, kSpectrumBands>& preDb,
                          std::array<float, kSpectrumBands>& postDb,
                          std::array<float, kSpectrumBands>& noiseDb) const noexcept;

private:
    void processSTFTFrame();
    void updatePreFilters(float lowCleanupNorm, float nrNorm);
    void updateSpectrumTelemetry(const float* prePower, const float* postPower, const float* noisePower);

    double currentSampleRate = 48000.0;
    int currentNumChannels = 2;

    int fftOrder = 11;
    int fftSize = 2048;
    int hopSize = 512;
    int numBins = 1025;
    int latencySamples = 1536;

    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> window;

    struct ChannelSTFTState
    {
        std::vector<float> inputRing;
        std::vector<float> outputAccum;
        std::vector<float> fftBuffer;
        std::vector<float> dryDelayLine;
    };

    std::array<ChannelSTFTState, kMaxChannels> stftStates;
    int inputWritePos = 0;
    int outputReadPos = 0;
    int samplesUntilNextHop = 0;
    int dryDelayWritePos = 0;
    int dryDelayLength = 2048;

    std::vector<float> learnedNoisePower;
    std::vector<float> adaptiveNoisePower;
    std::vector<float> activeNoisePower;
    std::vector<float> prevPostCleanPower;
    std::vector<float> postCleanPowerScratch;
    std::vector<float> smoothedGain;
    std::vector<float> tempGain;
    std::vector<float> prevFramePower;
    std::vector<float> binFrequencies;
    std::array<int, kSpectrumBands> spectrumBandBinMap {};

    int learnedFrameCount = 0;
    std::atomic<bool> hasLearnedProfile { false };
    std::atomic<bool> clearProfileRequested { false };

    static constexpr int kNumHumNotches = 6;
    struct ChannelPreFilter
    {
        juce::dsp::IIR::Filter<float> hpf;
        std::array<juce::dsp::IIR::Filter<float>, kNumHumNotches> notches;
    };
    std::array<ChannelPreFilter, kMaxChannels> preFilters;
    float lastFilterLowParam = -1.0f;
    float lastFilterNrParam = -1.0f;

    DSPParameters currentParams;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothMix;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothActiveGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothCompGain;

    float envInRms = 1e-5f;
    float envWetRms = 1e-5f;

    std::atomic<float> meterInL { 0.0f };
    std::atomic<float> meterInR { 0.0f };
    std::atomic<float> meterOutL { 0.0f };
    std::atomic<float> meterOutR { 0.0f };
    std::atomic<float> meterNrDb { 0.0f };

    mutable juce::SpinLock spectrumLock;
    std::array<float, kSpectrumBands> telemetryPreDb {};
    std::array<float, kSpectrumBands> telemetryPostDb {};
    std::array<float, kSpectrumBands> telemetryNoiseDb {};
};

} // namespace vocalpure