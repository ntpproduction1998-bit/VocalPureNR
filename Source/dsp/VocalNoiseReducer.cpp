#include "VocalNoiseReducer.h"
#include <cmath>
#include <algorithm>

namespace vocalpure
{

void VocalNoiseReducer::prepare(double sampleRate, int /*maxBlockSize*/, int numChannels)
{
    currentSampleRate = std::max(8000.0, sampleRate);
    currentNumChannels = juce::jlimit(1, kMaxChannels, numChannels);

    if (currentSampleRate <= 50000.0)
        fftOrder = 11; // 2048
    else if (currentSampleRate <= 100000.0)
        fftOrder = 12; // 4096
    else
        fftOrder = 13; // 8192

    fftSize = 1 << fftOrder;
    hopSize = fftSize / 4;
    numBins = fftSize / 2 + 1;
    latencySamples = fftSize - hopSize;

    fft = std::make_unique<juce::dsp::FFT>(fftOrder);

    window.resize(static_cast<size_t>(fftSize));
    constexpr double twoPi = 6.28318530717958647692;
    for (int i = 0; i < fftSize; ++i)
        window[static_cast<size_t>(i)] = static_cast<float>(0.5 * (1.0 - std::cos(twoPi * i / fftSize)));

    dryDelayLength = fftSize * 2;
    for (int ch = 0; ch < kMaxChannels; ++ch)
    {
        auto& st = stftStates[static_cast<size_t>(ch)];
        st.inputRing.assign(static_cast<size_t>(fftSize), 0.0f);
        st.outputAccum.assign(static_cast<size_t>(fftSize * 2), 0.0f);
        st.fftBuffer.assign(static_cast<size_t>(fftSize * 2), 0.0f);
        st.dryDelayLine.assign(static_cast<size_t>(dryDelayLength), 0.0f);
    }

    learnedNoisePower.assign(static_cast<size_t>(numBins), 1e-9f);
    adaptiveNoisePower.assign(static_cast<size_t>(numBins), 1e-8f);
    activeNoisePower.assign(static_cast<size_t>(numBins), 1e-8f);
    prevPostCleanPower.assign(static_cast<size_t>(numBins), 1e-8f);
    postCleanPowerScratch.assign(static_cast<size_t>(numBins), 0.0f);
    smoothedGain.assign(static_cast<size_t>(numBins), 1.0f);
    tempGain.assign(static_cast<size_t>(numBins), 1.0f);
    prevFramePower.assign(static_cast<size_t>(numBins), 1e-9f);

    binFrequencies.resize(static_cast<size_t>(numBins));
    for (int k = 0; k < numBins; ++k)
        binFrequencies[static_cast<size_t>(k)] = static_cast<float>(k * currentSampleRate / fftSize);

    const float minFreq = 20.0f;
    const float maxFreq = static_cast<float>(std::min(20000.0, currentSampleRate * 0.49));
    const float logMin = std::log10(minFreq);
    const float logMax = std::log10(maxFreq);

    for (int b = 0; b < kSpectrumBands; ++b)
    {
        float norm = static_cast<float>(b) / static_cast<float>(kSpectrumBands - 1);
        float freq = std::pow(10.0f, logMin + norm * (logMax - logMin));
        int bin = juce::jlimit(1, numBins - 1, static_cast<int>(std::round(freq * fftSize / currentSampleRate)));
        spectrumBandBinMap[static_cast<size_t>(b)] = bin;
    }

    smoothMix.reset(currentSampleRate, 0.02);
    smoothActiveGain.reset(currentSampleRate, 0.025);
    smoothCompGain.reset(currentSampleRate, 0.35);

    smoothMix.setCurrentAndTargetValue(currentParams.mix * 0.01f);
    const bool effectivelyOn = currentParams.active && !currentParams.bypass;
    smoothActiveGain.setCurrentAndTargetValue(effectivelyOn ? 1.0f : 0.0f);
    smoothCompGain.setCurrentAndTargetValue(1.0f);

    lastFilterLowParam = -1.0f;
    lastFilterNrParam = -1.0f;
    reset();
    updatePreFilters(currentParams.lowCleanup * 0.01f, currentParams.noiseReduction * 0.01f);
}

void VocalNoiseReducer::reset()
{
    for (int ch = 0; ch < kMaxChannels; ++ch)
    {
        auto& st = stftStates[static_cast<size_t>(ch)];
        std::fill(st.inputRing.begin(), st.inputRing.end(), 0.0f);
        std::fill(st.outputAccum.begin(), st.outputAccum.end(), 0.0f);
        std::fill(st.fftBuffer.begin(), st.fftBuffer.end(), 0.0f);
        std::fill(st.dryDelayLine.begin(), st.dryDelayLine.end(), 0.0f);

        preFilters[static_cast<size_t>(ch)].hpf.reset();
        for (auto& notch : preFilters[static_cast<size_t>(ch)].notches)
            notch.reset();
    }

    std::fill(adaptiveNoisePower.begin(), adaptiveNoisePower.end(), 1e-8f);
    std::fill(prevPostCleanPower.begin(), prevPostCleanPower.end(), 1e-8f);
    std::fill(smoothedGain.begin(), smoothedGain.end(), 1.0f);
    std::fill(prevFramePower.begin(), prevFramePower.end(), 1e-9f);

    inputWritePos = 0;
    outputReadPos = 0;
    samplesUntilNextHop = hopSize;
    dryDelayWritePos = 0;
    envInRms = 1e-5f;
    envWetRms = 1e-5f;

    telemetryPreDb.fill(-100.0f);
    telemetryPostDb.fill(-100.0f);
    telemetryNoiseDb.fill(-100.0f);
}

void VocalNoiseReducer::setParameters(const DSPParameters& params)
{
    currentParams = params;
    smoothMix.setTargetValue(juce::jlimit(0.0f, 1.0f, params.mix * 0.01f));
    const bool effectivelyOn = params.active && !params.bypass;
    smoothActiveGain.setTargetValue(effectivelyOn ? 1.0f : 0.0f);
}

void VocalNoiseReducer::clearLearnedNoiseProfile()
{
    clearProfileRequested.store(true, std::memory_order_release);
}

void VocalNoiseReducer::updatePreFilters(float lowCleanupNorm, float nrNorm)
{
    if (std::abs(lowCleanupNorm - lastFilterLowParam) < 0.002f &&
        std::abs(nrNorm - lastFilterNrParam) < 0.002f)
        return;

    lastFilterLowParam = lowCleanupNorm;
    lastFilterNrParam = nrNorm;

    const float hpfFreq = 25.0f + lowCleanupNorm * 87.0f;
    auto hpfCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass(currentSampleRate, hpfFreq, 0.7071f);

    constexpr std::array<float, kNumHumNotches> humFreqs { 50.0f, 100.0f, 150.0f, 60.0f, 120.0f, 180.0f };
    constexpr std::array<float, kNumHumNotches> humWeights { 1.0f, 0.75f, 0.45f, 1.0f, 0.75f, 0.45f };

    const float humStrength = lowCleanupNorm * (0.35f + 0.65f * nrNorm);

    for (int ch = 0; ch < currentNumChannels; ++ch)
    {
        preFilters[static_cast<size_t>(ch)].hpf.coefficients = hpfCoeffs;

        for (int n = 0; n < kNumHumNotches; ++n)
        {
            const float attenDb = -18.0f * humStrength * humWeights[static_cast<size_t>(n)];
            const float gainLin = juce::Decibels::decibelsToGain(attenDb);
            preFilters[static_cast<size_t>(ch)].notches[static_cast<size_t>(n)].coefficients =
                juce::dsp::IIR::Coefficients<float>::makePeakFilter(currentSampleRate,
                                                                    humFreqs[static_cast<size_t>(n)],
                                                                    20.0f,
                                                                    gainLin);
        }
    }
}

void VocalNoiseReducer::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    if (numSamples == 0 || numChannels == 0)
        return;

