#include "PluginEditor.h"
#include "BinaryData.h"
#include <cmath>

void TapeStopLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle,
                                           float rotaryEndAngle, juce::Slider&)
{
    const float radius = static_cast<float>(juce::jmin(width, height)) * 0.44f;
    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour(juce::Colours::black.withAlpha(0.7f));
    g.fillEllipse(cx - radius + 1.5f, cy - radius + 3.0f, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient skirtGrad(juce::Colour(0xFF2E2E33), cx - radius, cy - radius,
                                   juce::Colour(0xFF0A0A0C), cx + radius, cy + radius, false);
    g.setGradientFill(skirtGrad);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    g.setColour(juce::Colour(0xFF45454C));
    g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.0f);

    const float capR = radius * 0.64f;
    juce::ColourGradient goldGrad(juce::Colour(0xFFF6DE9C), cx - capR, cy - capR,
                                  juce::Colour(0xFF8A6520), cx + capR, cy + capR, false);
    g.setGradientFill(goldGrad);
    g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
    g.setColour(juce::Colour(0xFFD7B264));
    g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 0.9f);

    const float pLen = capR * 0.88f;
    g.setColour(juce::Colour(0xFF17120A));
    g.drawLine(cx + std::sin(angle) * (capR * 0.12f), cy - std::cos(angle) * (capR * 0.12f),
               cx + std::sin(angle) * pLen, cy - std::cos(angle) * pLen, 2.2f);
}

void TapeStopLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float, float,
                                           juce::Slider::SliderStyle, juce::Slider&)
{
    const float trackY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    g.setColour(juce::Colour(0xFF18181A));
    g.fillRoundedRectangle(static_cast<float>(x), trackY - 3.0f, static_cast<float>(width), 6.0f, 3.0f);

    g.setColour(juce::Colour(0xFFD7B264).withAlpha(0.85f));
    g.fillRoundedRectangle(static_cast<float>(x), trackY - 2.0f,
                           juce::jmax(4.0f, sliderPos - static_cast<float>(x)), 4.0f, 2.0f);

    g.setColour(juce::Colour(0xFFF6DE9C));
    g.fillRoundedRectangle(sliderPos - 5.0f, trackY - 7.0f, 10.0f, 14.0f, 2.5f);
    g.setColour(juce::Colour(0xFF2B200E));
    g.drawRoundedRectangle(sliderPos - 5.0f, trackY - 7.0f, 10.0f, 14.0f, 2.5f, 1.0f);
}

void TapeStopLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                           bool isHover, bool)
{
    const auto bounds = button.getLocalBounds().toFloat();
    const bool on = button.getToggleState();
    const auto id = button.getComponentID();

    if (id == "tapeStop")
    {
        if (on)
        {
            g.setColour(juce::Colour(0xFFFF3B1F).withAlpha(0.38f));
            g.fillEllipse(bounds.reduced(2.0f));
            g.setColour(juce::Colour(0xFFFFB74D).withAlpha(0.95f));
            g.drawEllipse(bounds.reduced(4.0f), 2.5f);
        }
        else if (isHover)
        {
            g.setColour(juce::Colours::white.withAlpha(0.10f));
            g.fillEllipse(bounds.reduced(5.0f));
        }
    }
    else if (id == "modeSync")
    {
        const float leftW = bounds.getWidth() * 0.44f;
        auto syncRect = bounds.withWidth(leftW);
        auto msRect = bounds.withLeft(bounds.getRight() - leftW);

        g.setColour(on ? juce::Colour(0xFFF6DE9C) : juce::Colour(0xFF252529));
        g.fillRoundedRectangle(syncRect, 3.5f);
        g.setColour(on ? juce::Colour(0xFF1A140A) : juce::Colour(0xFFA0A0A8));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("SYNC", syncRect, juce::Justification::centred);

        g.setColour(!on ? juce::Colour(0xFFF6DE9C) : juce::Colour(0xFF252529));
        g.fillRoundedRectangle(msRect, 3.5f);
        g.setColour(!on ? juce::Colour(0xFF1A140A) : juce::Colour(0xFFA0A0A8));
        g.drawText("MS", msRect, juce::Justification::centred);
    }
    else if (id == "bypass")
    {
        if (on)
        {
            g.setColour(juce::Colour(0xFFB91C1C).withAlpha(0.75f));
            g.fillRoundedRectangle(bounds, 4.0f);
            g.setColour(juce::Colours::white);
            g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
            g.drawText("BYPASSED", bounds, juce::Justification::centred);
        }
        else if (isHover)
        {
            g.setColour(juce::Colours::white.withAlpha(0.12f));
            g.fillRoundedRectangle(bounds, 4.0f);
        }
    }
}

