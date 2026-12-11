#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

TapeStopAudioProcessor::TapeStopAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout TapeStopAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("tapeStop", 1), "Tape Stop", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("modeSync", 1), "Mode Sync", true));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("syncRange", 1), "Sync Range",
        juce::StringArray { "1/16", "1/8", "1/4", "1/2", "1", "2", "4" }, 3));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("stopTime", 1), "Stop Time",
        juce::NormalisableRange<float>(20.0f, 4000.0f, 1.0f, 0.5f), 650.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("startTime", 1), "Start Time",
        juce::NormalisableRange<float>(20.0f, 2000.0f, 1.0f, 0.5f), 350.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("curve", 1), "Curve",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("drive", 1), "Drive",
        juce::NormalisableRange<float>(0.0f, 12.0f, 0.1f), 6.2f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("hiss", 1), "Hiss",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 22.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("bias", 1), "Bias",
        juce::NormalisableRange<float>(-3.0f, 3.0f, 0.1f), 1.5f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("wow", 1), "Wow",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.32f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("flutter", 1), "Flutter",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.18f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("wear", 1), "Wear",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 45.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mix", 1), "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 70.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("output", 1), "Output",
        juce::NormalisableRange<float>(-18.0f, 12.0f, 0.1f), -6.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("bypass", 1), "Bypass", false));

    return { params.begin(), params.end() };
}

void TapeStopAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    const auto numChannels = static_cast<size_t>(juce::jmax(1, getTotalNumOutputChannels()));

    // 6-second circular buffer per channel
    bufferSize = static_cast<int>(currentSampleRate * 6.0) + 16;
    ringBuffer.assign(numChannels, std::vector<float>(static_cast<size_t>(bufferSize), 0.0f));
    writeIndex = 0;
    stopProgress = 0.0;
    tapeDelaySamples = 0.0;
    wowPhase = 0.0;
    flutterPhase = 0.0;
    audioHoldCounter = 0;

    wearFilters.resize(numChannels);
    hissFilters.resize(numChannels);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = 1;

    for (size_t ch = 0; ch < numChannels; ++ch)
    {
        wearFilters[ch].prepare(spec);
        hissFilters[ch].prepare(spec);
        hissFilters[ch].coefficients = juce::dsp::IIR::Coefficients<float>::makeBandPass(currentSampleRate, 3200.0f, 0.7f);
    }
}

void TapeStopAudioProcessor::releaseResources()
{
    for (auto& buf : ringBuffer)
        std::fill(buf.begin(), buf.end(), 0.0f);
}

bool TapeStopAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == mainOut;
}

float TapeStopAudioProcessor::readCubicHermite(int channel, double delaySamples) const noexcept
{
    const auto& buf = ringBuffer[static_cast<size_t>(channel)];
    const double clampedDelay = juce::jlimit(1.0, static_cast<double>(bufferSize - 4), delaySamples);
    double readPos = static_cast<double>(writeIndex) - clampedDelay;
    while (readPos < 0.0)
        readPos += static_cast<double>(bufferSize);

    const int idx1 = static_cast<int>(readPos) % bufferSize;
    const float frac = static_cast<float>(readPos - std::floor(readPos));

    const int idx0 = (idx1 - 1 + bufferSize) % bufferSize;
    const int idx2 = (idx1 + 1) % bufferSize;
    const int idx3 = (idx1 + 2) % bufferSize;

    const float y0 = buf[static_cast<size_t>(idx0)];
    const float y1 = buf[static_cast<size_t>(idx1)];
    const float y2 = buf[static_cast<size_t>(idx2)];
    const float y3 = buf[static_cast<size_t>(idx3)];

    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

    return ((c3 * frac + c2) * frac + c1) * frac + c0;
}

float TapeStopAudioProcessor::nextNoiseSample() noexcept
{
    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;
    return (static_cast<float>(rngState & 0xFFFFu) / 32768.0f) - 1.0f;
}

void TapeStopAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalIn = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    for (int ch = totalIn; ch < totalOut; ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    const int numChannels = juce::jmin(totalOut, static_cast<int>(ringBuffer.size()));
    const int numSamples = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    // Measure input peak for reel animation & input LED meter
    float inPeak = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
        inPeak = juce::jmax(inPeak, buffer.getMagnitude(ch, 0, numSamples));

    inputLevel.store(juce::jlimit(0.0f, 1.0f, inPeak), std::memory_order_relaxed);

    if (inPeak > 0.0015f)
        audioHoldCounter = static_cast<int>(currentSampleRate * 0.18); // ~180ms smooth hold
    else if (audioHoldCounter > 0)
        audioHoldCounter = juce::jmax(0, audioHoldCounter - numSamples);

    audioPassing.store(audioHoldCounter > 0, std::memory_order_relaxed);

    const bool isBypassed = apvts.getRawParameterValue("bypass")->load() > 0.5f;
    if (isBypassed)
    {
        currentTapeSpeed.store(1.0f, std::memory_order_relaxed);
        outputLevel.store(juce::jlimit(0.0f, 1.0f, inPeak), std::memory_order_relaxed);
        return;
    }

    const bool tapeStopActive = apvts.getRawParameterValue("tapeStop")->load() > 0.5f;
    const bool modeSync = apvts.getRawParameterValue("modeSync")->load() > 0.5f;
    const int syncIdx = static_cast<int>(apvts.getRawParameterValue("syncRange")->load());
    const float stopTimeMs = apvts.getRawParameterValue("stopTime")->load();
    const float startTimeMs = apvts.getRawParameterValue("startTime")->load();
    const float curveVal = apvts.getRawParameterValue("curve")->load();

    const float driveDb = apvts.getRawParameterValue("drive")->load();
    const float hissPct = apvts.getRawParameterValue("hiss")->load();
    const float biasDb = apvts.getRawParameterValue("bias")->load();
    const float wowPct = apvts.getRawParameterValue("wow")->load();
    const float flutterPct = apvts.getRawParameterValue("flutter")->load();
    const float wearPct = apvts.getRawParameterValue("wear")->load();
    const float mixPct = apvts.getRawParameterValue("mix")->load();
    const float outputDb = apvts.getRawParameterValue("output")->load();

    // Host BPM lookup for SYNC mode
    double bpm = 120.0;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto hostBpm = pos->getBpm())
                if (*hostBpm > 20.0 && *hostBpm < 300.0)
                    bpm = *hostBpm;
        }
    }

    static constexpr double beatMultipliers[7] = { 0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0 };
    const double selectedBeats = beatMultipliers[juce::jlimit(0, 6, syncIdx)];
    const double effectiveStopMs = modeSync ? (60000.0 / bpm) * selectedBeats : static_cast<double>(stopTimeMs);

    const double stopStep = 1.0 / juce::jmax(1.0, (effectiveStopMs * 0.001) * currentSampleRate);
    const double startStep = 1.0 / juce::jmax(1.0, (static_cast<double>(startTimeMs) * 0.001) * currentSampleRate);
    const double curveExp = std::pow(2.5, static_cast<double>(curveVal));

    // Wear lowpass cutoff (18 kHz down to 2.2 kHz)
    const float wearCutoff = 18000.0f - (wearPct / 100.0f) * 15800.0f;
    auto wearCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass(currentSampleRate, wearCutoff);
    for (int ch = 0; ch < numChannels; ++ch)
        wearFilters[static_cast<size_t>(ch)].coefficients = wearCoeffs;

    const float driveGain = juce::Decibels::decibelsToGain(driveDb);
    const float biasOffset = (biasDb / 3.0f) * 0.08f;
    const float invTanhDrive = 1.0f / std::tanh(juce::jmax(0.5f, driveGain * 0.45f));
    const float hissGain = (hissPct / 100.0f) * 0.012f;
    const float wetMix = mixPct / 100.0f;
    const float dryMix = 1.0f - wetMix;
    const float outGain = juce::Decibels::decibelsToGain(outputDb);

    // Base delay in samples for wow & flutter modulation headroom
    const double baseModDelay = 0.012 * currentSampleRate;
    const double wowDepth = static_cast<double>(wowPct) * 0.008 * currentSampleRate;
    const double flutterDepth = static_cast<double>(flutterPct) * 0.0018 * currentSampleRate;
    const double wowInc = juce::MathConstants<double>::twoPi * 0.85 / currentSampleRate;
    const double flutterInc = juce::MathConstants<double>::twoPi * 7.4 / currentSampleRate;

    double lastSpeed = 1.0;
    float outPeak = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        // Advance stop/start envelope
        if (tapeStopActive)
            stopProgress = juce::jmin(1.0, stopProgress + stopStep);
        else
            stopProgress = juce::jmax(0.0, stopProgress - startStep);

        const double speed = std::pow(juce::jlimit(0.0, 1.0, 1.0 - stopProgress), curveExp);
        lastSpeed = speed;

        // Accumulate tape lag when speed < 1.0; smoothly catch up when released
        if (tapeStopActive || stopProgress > 0.001)
            tapeDelaySamples = juce::jlimit(0.0, static_cast<double>(bufferSize - 1000), tapeDelaySamples + (1.0 - speed));
        else
            tapeDelaySamples *= 0.996; // smooth catch-up to live signal

        wowPhase += wowInc;
        if (wowPhase > juce::MathConstants<double>::twoPi) wowPhase -= juce::MathConstants<double>::twoPi;
        flutterPhase += flutterInc;
        if (flutterPhase > juce::MathConstants<double>::twoPi) flutterPhase -= juce::MathConstants<double>::twoPi;

        const double modDelay = baseModDelay
            + std::sin(wowPhase) * wowDepth
            + std::sin(flutterPhase) * flutterDepth;

        const double totalDelay = modDelay + tapeDelaySamples;
        const float rawNoise = nextNoiseSample() * hissGain;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer(ch);
            const float dry = data[n];

            // Write incoming sample into ring buffer
            ringBuffer[static_cast<size_t>(ch)][static_cast<size_t>(writeIndex)] = dry;

            // Read pitch-shifted / tape-stopped sample
            float wet = readCubicHermite(ch, totalDelay);

            // Fade out cleanly when completely stopped (speed ~ 0)
            if (speed < 0.015)
                wet *= static_cast<float>(speed / 0.015);

            // Tape saturation (Drive + Bias)
            if (driveDb > 0.05f || std::abs(biasDb) > 0.05f)
            {
                const float driven = wet * driveGain + biasOffset;
                wet = (std::tanh(driven) - std::tanh(biasOffset)) * invTanhDrive;
            }

            // Tape wear (warm HF roll-off)
            wet = wearFilters[static_cast<size_t>(ch)].processSample(wet);

            // Subtle analog hiss
            if (hissGain > 0.00001f)
                wet += hissFilters[static_cast<size_t>(ch)].processSample(rawNoise);

            const float mixed = (dry * dryMix + wet * wetMix) * outGain;
            data[n] = juce::jlimit(-1.0f, 1.0f, mixed);
            outPeak = juce::jmax(outPeak, std::abs(data[n]));
        }

        writeIndex = (writeIndex + 1) % bufferSize;
    }

    currentTapeSpeed.store(static_cast<float>(lastSpeed), std::memory_order_relaxed);
    outputLevel.store(juce::jlimit(0.0f, 1.0f, outPeak), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* TapeStopAudioProcessor::createEditor()
{
    return new TapeStopAudioProcessorEditor(*this);
}

void TapeStopAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void TapeStopAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TapeStopAudioProcessor();
}