    if (clearProfileRequested.exchange(false, std::memory_order_acquire))
    {
        std::fill(learnedNoisePower.begin(), learnedNoisePower.end(), 1e-9f);
        learnedFrameCount = 0;
        hasLearnedProfile.store(false, std::memory_order_release);
    }

    const float lowNorm = juce::jlimit(0.0f, 1.0f, currentParams.lowCleanup * 0.01f);
    const float nrNorm = juce::jlimit(0.0f, 1.0f, currentParams.noiseReduction * 0.01f);
    updatePreFilters(lowNorm, nrNorm);

    float peakIn[kMaxChannels] = { 0.0f, 0.0f };
    float peakOut[kMaxChannels] = { 0.0f, 0.0f };

    const int accumMask = static_cast<int>(stftStates[0].outputAccum.size()) - 1;
    const int ringMask = fftSize - 1;

    for (int i = 0; i < numSamples; ++i)
    {
        const float mixVal = smoothMix.getNextValue();
        const float activeVal = smoothActiveGain.getNextValue();
        const float compVal = currentParams.gainComp ? smoothCompGain.getNextValue() : 1.0f;

        float blockInSq = 0.0f;
        float blockWetSq = 0.0f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& st = stftStates[static_cast<size_t>(ch)];
            auto& pf = preFilters[static_cast<size_t>(ch)];

            const float drySample = buffer.getSample(ch, i);
            peakIn[ch] = std::max(peakIn[ch], std::abs(drySample));
            blockInSq += drySample * drySample;

            st.dryDelayLine[static_cast<size_t>(dryDelayWritePos)] = drySample;
            int readDelayIdx = dryDelayWritePos - latencySamples;
            if (readDelayIdx < 0)
                readDelayIdx += dryDelayLength;
            const float alignedDry = st.dryDelayLine[static_cast<size_t>(readDelayIdx)];

            float filtered = pf.hpf.processSample(drySample);
            for (int n = 0; n < kNumHumNotches; ++n)
                filtered = pf.notches[static_cast<size_t>(n)].processSample(filtered);

            st.inputRing[static_cast<size_t>(inputWritePos)] = filtered;

            float wetSample = st.outputAccum[static_cast<size_t>(outputReadPos)];
            st.outputAccum[static_cast<size_t>(outputReadPos)] = 0.0f;

            wetSample *= compVal;
            blockWetSq += wetSample * wetSample;

            const float mixedWet = alignedDry + mixVal * (wetSample - alignedDry);
            const float finalSample = alignedDry + activeVal * (mixedWet - alignedDry);

            buffer.setSample(ch, i, finalSample);
            peakOut[ch] = std::max(peakOut[ch], std::abs(finalSample));
        }