TapeStopAudioProcessorEditor::TapeStopAudioProcessorEditor(TapeStopAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    bgPlate = juce::ImageCache::getFromMemory(BinaryData::bg_plate_png, BinaryData::bg_plate_pngSize);
    reelImage = juce::ImageCache::getFromMemory(BinaryData::tape_reel_png, BinaryData::tape_reel_pngSize);

    auto setupKnob = [this](juce::Slider& s)
    {
        s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        s.setLookAndFeel(&tapeLnf);
        addAndMakeVisible(s);
    };

    for (auto* s : { &stopTimeSlider, &startTimeSlider, &curveSlider,
                     &driveSlider, &hissSlider, &biasSlider,
                     &wowSlider, &flutterSlider, &wearSlider, &mixSlider, &outputSlider })
        setupKnob(*s);

    syncRangeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    syncRangeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    syncRangeSlider.setLookAndFeel(&tapeLnf);
    addAndMakeVisible(syncRangeSlider);

    tapeStopButton.setComponentID("tapeStop");
    modeSyncButton.setComponentID("modeSync");
    bypassButton.setComponentID("bypass");

    for (auto* b : { &tapeStopButton, &modeSyncButton, &bypassButton })
    {
        b->setLookAndFeel(&tapeLnf);
        addAndMakeVisible(b);
    }

    initButton.setButtonText("INIT");
    saveButton.setButtonText("SAVE");
    for (auto* tb : { &initButton, &saveButton })
    {
        tb->setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        tb->setColour(juce::TextButton::textColourOffId, juce::Colours::transparentBlack);
        addAndMakeVisible(tb);
    }

    initButton.onClick = [this] { applyPreset(1); presetBox.setSelectedId(1, juce::dontSendNotification); };
    saveButton.onClick = [this] { savedUserPreset = audioProcessor.apvts.copyState(); };

    presetBox.addItem("Default - Soft Brake", 1);
    presetBox.addItem("Vinyl Scratch", 2);
    presetBox.addItem("Lo-Fi Cassette", 3);
    presetBox.addItem("Heavy Tape Crush", 4);
    presetBox.addItem("User Saved", 5);
    presetBox.setSelectedId(1, juce::dontSendNotification);
    presetBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF1A1A1D));
    presetBox.setColour(juce::ComboBox::textColourId, juce::Colour(0xFFE5C376));
    presetBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xFF5A4B2C));
    presetBox.onChange = [this] { applyPreset(presetBox.getSelectedId()); };
    addAndMakeVisible(presetBox);

    tempoSyncBox.addItem("1/16 • 16TH NOTE", 1);
    tempoSyncBox.addItem("1/8 • 8TH NOTE", 2);
    tempoSyncBox.addItem("1/4 • 4 COMPASSES", 3);
    tempoSyncBox.addItem("1/2 • HALF BAR", 4);
    tempoSyncBox.addItem("1 • FULL BAR", 5);
    tempoSyncBox.addItem("2 • 2 BARS", 6);
    tempoSyncBox.addItem("4 • 4 BARS", 7);
    tempoSyncBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF1A1A1D));
    tempoSyncBox.setColour(juce::ComboBox::textColourId, juce::Colour(0xFFE5C376));
    tempoSyncBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xFF5A4B2C));
    addAndMakeVisible(tempoSyncBox);

    stopTimeAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "stopTime", stopTimeSlider);
    startTimeAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "startTime", startTimeSlider);
    curveAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "curve", curveSlider);
    driveAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "drive", driveSlider);
    hissAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "hiss", hissSlider);
    biasAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "bias", biasSlider);
    wowAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "wow", wowSlider);
    flutterAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "flutter", flutterSlider);
    wearAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "wear", wearSlider);
    mixAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "mix", mixSlider);
    outputAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "output", outputSlider);
    syncRangeAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "syncRange", syncRangeSlider);

    tapeStopAtt = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "tapeStop", tapeStopButton);
    modeSyncAtt = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "modeSync", modeSyncButton);
    bypassAtt = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "bypass", bypassButton);
    tempoSyncAtt = std::make_unique<ComboAttachment>(audioProcessor.apvts, "syncRange", tempoSyncBox);

    savedUserPreset = audioProcessor.apvts.copyState();
    setSize(1024, 576);
    startTimerHz(60);
}

