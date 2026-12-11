#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <cstdint>
#include <vector>

class TapeStopAudioProcessor : public juce::AudioProcessor
{
public:
    TapeStopAudioProcessor();
    ~TapeStopAudioProcessor() override = default;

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
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    float getInputLevel() const noexcept { return inputLevel.load(std::memory_order_relaxed); }
    float getOutputLevel() const noexcept { return outputLevel.load(std::memory_order_relaxed); }
    float getTapeSpeed() const noexcept { return currentTapeSpeed.load(std::memory_order_relaxed); }
    bool isAudioPassing() const noexcept { return audioPassing.load(std::memory_order_relaxed); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    float readCubicHermite(int channel, double delaySamples) const noexcept;
    float nextNoiseSample() noexcept;

    std::vector<std::vector<float>> ringBuffer;
    int bufferSize = 0;
    int writeIndex = 0;

    std::vector<juce::dsp::IIR::Filter<float>> wearFilters;
    std::vector<juce::dsp::IIR::Filter<float>> hissFilters;

    double currentSampleRate = 44100.0;
    double stopProgress = 0.0;       // 0.0 = playing full speed, 1.0 = fully stopped
    double tapeDelaySamples = 0.0;   // accumulated delay offset during tape slowdown
    double wowPhase = 0.0;
    double flutterPhase = 0.0;
    std::uint32_t rngState = 0x12345678u;

    int audioHoldCounter = 0;

    std::atomic<float> inputLevel { 0.0f };
    std::atomic<float> outputLevel { 0.0f };
    std::atomic<float> currentTapeSpeed { 1.0f };
    std::atomic<bool> audioPassing { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapeStopAudioProcessor)
};