        const float invCh = 1.0f / static_cast<float>(numChannels);
        envInRms = 0.9992f * envInRms + 0.0008f * (blockInSq * invCh);
        envWetRms = 0.9992f * envWetRms + 0.0008f * (blockWetSq * invCh);

        inputWritePos = (inputWritePos + 1) & ringMask;
        outputReadPos = (outputReadPos + 1) & accumMask;
        dryDelayWritePos = (dryDelayWritePos + 1) % dryDelayLength;

        if (--samplesUntilNextHop <= 0)
        {
            processSTFTFrame();
            samplesUntilNextHop = hopSize;
        }
    }

    if (currentParams.gainComp && envInRms > 1e-7f && envWetRms > 1e-7f)
    {
        const float ratio = std::sqrt(envInRms / envWetRms);
        const float gentleTarget = juce::jlimit(0.95f, 1.41f, 1.0f + 0.35f * (ratio - 1.0f));
        smoothCompGain.setTargetValue(gentleTarget);
    }
    else
    {
        smoothCompGain.setTargetValue(1.0f);
    }

    meterInL.store(peakIn[0], std::memory_order_relaxed);
    meterInR.store(numChannels > 1 ? peakIn[1] : peakIn[0], std::memory_order_relaxed);
    meterOutL.store(peakOut[0], std::memory_order_relaxed);
    meterOutR.store(numChannels > 1 ? peakOut[1] : peakOut[0], std::memory_order_relaxed);
}