TapeStopAudioProcessorEditor::~TapeStopAudioProcessorEditor()
{
    for (auto* s : { &stopTimeSlider, &startTimeSlider, &curveSlider,
                     &driveSlider, &hissSlider, &biasSlider,
                     &wowSlider, &flutterSlider, &wearSlider, &mixSlider, &outputSlider,
                     &syncRangeSlider })
        s->setLookAndFeel(nullptr);

    for (auto* b : { &tapeStopButton, &modeSyncButton, &bypassButton })
        b->setLookAndFeel(nullptr);
}

void TapeStopAudioProcessorEditor::applyPreset(int presetId)
{
    if (presetId == 5 && savedUserPreset.isValid())
    {
        audioProcessor.apvts.replaceState(savedUserPreset);
        return;
    }

    auto setParam = [this](const char* id, float value)
    {
        if (auto* p = audioProcessor.apvts.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(value));
    };

    if (presetId == 1) // Default - Soft Brake
    {
        setParam("modeSync", 1.0f); setParam("syncRange", 3.0f);
        setParam("stopTime", 650.0f); setParam("startTime", 350.0f); setParam("curve", 0.0f);
        setParam("drive", 6.2f); setParam("hiss", 22.0f); setParam("bias", 1.5f);
        setParam("wow", 0.32f); setParam("flutter", 0.18f); setParam("wear", 45.0f);
        setParam("mix", 70.0f); setParam("output", -6.0f);
    }
    else if (presetId == 2) // Vinyl Scratch
    {
        setParam("modeSync", 0.0f); setParam("stopTime", 140.0f); setParam("startTime", 90.0f);
        setParam("curve", -0.6f); setParam("drive", 2.0f); setParam("hiss", 8.0f);
        setParam("bias", 0.0f); setParam("wow", 0.10f); setParam("flutter", 0.05f);
        setParam("wear", 15.0f); setParam("mix", 100.0f); setParam("output", 0.0f);
    }
    else if (presetId == 3) // Lo-Fi Cassette
    {
        setParam("modeSync", 1.0f); setParam("syncRange", 4.0f);
        setParam("stopTime", 1200.0f); setParam("startTime", 500.0f); setParam("curve", 0.4f);
        setParam("drive", 7.8f); setParam("hiss", 52.0f); setParam("bias", -1.2f);
        setParam("wow", 0.68f); setParam("flutter", 0.45f); setParam("wear", 78.0f);
        setParam("mix", 85.0f); setParam("output", -3.0f);
    }
    else if (presetId == 4) // Heavy Tape Crush
    {
        setParam("modeSync", 1.0f); setParam("syncRange", 5.0f);
        setParam("stopTime", 2200.0f); setParam("startTime", 750.0f); setParam("curve", 0.65f);
        setParam("drive", 11.2f); setParam("hiss", 35.0f); setParam("bias", 2.4f);
        setParam("wow", 0.48f); setParam("flutter", 0.35f); setParam("wear", 62.0f);
        setParam("mix", 95.0f); setParam("output", -8.0f);
    }
}

void TapeStopAudioProcessorEditor::timerCallback()
{
    const float targetSpeed = audioProcessor.getTapeSpeed();
    smoothedSpeed += (targetSpeed - smoothedSpeed) * 0.25f;

    smoothedIn += (audioProcessor.getInputLevel() - smoothedIn) * 0.32f;
    smoothedOut += (audioProcessor.getOutputLevel() - smoothedOut) * 0.32f;

    // Reels rotate ONLY when audio is passing through the plugin (and not bypassed)
    if (audioProcessor.isAudioPassing() && !bypassButton.getToggleState())
    {
        reelAngle += 0.065f * smoothedSpeed;
        if (reelAngle >= juce::MathConstants<float>::twoPi)
            reelAngle -= juce::MathConstants<float>::twoPi;
    }

    repaint();
}

