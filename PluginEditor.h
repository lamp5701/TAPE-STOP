#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <array>

class TapeStopLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle style, juce::Slider& slider) override;

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class TapeStopAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit TapeStopAudioProcessorEditor(TapeStopAudioProcessor&);
    ~TapeStopAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void applyPreset(int presetId);
    void drawLedBar(juce::Graphics& g, juce::Rectangle<float> bounds, float level) const;
    void drawVuNeedle(juce::Graphics& g, float speed) const;

    TapeStopAudioProcessor& audioProcessor;
    TapeStopLookAndFeel tapeLnf;

    juce::Image bgPlate;
    juce::Image reelImage;

    // Rotary knobs (11 total)
    juce::Slider stopTimeSlider, startTimeSlider, curveSlider;
    juce::Slider driveSlider, hissSlider, biasSlider, wowSlider, flutterSlider, wearSlider, mixSlider, outputSlider;

    // Sync range slider (1/16 .. 4)
    juce::Slider syncRangeSlider;

    // Buttons & selectors
    juce::ToggleButton tapeStopButton, modeSyncButton, bypassButton;
    juce::TextButton initButton, saveButton;
    juce::ComboBox presetBox, tempoSyncBox;

    juce::ValueTree savedUserPreset;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttachment> stopTimeAtt, startTimeAtt, curveAtt;
    std::unique_ptr<SliderAttachment> driveAtt, hissAtt, biasAtt, wowAtt, flutterAtt, wearAtt, mixAtt, outputAtt;
    std::unique_ptr<SliderAttachment> syncRangeAtt;
    std::unique_ptr<ButtonAttachment> tapeStopAtt, modeSyncAtt, bypassAtt;
    std::unique_ptr<ComboAttachment> tempoSyncAtt;

    float reelAngle = 0.0f;
    float smoothedSpeed = 1.0f;
    float smoothedIn = 0.0f;
    float smoothedOut = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapeStopAudioProcessorEditor)
};