void VocalNoiseReducer::processSTFTFrame()
{
    const int ringMask = fftSize - 1;
    const int accumMask = static_cast<int>(stftStates[0].outputAccum.size()) - 1;

    for (int ch = 0; ch < currentNumChannels; ++ch)
    {
        auto& st = stftStates[static_cast<size_t>(ch)];
        std::fill(st.fftBuffer.begin(), st.fftBuffer.end(), 0.0f);

        for (int n = 0; n < fftSize; ++n)
        {
            const int readIdx = (inputWritePos + n) & ringMask;
            st.fftBuffer[static_cast<size_t>(n)] = st.inputRing[static_cast<size_t>(readIdx)] * window[static_cast<size_t>(n)];
        }

        fft->performRealOnlyForwardTransform(st.fftBuffer.data(), true);
    }

    float totalFrameEnergy = 1e-12f;
    float vocalBandEnergy = 1e-12f;
    float highBandEnergy = 1e-12f;
    float highFlux = 0.0f;
    float logSum = 0.0f;
    float linSum = 1e-12f;
    int tonalityBins = 0;

    for (int k = 0; k < numBins; ++k)
    {
        float pMax = 0.0f;
        float pAvg = 0.0f;
        for (int ch = 0; ch < currentNumChannels; ++ch)
        {
            const auto& buf = stftStates[static_cast<size_t>(ch)].fftBuffer;
            const float re = buf[static_cast<size_t>(2 * k)];
            const float im = buf[static_cast<size_t>(2 * k + 1)];
            const float p = re * re + im * im;
            pMax = std::max(pMax, p);
            pAvg += p;
        }
        pAvg /= static_cast<float>(currentNumChannels);
        const float linkedPower = 0.65f * pMax + 0.35f * pAvg;
        tempGain[static_cast<size_t>(k)] = linkedPower;

        const float freq = binFrequencies[static_cast<size_t>(k)];
        totalFrameEnergy += linkedPower;

        if (freq >= 120.0f && freq <= 3800.0f)
        {
            vocalBandEnergy += linkedPower;
            logSum += std::log(linkedPower + 1e-12f);
            linSum += linkedPower;
            ++tonalityBins;
        }
        else if (freq > 3800.0f && freq <= 14000.0f)
        {
            highBandEnergy += linkedPower;
            const float diff = linkedPower - prevFramePower[static_cast<size_t>(k)];
            if (diff > 0.0f)
                highFlux += diff;
        }
    }

    float sfm = 1.0f;
    if (tonalityBins > 0)
    {
        const float geomMean = std::exp(logSum / static_cast<float>(tonalityBins));
        const float arithMean = linSum / static_cast<float>(tonalityBins);
        sfm = juce::jlimit(0.0f, 1.0f, geomMean / (arithMean + 1e-12f));
    }

    const float tonality = 1.0f - sfm;
    const float vocalRatio = vocalBandEnergy / totalFrameEnergy;
    const float highRatio = highBandEnergy / totalFrameEnergy;
    const float normalizedHighFlux = highFlux / (highBandEnergy + 1e-9f);

    const bool isConsonantTransient = (highRatio > 0.22f && normalizedHighFlux > 0.32f);
    const bool isNaturalBreath = (tonality < 0.38f && !isConsonantTransient &&
                                  totalFrameEnergy > 1e-7f && vocalRatio > 0.30f && vocalRatio < 0.85f);

    const float vocalLikelihood = juce::jlimit(0.0f, 1.0f,
        0.75f * tonality + (isConsonantTransient ? 0.65f : 0.0f) + 0.35f * vocalRatio);

    const float sensNorm = juce::jlimit(0.0f, 1.0f, currentParams.sensitivity * 0.01f);
    const float nrNorm = juce::jlimit(0.0f, 1.0f, currentParams.noiseReduction * 0.01f);
    const float vocalProtNorm = juce::jlimit(0.0f, 1.0f, currentParams.vocalProtection * 0.01f);
    const float breathProtNorm = juce::jlimit(0.0f, 1.0f, currentParams.breathPreservation * 0.01f);
    const float lowCleanNorm = juce::jlimit(0.0f, 1.0f, currentParams.lowCleanup * 0.01f);
    const float highCleanNorm = juce::jlimit(0.0f, 1.0f, currentParams.highCleanup * 0.01f);
    const float artifactCtrlNorm = juce::jlimit(0.0f, 1.0f, currentParams.artifactControl * 0.01f);

    if (currentParams.learnNoise)
    {
        const float learnAlpha = (learnedFrameCount < 8) ? 0.35f : 0.08f;
        for (int k = 0; k < numBins; ++k)
        {
            const float p = tempGain[static_cast<size_t>(k)];
            learnedNoisePower[static_cast<size_t>(k)] =
                (1.0f - learnAlpha) * learnedNoisePower[static_cast<size_t>(k)] + learnAlpha * (p * 1.20f);
        }
        ++learnedFrameCount;
        if (learnedFrameCount >= 4)
            hasLearnedProfile.store(true, std::memory_order_release);
    }

    const float frameDurationSec = static_cast<float>(hopSize) / static_cast<float>(currentSampleRate);
    const float fastDownAlpha = 1.0f - std::exp(-frameDurationSec / 0.045f);
    const float slowUpTime = 2.5f + vocalLikelihood * 14.0f;
    const float slowUpAlpha = 1.0f - std::exp(-frameDurationSec / slowUpTime);

    const float sensScale = 0.65f + sensNorm * 1.55f;
    const bool useLearned = hasLearnedProfile.load(std::memory_order_acquire);

    for (int k = 0; k < numBins; ++k)
    {
        const float p = tempGain[static_cast<size_t>(k)];
        prevFramePower[static_cast<size_t>(k)] = p;

        float& adap = adaptiveNoisePower[static_cast<size_t>(k)];
        if (p < adap)
            adap += fastDownAlpha * (p - adap);
        else if (currentParams.adaptiveMode && vocalLikelihood < 0.45f)
            adap += slowUpAlpha * (p - adap);

        float estNoise = adap;
        if (useLearned && currentParams.adaptiveMode)
            estNoise = std::max(learnedNoisePower[static_cast<size_t>(k)], adap * 0.85f);
        else if (useLearned)
            estNoise = learnedNoisePower[static_cast<size_t>(k)];
        else if (!currentParams.adaptiveMode)
            estNoise = adap * 0.5f;

        activeNoisePower[static_cast<size_t>(k)] = std::max(1e-11f, estNoise * sensScale);
    }

    const float minFloorDb = -34.0f + artifactCtrlNorm * 20.0f;
    const float globalMinGain = juce::Decibels::decibelsToGain(minFloorDb);

    float sumInputPower = 1e-12f;
    float sumOutputPower = 1e-12f;

    for (int k = 0; k < numBins; ++k)
    {
        const float power = tempGain[static_cast<size_t>(k)];
        const float noiseP = activeNoisePower[static_cast<size_t>(k)];
        const float freq = binFrequencies[static_cast<size_t>(k)];

        const float postSnr = power / noiseP;
        const float instantExcess = std::max(0.0f, postSnr - 1.0f);
        const float priorSnr = 0.90f * (prevPostCleanPower[static_cast<size_t>(k)] / noiseP) + 0.10f * instantExcess;

        float rawGain = priorSnr / (1.0f + priorSnr);

        float harmonicBoost = 0.0f;
        if (k > 1 && k < numBins - 2 && freq >= 80.0f && freq <= 6500.0f)
        {
            const float leftP = tempGain[static_cast<size_t>(k - 1)];
            const float rightP = tempGain[static_cast<size_t>(k + 1)];
            if (power > leftP * 1.15f && power > rightP * 1.15f && postSnr > 1.35f)
                harmonicBoost = 0.55f * vocalProtNorm;
        }

        float formantBoost = 0.0f;
        if (freq >= 280.0f && freq <= 3600.0f && postSnr > 1.15f)
        {
            const float centerNorm = (freq - 1600.0f) / 1700.0f;
            const float bell = std::max(0.0f, 1.0f - centerNorm * centerNorm);
            formantBoost = 0.35f * vocalProtNorm * bell;
        }

        float consonantBoost = 0.0f;
        if (isConsonantTransient && freq >= 3200.0f && freq <= 13500.0f && postSnr > 1.1f)
            consonantBoost = 0.65f * vocalProtNorm;

        float breathFloor = 0.0f;
        if (isNaturalBreath && freq >= 350.0f && freq <= 6500.0f)
            breathFloor = 0.72f * breathProtNorm;

        float bandStrength = nrNorm;
        if (freq < 220.0f)
            bandStrength = juce::jlimit(0.0f, 1.0f, nrNorm * (0.65f + 0.65f * lowCleanNorm));
        else if (freq > 4200.0f)
            bandStrength = juce::jlimit(0.0f, 1.0f, nrNorm * (0.65f + 0.70f * highCleanNorm));

        const float protection = juce::jlimit(0.0f, 0.96f, harmonicBoost + formantBoost + consonantBoost);
        float targetGain = 1.0f - bandStrength * (1.0f - rawGain) * (1.0f - protection);
        targetGain = std::max({ targetGain, globalMinGain, breathFloor });
        targetGain = juce::jlimit(0.02f, 1.0f, targetGain);

        tempGain[static_cast<size_t>(k)] = targetGain;
    }

    const float freqSmoothAmt = 0.15f + 0.35f * artifactCtrlNorm;
    const float attackAlpha = 1.0f - std::exp(-frameDurationSec / 0.003f);
    const float releaseTimeSec = 0.045f + artifactCtrlNorm * 0.165f;
    const float releaseAlpha = 1.0f - std::exp(-frameDurationSec / releaseTimeSec);

    for (int k = 0; k < numBins; ++k)
    {
        const float gPrevBin = tempGain[static_cast<size_t>(std::max(0, k - 1))];
        const float gCurrBin = tempGain[static_cast<size_t>(k)];
        const float gNextBin = tempGain[static_cast<size_t>(std::min(numBins - 1, k + 1))];

        const float neighborAvg = 0.5f * (gPrevBin + gNextBin);
        const float freqSmoothed = (1.0f - freqSmoothAmt) * gCurrBin + freqSmoothAmt * neighborAvg;

        float& gState = smoothedGain[static_cast<size_t>(k)];
        if (freqSmoothed > gState)
            gState += attackAlpha * (freqSmoothed - gState);
        else
            gState += releaseAlpha * (freqSmoothed - gState);

        const float re0 = stftStates[0].fftBuffer[static_cast<size_t>(2 * k)];
        const float im0 = stftStates[0].fftBuffer[static_cast<size_t>(2 * k + 1)];
        const float inP = re0 * re0 + im0 * im0;
        const float outP = inP * gState * gState;

        prevPostCleanPower[static_cast<size_t>(k)] = outP;
        postCleanPowerScratch[static_cast<size_t>(k)] = outP;

        sumInputPower += inP;
        sumOutputPower += outP;
    }

    const float nrRatio = sumOutputPower / sumInputPower;
    const float nrDb = juce::jlimit(0.0f, 36.0f, -juce::Decibels::gainToDecibels(std::sqrt(nrRatio), -36.0f));
    const float prevMeterNr = meterNrDb.load(std::memory_order_relaxed);
    meterNrDb.store(0.75f * prevMeterNr + 0.25f * nrDb, std::memory_order_relaxed);

    updateSpectrumTelemetry(prevFramePower.data(), postCleanPowerScratch.data(), activeNoisePower.data());

    constexpr float olaNorm = 2.0f / 3.0f;

    for (int ch = 0; ch < currentNumChannels; ++ch)
    {
        auto& st = stftStates[static_cast<size_t>(ch)];
        for (int k = 0; k < numBins; ++k)
        {
            const float g = smoothedGain[static_cast<size_t>(k)];
            st.fftBuffer[static_cast<size_t>(2 * k)] *= g;
            st.fftBuffer[static_cast<size_t>(2 * k + 1)] *= g;
        }

        fft->performRealOnlyInverseTransform(st.fftBuffer.data());

        for (int n = 0; n < fftSize; ++n)
        {
            const int writeIdx = (outputReadPos + n) & accumMask;
            st.outputAccum[static_cast<size_t>(writeIdx)] +=
                st.fftBuffer[static_cast<size_t>(n)] * window[static_cast<size_t>(n)] * olaNorm;
        }
    }
}