void TapeStopAudioProcessorEditor::drawVuNeedle(juce::Graphics& g, float speed) const
{
    // VU needle pivot inside 1024x576 bg_plate.png (x: 768..954, y: 141..231)
    const float cx = 861.0f;
    const float cy = 224.0f;
    const float needleLen = 72.0f;

    const float clamped = juce::jlimit(0.0f, 1.0f, speed);
    const float angle = -0.78f + clamped * 1.48f;

    g.setColour(juce::Colours::black.withAlpha(0.35f));
    g.drawLine(cx + 1.5f, cy + 1.5f,
               cx + 1.5f + std::sin(angle) * needleLen,
               cy + 1.5f - std::cos(angle) * needleLen, 2.2f);

    g.setColour(juce::Colour(0xFFCC1B1B));
    g.drawLine(cx, cy,
               cx + std::sin(angle) * needleLen,
               cy - std::cos(angle) * needleLen, 2.0f);

    g.setColour(juce::Colour(0xFF1A1815));
    g.fillEllipse(cx - 6.0f, cy - 6.0f, 12.0f, 12.0f);
}

void TapeStopAudioProcessorEditor::drawLedBar(juce::Graphics& g, juce::Rectangle<float> bounds, float level) const
{
    constexpr int numSegments = 12;
    const float segW = bounds.getWidth() / static_cast<float>(numSegments);
    const int lit = static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, level * 1.35f) * numSegments));

    for (int i = 0; i < numSegments; ++i)
    {
        auto r = juce::Rectangle<float>(bounds.getX() + static_cast<float>(i) * segW + 1.0f,
                                        bounds.getY(), segW - 2.0f, bounds.getHeight());
        if (i < lit)
            g.setColour(i >= 10 ? juce::Colour(0xFFEF4444) : juce::Colour(0xFFF59E0B));
        else
            g.setColour(juce::Colour(0xFF28231A));
        g.fillRoundedRectangle(r, 1.0f);
    }
}

void TapeStopAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xFF0E0E10));

    if (bgPlate.isValid())
        g.drawImage(bgPlate, getLocalBounds().toFloat());

    // Draw both rotating metallic tape reels at (189, 259) and (455, 259)
    if (reelImage.isValid())
    {
        const float halfW = static_cast<float>(reelImage.getWidth()) * 0.5f;
        const float halfH = static_cast<float>(reelImage.getHeight()) * 0.5f;

        auto leftXform = juce::AffineTransform::rotation(reelAngle, halfW, halfH)
                             .translated(189.0f - halfW, 259.0f - halfH);
        g.drawImageTransformed(reelImage, leftXform, false);

        auto rightXform = juce::AffineTransform::rotation(reelAngle * 0.98f, halfW, halfH)
                              .translated(455.0f - halfW, 259.0f - halfH);
        g.drawImageTransformed(reelImage, rightXform, false);
    }

    drawVuNeedle(g, smoothedSpeed);
    drawLedBar(g, { 79.0f, 544.0f, 70.0f, 9.0f }, smoothedIn);
    drawLedBar(g, { 216.0f, 544.0f, 70.0f, 9.0f }, smoothedOut);
}

void TapeStopAudioProcessorEditor::resized()
{
    presetBox.setBounds(404, 44, 214, 28);
    initButton.setBounds(775, 42, 50, 30);
    saveButton.setBounds(832, 42, 52, 30);
    bypassButton.setBounds(894, 42, 86, 30);

    tapeStopButton.setBounds(681 - 46, 181 - 46, 92, 92);
    modeSyncButton.setBounds(630, 257, 102, 24);
    tempoSyncBox.setBounds(622, 303, 120, 22);
    syncRangeSlider.setBounds(620, 344, 124, 18);

    // Lower Tape Stop knobs
    stopTimeSlider.setBounds(641 - 24, 391 - 24, 48, 48);
    startTimeSlider.setBounds(711 - 24, 392 - 24, 48, 48);
    curveSlider.setBounds(673 - 24, 467 - 24, 48, 48);

    // 8 Tape Parameters knobs (symmetrical 3-column grid)
    driveSlider.setBounds(793 - 24, 294 - 24, 48, 48);
    hissSlider.setBounds(858 - 24, 294 - 24, 48, 48);
    biasSlider.setBounds(923 - 24, 294 - 24, 48, 48);

    wowSlider.setBounds(793 - 24, 376 - 24, 48, 48);
    flutterSlider.setBounds(858 - 24, 376 - 24, 48, 48);
    wearSlider.setBounds(923 - 24, 376 - 24, 48, 48);

    mixSlider.setBounds(793 - 24, 460 - 24, 48, 48);
    outputSlider.setBounds(923 - 24, 460 - 24, 48, 48);
}