void VocalNoiseReducer::updateSpectrumTelemetry(const float* prePower, const float* postPower, const float* noisePower)
{
    const float fftScale = 1.0f / static_cast<float>(fftSize * fftSize);
    const juce::SpinLock::ScopedTryLockType lock(spectrumLock);
    if (!lock.isLocked())
        return;

    for (int b = 0; b < kSpectrumBands; ++b)
    {
        const int bin = spectrumBandBinMap[static_cast<size_t>(b)];
        const float preMag = std::sqrt(std::max(1e-14f, prePower[bin] * fftScale));
        const float postMag = std::sqrt(std::max(1e-14f, postPower[bin] * fftScale));
        const float noiseMag = std::sqrt(std::max(1e-14f, noisePower[bin] * fftScale));

        const float preDb = juce::jlimit(-96.0f, 6.0f, juce::Decibels::gainToDecibels(preMag, -96.0f) + 12.0f);
        const float postDb = juce::jlimit(-96.0f, 6.0f, juce::Decibels::gainToDecibels(postMag, -96.0f) + 12.0f);
        const float noiseDb = juce::jlimit(-96.0f, 6.0f, juce::Decibels::gainToDecibels(noiseMag, -96.0f) + 12.0f);

        telemetryPreDb[static_cast<size_t>(b)] = 0.65f * telemetryPreDb[static_cast<size_t>(b)] + 0.35f * preDb;
        telemetryPostDb[static_cast<size_t>(b)] = 0.65f * telemetryPostDb[static_cast<size_t>(b)] + 0.35f * postDb;
        telemetryNoiseDb[static_cast<size_t>(b)] = 0.80f * telemetryNoiseDb[static_cast<size_t>(b)] + 0.20f * noiseDb;
    }
}

void VocalNoiseReducer::copySpectrumData(std::array<float, kSpectrumBands>& preDb,
                                         std::array<float, kSpectrumBands>& postDb,
                                         std::array<float, kSpectrumBands>& noiseDb) const noexcept
{
    const juce::SpinLock::ScopedLockType lock(spectrumLock);
    preDb = telemetryPreDb;
    postDb = telemetryPostDb;
    noiseDb = telemetryNoiseDb;
}

} // namespace vocalpure