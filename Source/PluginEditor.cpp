#include "PluginEditor.h"
#include "PluginProcessor.h"
#include <BinaryData.h>

// =============================================================================
// Helpers
// =============================================================================
static juce::Colour bandCol(int idx) { return juce::Colour(TntColours::bandColour[idx]); }

static juce::String freqToString(float hz)
{
    if (hz >= 1000.0f)
        return juce::String(hz / 1000.0f, 1) + " kHz";
    return juce::String(static_cast<int>(hz)) + " Hz";
}

static juce::String gainToString(float db)
{
    if (db >= 0.0f)
        return "+" + juce::String(db, 1) + " dB";
    return juce::String(db, 1) + " dB";
}

static juce::Image getReferenceArtwork()
{
    static juce::Image image = juce::ImageCache::getFromMemory(
        BinaryData::TransientRef_png, BinaryData::TransientRef_pngSize);
    return image;
}

static juce::Image getTransientLogo()
{
    static juce::Image image = juce::ImageCache::getFromMemory(
        BinaryData::Logo_png, BinaryData::Logo_pngSize);
    return image;
}

static const char* bandPrefix(int bandIndex)
{
    static const char* prefixes[] = {
        "band1_", "band2_", "band3_", "band4_", "band5_", "band6_", "band7_"
    };
    return prefixes[juce::jlimit(0, TntCqAudioProcessor::NumBands - 1, bandIndex)];
}

// =============================================================================
// TntLookAndFeel
// =============================================================================
TntLookAndFeel::TntLookAndFeel()
{
    setColour(juce::ToggleButton::tickColourId,
              juce::Colour(TntColours::gold));
    setColour(juce::ToggleButton::tickDisabledColourId,
              juce::Colour(TntColours::goldDim));
    setColour(juce::ComboBox::backgroundColourId,
              juce::Colour(TntColours::surface));
    setColour(juce::ComboBox::textColourId,
              juce::Colour(TntColours::text));
    setColour(juce::ComboBox::outlineColourId,
              juce::Colour(TntColours::goldDim));
    setColour(juce::ComboBox::arrowColourId,
              juce::Colour(TntColours::gold));
    setColour(juce::ComboBox::buttonColourId,
              juce::Colour(TntColours::gold));
    setColour(juce::PopupMenu::backgroundColourId,
              juce::Colour(TntColours::surface));
    setColour(juce::PopupMenu::textColourId,
              juce::Colour(TntColours::text));
    setColour(juce::PopupMenu::highlightedBackgroundColourId,
              juce::Colour(TntColours::gold).withAlpha(0.22f));
    setColour(juce::PopupMenu::highlightedTextColourId,
              juce::Colour(TntColours::text));
    setColour(juce::Slider::textBoxTextColourId,
              juce::Colour(TntColours::text));
    setColour(juce::Slider::textBoxOutlineColourId,
              juce::Colour(0x00000000));
}

void TntLookAndFeel::drawToggleButton(juce::Graphics& g,
                                       juce::ToggleButton& button,
                                       bool /*shouldDrawButtonAsHighlighted*/,
                                       bool /*shouldDrawButtonAsDown*/)
{
    auto bounds = button.getLocalBounds().toFloat();
    float r = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.40f;
    auto centre = bounds.getCentre();
    juce::Rectangle<float> dot(centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);

    juce::Colour onColour = button.findColour(juce::ToggleButton::tickColourId);

    if (button.getToggleState())
    {
        g.setColour(onColour.withAlpha(0.15f));
        g.fillEllipse(dot.expanded(6.0f));
        g.setColour(onColour.withAlpha(0.3f));
        g.fillEllipse(dot.expanded(2.0f));
        g.setColour(onColour);
        g.fillEllipse(dot);
    }
    else
    {
        g.setColour(juce::Colour(TntColours::goldDim));
        g.drawEllipse(dot, 1.0f);
    }
}

void TntLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height,
                                   bool /*isButtonDown*/, int /*buttonX*/, int /*buttonY*/,
                                   int /*buttonW*/, int /*buttonH*/,
                                   juce::ComboBox& /*box*/)
{
    auto b = juce::Rectangle<int>(0, 0, width, height).toFloat().reduced(1.0f);
    g.setColour(juce::Colour(TntColours::surface));
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(juce::Colour(TntColours::goldDim));
    g.drawRoundedRectangle(b, 4.0f, 1.0f);

    float arrowSize = 4.0f;
    float arrowX = b.getRight() - 8.0f;
    float arrowY = b.getCentreY();
    juce::Path arrow;
    arrow.addTriangle(arrowX - arrowSize, arrowY - arrowSize * 0.6f,
                      arrowX + arrowSize, arrowY - arrowSize * 0.6f,
                      arrowX, arrowY + arrowSize * 0.6f);
    g.setColour(juce::Colour(TntColours::gold));
    g.fillPath(arrow);
}

void TntLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    auto b = box.getLocalBounds().reduced(1);
    label.setBounds(b.getX() + 5, b.getY(), b.getWidth() - 16, b.getHeight());
    label.setFont(juce::Font(juce::FontOptions(TntTypography::body)));
    label.setJustificationType(juce::Justification::centredLeft);
}

// =============================================================================
// SidebarComponent (not used in final UI, kept for compilation)
// =============================================================================
SidebarComponent::SidebarComponent()
{
    logoLabel.setText("TNT CQ", juce::dontSendNotification);
    logoLabel.setFont(juce::Font(juce::FontOptions(TntTypography::display, juce::Font::bold)));
    logoLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::gold));
    logoLabel.setJustificationType(juce::Justification::left);
    addAndMakeVisible(logoLabel);

    subBrandLabel.setText("CONSTANT-Q EQUALIZER", juce::dontSendNotification);
    subBrandLabel.setFont(juce::Font(juce::FontOptions(TntTypography::caption)));
    subBrandLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::textMuted));
    subBrandLabel.setJustificationType(juce::Justification::left);
    addAndMakeVisible(subBrandLabel);

    presetSectionLabel.setText("PRESETS", juce::dontSendNotification);
    presetSectionLabel.setFont(juce::Font(juce::FontOptions(TntTypography::caption)));
    presetSectionLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::textMuted));
    addAndMakeVisible(presetSectionLabel);

    presetCombo.addItem("Default Preset", 1);
    presetCombo.addItem("Low Cut Cleanup", 2);
    presetCombo.addItem("Vocal Presence", 3);
    presetCombo.addItem("Mix Polish", 4);
    presetCombo.addItem("Air Lift", 5);
    presetCombo.setSelectedId(1, juce::dontSendNotification);
    addAndMakeVisible(presetCombo);

    prevPresetBtn.setButtonText("<");
    prevPresetBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(TntColours::surface));
    prevPresetBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::textDim));
    addAndMakeVisible(prevPresetBtn);

    nextPresetBtn.setButtonText(">");
    nextPresetBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(TntColours::surface));
    nextPresetBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::textDim));
    addAndMakeVisible(nextPresetBtn);

    addPresetBtn.setButtonText("+");
    addPresetBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0x00000000));
    addPresetBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::textDim));
    addAndMakeVisible(addPresetBtn);

    deletePresetBtn.setButtonText("x");
    deletePresetBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0x00000000));
    deletePresetBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::textDim));
    addAndMakeVisible(deletePresetBtn);

    loadPresetBtn.setButtonText("S");
    loadPresetBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0x00000000));
    loadPresetBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::textDim));
    addAndMakeVisible(loadPresetBtn);

    aboutSectionLabel.setText("ABOUT", juce::dontSendNotification);
    aboutSectionLabel.setFont(juce::Font(juce::FontOptions(TntTypography::caption)));
    aboutSectionLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::textMuted));
    addAndMakeVisible(aboutSectionLabel);

    aboutDescLabel.setText("6-band constant-Q EQ with compact analyzer view.",
                          juce::dontSendNotification);
    aboutDescLabel.setFont(juce::Font(juce::FontOptions(TntTypography::body)));
    aboutDescLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::textDim));
    aboutDescLabel.setJustificationType(juce::Justification::topLeft);
    addAndMakeVisible(aboutDescLabel);

    versionLabel.setText("v1.0.0", juce::dontSendNotification);
    versionLabel.setFont(juce::Font(juce::FontOptions(TntTypography::caption)));
    versionLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::textMuted));
    addAndMakeVisible(versionLabel);

    brandingLabel.setText("tntmaster.click", juce::dontSendNotification);
    brandingLabel.setFont(juce::Font(juce::FontOptions(TntTypography::caption, juce::Font::underlined)));
    brandingLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::goldDim));
    brandingLabel.setJustificationType(juce::Justification::left);
    addAndMakeVisible(brandingLabel);
}

void SidebarComponent::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(TntColours::sidebar));
    g.fillRect(b);
    g.setColour(juce::Colour(TntColours::border));
    g.drawLine(b.getRight() - 0.5f, 0.0f, b.getRight() - 0.5f, b.getBottom(), 1.0f);
}

void SidebarComponent::resized()
{
    auto area = getLocalBounds().reduced(TntSpacing::md, TntSpacing::sm);
    logoLabel.setBounds(area.removeFromTop(28));
    subBrandLabel.setBounds(area.removeFromTop(14));
    area.removeFromTop(TntSpacing::sm);

    presetSectionLabel.setBounds(area.removeFromTop(14));
    auto presetRow = area.removeFromTop(26);
    prevPresetBtn.setBounds(presetRow.removeFromLeft(24).reduced(1));
    nextPresetBtn.setBounds(presetRow.removeFromRight(24).reduced(1));
    presetCombo.setBounds(presetRow.reduced(2, 2));

    auto presetIcons = area.removeFromTop(24);
    int iconW = 24;
    addPresetBtn.setBounds(presetIcons.removeFromLeft(iconW).reduced(2));
    deletePresetBtn.setBounds(presetIcons.removeFromLeft(iconW).reduced(2));
    loadPresetBtn.setBounds(presetIcons.removeFromLeft(iconW).reduced(2));

    area.removeFromTop(TntSpacing::sm);
    aboutSectionLabel.setBounds(area.removeFromTop(14));
    aboutDescLabel.setBounds(area.removeFromTop(36));
    versionLabel.setBounds(area.removeFromTop(14));
    brandingLabel.setBounds(area.getX(), area.getBottom() - 14, area.getWidth(), 14);
}

// =============================================================================
// OutputMeterComponent
// =============================================================================
OutputMeterComponent::OutputMeterComponent(TntCqAudioProcessor& proc)
    : processorRef(proc)
{
    outputLabel.setText("OUTPUT", juce::dontSendNotification);
    outputLabel.setFont(juce::Font(juce::FontOptions(TntTypography::caption)));
    outputLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::textMuted));
    outputLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(outputLabel);

    outputValueLabel.setText("0.0 dB", juce::dontSendNotification);
    outputValueLabel.setFont(juce::Font(juce::FontOptions(TntTypography::body, juce::Font::bold)));
    outputValueLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::gold));
    outputValueLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(outputValueLabel);

    outputGainFader.setSliderStyle(juce::Slider::LinearVertical);
    outputGainFader.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    outputGainFader.setColour(juce::Slider::trackColourId, juce::Colour(TntColours::surface));
    outputGainFader.setColour(juce::Slider::backgroundColourId, juce::Colour(0x00000000));
    outputGainFader.setColour(juce::Slider::thumbColourId, juce::Colour(TntColours::gold));
    addAndMakeVisible(outputGainFader);

    faderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "output_gain", outputGainFader);

    startTimerHz(30);
}

OutputMeterComponent::~OutputMeterComponent()
{
    stopTimer();
}

void OutputMeterComponent::timerCallback()
{
    levelDbL = processorRef.getOutputLevelDb(0);
    levelDbR = processorRef.getOutputLevelDb(1);

    float avgDb = (levelDbL + levelDbR) * 0.5f;
    if (avgDb <= -100.0f)
        outputValueLabel.setText("-inf dB", juce::dontSendNotification);
    else
        outputValueLabel.setText(gainToString(avgDb), juce::dontSendNotification);

    repaint();
}

void OutputMeterComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(juce::Colour(TntColours::sidebar));
    g.fillRect(bounds);
    g.setColour(juce::Colour(TntColours::border));
    g.drawLine(bounds.getX(), 0.0f, bounds.getX(), bounds.getBottom(), 1.0f);

    auto meterArea = juce::Rectangle<float>(
        4.0f, outputValueLabel.getBottom() + 8.0f,
        bounds.getWidth() - 8.0f,
        bounds.getHeight() - outputValueLabel.getBottom() - 40.0f);

    if (meterArea.getHeight() < 10.0f)
        return;

    float meterW = (meterArea.getWidth() - 4.0f) * 0.5f;
    auto leftMeter  = juce::Rectangle<float>(meterArea.getX(), meterArea.getY(),
                                              meterW, meterArea.getHeight());
    auto rightMeter = juce::Rectangle<float>(meterArea.getX() + meterW + 4.0f,
                                              meterArea.getY(), meterW, meterArea.getHeight());

    auto drawMeter = [&](juce::Rectangle<float> rect, float levelDb)
    {
        float normLevel = juce::jlimit(0.0f, 1.0f, (levelDb + 60.0f) / 72.0f);
        float fillY = rect.getBottom() - normLevel * rect.getHeight();

        const int numSegs = 36;
        float segH = rect.getHeight() / static_cast<float>(numSegs);

        for (int i = 0; i < numSegs; ++i)
        {
            float segTop = rect.getY() + i * segH;
            float segDb = 12.0f - (static_cast<float>(i) / static_cast<float>(numSegs)) * 72.0f;

            juce::Colour segCol;
            if (segDb > 0.0f)
                segCol = juce::Colour(TntColours::vuRed);
            else if (segDb > -12.0f)
                segCol = juce::Colour(TntColours::vuYellow);
            else
                segCol = juce::Colour(TntColours::vuGreen);

            bool lit = segTop >= fillY - segH * 0.5f;
            if (lit)
            {
                g.setColour(segCol);
                g.fillRect(rect.getX() + 1.0f, segTop + 1.0f,
                          rect.getWidth() - 2.0f, segH - 1.0f);
                // Subtle glow on lit segments
                g.setColour(segCol.withAlpha(0.15f));
                g.fillRect(rect.getX(), segTop, rect.getWidth(), segH);
            }
            else
            {
                g.setColour(segCol.withAlpha(0.10f));
                g.fillRect(rect.getX() + 1.0f, segTop + 1.0f,
                          rect.getWidth() - 2.0f, segH - 1.0f);
            }
        }

        g.setColour(juce::Colour(TntColours::border));
        g.drawRect(rect, 1.0f);
    };

    drawMeter(leftMeter, levelDbL);
    drawMeter(rightMeter, levelDbR);
}

void OutputMeterComponent::resized()
{
    auto area = getLocalBounds().reduced(2, TntSpacing::sm);
    outputLabel.setBounds(area.removeFromTop(14));
    outputValueLabel.setBounds(area.removeFromTop(28));
    area.removeFromTop(TntSpacing::sm);

    float faderX = getWidth() / 2.0f - 4.0f;
    outputGainFader.setBounds(static_cast<int>(faderX),
                               outputValueLabel.getBottom() + TntSpacing::xs,
                               8,
                               getHeight() - outputValueLabel.getBottom() - TntSpacing::md);
}

// =============================================================================
// TopBarComponent
// =============================================================================
TopBarComponent::TopBarComponent()
{
    // Single logo label: "TNT CQ"
    logoLabel.setText("TNT CQ", juce::dontSendNotification);
    logoLabel.setFont(juce::Font(juce::FontOptions(TntTypography::display, juce::Font::bold)));
    logoLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::gold));
    logoLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(logoLabel);

    subBrandLabel.setText("CONSTANT-Q EQUALIZER", juce::dontSendNotification);
    subBrandLabel.setFont(juce::Font(juce::FontOptions(TntTypography::caption)));
    subBrandLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::textMuted));
    subBrandLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(subBrandLabel);

    presetCombo.addItem("Default Preset", 1);
    presetCombo.addItem("Low Cut Cleanup", 2);
    presetCombo.addItem("Vocal Presence", 3);
    presetCombo.addItem("Mix Polish", 4);
    presetCombo.addItem("Air Lift", 5);
    presetCombo.setSelectedId(1, juce::dontSendNotification);
    addAndMakeVisible(presetCombo);

    prevPresetBtn.setButtonText("<");
    prevPresetBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0x00000000));
    prevPresetBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::textDim));
    addAndMakeVisible(prevPresetBtn);

    nextPresetBtn.setButtonText(">");
    nextPresetBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0x00000000));
    nextPresetBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::textDim));
    addAndMakeVisible(nextPresetBtn);

    presetNameLabel.setText("Default Preset", juce::dontSendNotification);
    presetNameLabel.setFont(juce::Font(juce::FontOptions(TntTypography::title)));
    presetNameLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::text));
    presetNameLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(presetNameLabel);

    saveBtn.setButtonText("Save");
    saveBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0x00000000));
    saveBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::textDim));
    addAndMakeVisible(saveBtn);

    deletePresetBtn.setButtonText("x");
    deletePresetBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0x00000000));
    deletePresetBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::textDim));
    addAndMakeVisible(deletePresetBtn);

    expandBtn.setButtonText("EXPAND");
    expandBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(TntColours::surface));
    expandBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::text));
    addAndMakeVisible(expandBtn);

    abBtn.setButtonText("A / B");
    abBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(TntColours::surface));
    abBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::text));
    abBtn.setClickingTogglesState(true);
    addAndMakeVisible(abBtn);

    bypassToggle.setButtonText({});
    bypassToggle.setColour(juce::ToggleButton::tickColourId, juce::Colour(TntColours::gold));
    addAndMakeVisible(bypassToggle);

    smoothToggle.setButtonText("SMOOTH");
    smoothToggle.setColour(juce::ToggleButton::tickColourId, juce::Colour(TntColours::goldBright));
    smoothToggle.setColour(juce::ToggleButton::textColourId, juce::Colour(TntColours::textDim));
    smoothToggle.setLookAndFeel(&getLookAndFeel());
    addAndMakeVisible(smoothToggle);
}

void TopBarComponent::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(TntColours::bg));
    g.fillRect(b);
    g.setColour(juce::Colour(TntColours::border).withAlpha(0.5f));
    g.drawLine(b.getX(), b.getBottom(), b.getRight(), b.getBottom(), 1.0f);
}

void TopBarComponent::resized()
{
    auto area = getLocalBounds().reduced(TntSpacing::md, TntSpacing::sm);

    // Logo area
    auto brandArea = area.removeFromLeft(140);
    logoLabel.setBounds(brandArea.getX(), brandArea.getY() + 2, 130, 22);
    subBrandLabel.setBounds(brandArea.getX() + 1, brandArea.getY() + 24, 140, 10);

    // Preset navigation
    prevPresetBtn.setBounds(area.removeFromLeft(30).reduced(2));
    nextPresetBtn.setBounds(area.removeFromLeft(30).reduced(2));
    area.removeFromLeft(TntSpacing::sm);
    presetCombo.setBounds(area.removeFromLeft(168).reduced(1, 4));
    area.removeFromLeft(TntSpacing::sm);
    saveBtn.setBounds(area.removeFromLeft(42).reduced(2, TntSpacing::xs));
    deletePresetBtn.setBounds(area.removeFromLeft(24).reduced(2, TntSpacing::sm));
    area.removeFromLeft(TntSpacing::xs);
    expandBtn.setBounds(area.removeFromLeft(68).reduced(2, TntSpacing::xs));

    // Right side
    area.removeFromRight(TntSpacing::sm);
    bypassToggle.setBounds(area.removeFromRight(36).withSizeKeepingCentre(20, 20));
    area.removeFromRight(TntSpacing::xs);
    smoothToggle.setBounds(area.removeFromRight(68).reduced(2, TntSpacing::sm));
    area.removeFromRight(TntSpacing::sm);
    abBtn.setBounds(area.removeFromRight(50).reduced(2, TntSpacing::sm));

    presetNameLabel.setBounds(area);
}

// =============================================================================
// BandControlPanel
// =============================================================================
BandControlPanel::BandControlPanel(int bandIdx,
                                   juce::AudioProcessorValueTreeState& a)
    : bandIndex(bandIdx), apvts(a)
{
    juce::String prefix(bandPrefix(bandIdx));
    juce::Colour col = bandCol(bandIdx);
    bool hasGain = (bandIdx == TntCqAudioProcessor::BandLS ||
                    bandIdx == TntCqAudioProcessor::BandLM ||
                    bandIdx == TntCqAudioProcessor::BandMID ||
                    bandIdx == TntCqAudioProcessor::BandHM ||
                    bandIdx == TntCqAudioProcessor::BandHS);
    bool hasQ = hasGain;

    // --- Header ---
    bandHeaderLabel.setText(TntColours::bandNames[bandIdx], juce::dontSendNotification);
    bandHeaderLabel.setFont(juce::Font(juce::FontOptions(TntTypography::body, juce::Font::bold)));
    bandHeaderLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::text));
    bandHeaderLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(bandHeaderLabel);

    enableToggle.setButtonText({});
    enableToggle.setColour(juce::ToggleButton::tickColourId, col);
    addAndMakeVisible(enableToggle);

    juce::String enableId = prefix + "enabled";
    enableAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, enableId, enableToggle);

    enableToggle.onStateChange = [this]()
    {
        bandEnabled = enableToggle.getToggleState();
        updateToggleVisuals();
    };

    // --- FREQ knob ---
    freqLabel.setText("FREQ", juce::dontSendNotification);
    freqLabel.setFont(juce::Font(juce::FontOptions(TntTypography::caption)));
    freqLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::textMuted));
    freqLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(freqLabel);

    freqSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    freqSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    freqSlider.setColour(juce::Slider::thumbColourId, juce::Colour(0x00000000));
    addAndMakeVisible(freqSlider);

    juce::String freqId = prefix + "freq";
    freqAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, freqId, freqSlider);

    freqValue.setFont(juce::Font(juce::FontOptions(TntTypography::body, juce::Font::bold)));
    freqValue.setColour(juce::Label::textColourId, col);
    freqValue.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(freqValue);

    // --- GAIN knob ---
    if (hasGain)
    {
        gainLabel.setText("GAIN", juce::dontSendNotification);
        gainLabel.setFont(juce::Font(juce::FontOptions(TntTypography::caption)));
        gainLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::textMuted));
        gainLabel.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(gainLabel);

        gainSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        gainSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        gainSlider.setColour(juce::Slider::thumbColourId, juce::Colour(0x00000000));
        addAndMakeVisible(gainSlider);

        juce::String gainId = prefix + "gain";
        gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            apvts, gainId, gainSlider);

        gainValue.setFont(juce::Font(juce::FontOptions(TntTypography::body, juce::Font::bold)));
        gainValue.setColour(juce::Label::textColourId, col);
        gainValue.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(gainValue);
    }

    // --- Q knob ---
    if (hasQ)
    {
        qLabel.setText("Q", juce::dontSendNotification);
        qLabel.setFont(juce::Font(juce::FontOptions(TntTypography::caption)));
        qLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::textMuted));
        qLabel.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(qLabel);

        qSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        qSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        qSlider.setColour(juce::Slider::thumbColourId, juce::Colour(0x00000000));
        addAndMakeVisible(qSlider);

        juce::String qId = prefix + "q";
        qAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            apvts, qId, qSlider);

        qValue.setFont(juce::Font(juce::FontOptions(TntTypography::body, juce::Font::bold)));
        qValue.setColour(juce::Label::textColourId, col);
        qValue.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(qValue);
    }

    // --- Shelf/Bell toggle (LS & HS only) ---
    if (bandIdx == TntCqAudioProcessor::BandLS ||
        bandIdx == TntCqAudioProcessor::BandHS)
    {
        shelfBtn.setButtonText("SHELF");
        shelfBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(TntColours::surface));
        shelfBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::text));
        shelfBtn.setClickingTogglesState(true);
        addAndMakeVisible(shelfBtn);

        bellBtn.setButtonText("BELL");
        bellBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(TntColours::surface));
        bellBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::textDim));
        bellBtn.setClickingTogglesState(true);
        addAndMakeVisible(bellBtn);

        juce::String typeId = prefix + "type";
        auto* typeParam = apvts.getParameter(typeId);
        if (typeParam != nullptr)
        {
            shelfBtn.onClick = [this, typeParam]()
            {
                typeParam->setValueNotifyingHost(0.0f);
                shelfBtn.setToggleState(true, juce::dontSendNotification);
                bellBtn.setToggleState(false, juce::dontSendNotification);
            };
            bellBtn.onClick = [this, typeParam]()
            {
                typeParam->setValueNotifyingHost(1.0f);
                shelfBtn.setToggleState(false, juce::dontSendNotification);
                bellBtn.setToggleState(true, juce::dontSendNotification);
            };
            float currentType = typeParam->getValue();
            shelfBtn.setToggleState(currentType < 0.5f, juce::dontSendNotification);
            bellBtn.setToggleState(currentType >= 0.5f, juce::dontSendNotification);
        }
    }

    updateToggleVisuals();
}

void BandControlPanel::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    // Card background with subtle convex gradient
    juce::ColourGradient cardGrad(
        juce::Colour(TntColours::surfaceHigh), b.getX(), b.getY(),
        juce::Colour(TntColours::surface), b.getX(), b.getBottom(),
        false);
    g.setGradientFill(cardGrad);
    g.fillRoundedRectangle(b, 8.0f);

    // Color-coded top accent line
    juce::Colour col = bandCol(bandIndex);
    float accentW = b.getWidth() * 0.6f;
    float accentX = b.getX() + (b.getWidth() - accentW) * 0.5f;
    g.setColour(col.withAlpha(bandEnabled ? 0.6f : 0.2f));
    g.fillRoundedRectangle(accentX, b.getY() + 1.0f, accentW, 2.0f, 1.0f);

    // Border — gold glow when enabled, subtle when disabled
    if (bandEnabled)
    {
        g.setColour(col.withAlpha(0.15f));
        g.drawRoundedRectangle(b.expanded(1.0f), 9.0f, 3.0f);
        g.setColour(juce::Colour(TntColours::gold).withAlpha(0.35f));
        g.drawRoundedRectangle(b.reduced(0.5f), 8.0f, 1.5f);
    }
    else
    {
        g.setColour(juce::Colour(TntColours::border));
        g.drawRoundedRectangle(b.reduced(0.5f), 8.0f, 1.0f);
    }

    // Update value labels
    auto* freqParam = apvts.getRawParameterValue(
        juce::String("band") + juce::String(bandIndex + 1) + "_freq");
    if (freqParam != nullptr)
        freqValue.setText(freqToString(freqParam->load()), juce::dontSendNotification);

    bool hasGain = (bandIndex == TntCqAudioProcessor::BandLS ||
                    bandIndex == TntCqAudioProcessor::BandLM ||
                    bandIndex == TntCqAudioProcessor::BandMID ||
                    bandIndex == TntCqAudioProcessor::BandHM ||
                    bandIndex == TntCqAudioProcessor::BandHS);
    if (hasGain)
    {
        auto* gainParam = apvts.getRawParameterValue(
            juce::String("band") + juce::String(bandIndex + 1) + "_gain");
        if (gainParam != nullptr)
            gainValue.setText(gainToString(gainParam->load()), juce::dontSendNotification);

        auto* qParam = apvts.getRawParameterValue(
            juce::String("band") + juce::String(bandIndex + 1) + "_q");
        if (qParam != nullptr)
            qValue.setText(juce::String(qParam->load(), 2), juce::dontSendNotification);
    }
}

void BandControlPanel::resized()
{
    auto area = getLocalBounds().reduced(TntSpacing::xs, TntSpacing::xs);
    bool hasGain = (bandIndex == TntCqAudioProcessor::BandLS ||
                    bandIndex == TntCqAudioProcessor::BandLM ||
                    bandIndex == TntCqAudioProcessor::BandMID ||
                    bandIndex == TntCqAudioProcessor::BandHM ||
                    bandIndex == TntCqAudioProcessor::BandHS);
    bool hasType = (bandIndex == TntCqAudioProcessor::BandLS ||
                    bandIndex == TntCqAudioProcessor::BandHS);

    // Header
    auto headerArea = area.removeFromTop(28);
    enableToggle.setBounds(headerArea.removeFromRight(22).withSizeKeepingCentre(16, 16));
    bandHeaderLabel.setBounds(headerArea);

    area.removeFromTop(2);

    if (hasGain)
    {
        auto topRow = area.removeFromTop(62);
        int halfW = topRow.getWidth() / 2;

        auto freqArea = topRow.removeFromLeft(halfW);
        freqLabel.setBounds(freqArea.removeFromTop(10));
        freqSlider.setBounds(freqArea.getX() + 5, freqArea.getY(),
                             freqArea.getWidth() - 10, freqArea.getHeight() - 14);
        freqValue.setBounds(freqArea.getX(), freqArea.getBottom() - 12,
                           freqArea.getWidth(), 12);

        auto gainArea = topRow;
        gainLabel.setBounds(gainArea.removeFromTop(10));
        gainSlider.setBounds(gainArea.getX() + 5, gainArea.getY(),
                             gainArea.getWidth() - 10, gainArea.getHeight() - 14);
        gainValue.setBounds(gainArea.getX(), gainArea.getBottom() - 12,
                           gainArea.getWidth(), 12);

        auto qRow = area.removeFromTop(52);
        int qCenter = getWidth() / 2;
        int qW = 52;
        qLabel.setBounds(qCenter - qW / 2, qRow.getY(), qW, 10);
        qSlider.setBounds(qCenter - qW / 2, qRow.getY() + 10, qW, qW);
        qValue.setBounds(qCenter - qW / 2, qRow.getY() + 10 + qW, qW, 12);
    }
    else
    {
        auto knobArea = area.removeFromTop(105);
        int cx = knobArea.getCentreX();
        int kw = 62;
        freqLabel.setBounds(cx - kw / 2, knobArea.getY(), kw, 10);
        freqSlider.setBounds(cx - kw / 2, knobArea.getY() + 10, kw, kw);
        freqValue.setBounds(cx - kw / 2, knobArea.getY() + 10 + kw, kw, 14);
    }

    // Shelf/Bell toggles
    if (hasType)
    {
        auto toggleArea = area.withSizeKeepingCentre(112, 22).withY(area.getY() + 2);
        shelfBtn.setBounds(toggleArea.removeFromLeft(toggleArea.getWidth() / 2).reduced(1));
        bellBtn.setBounds(toggleArea.reduced(1));
    }
}

void BandControlPanel::setEnabled(bool shouldBeEnabled)
{
    bandEnabled = shouldBeEnabled;
    updateToggleVisuals();
}

bool BandControlPanel::isEnabled() const
{
    return bandEnabled;
}

void BandControlPanel::updateToggleVisuals()
{
    enableToggle.repaint();

    freqSlider.setEnabled(bandEnabled);
    freqLabel.setAlpha(bandEnabled ? 1.0f : 0.4f);
    freqValue.setAlpha(bandEnabled ? 1.0f : 0.4f);

    bool hasGain = (bandIndex == TntCqAudioProcessor::BandLS ||
                    bandIndex == TntCqAudioProcessor::BandLM ||
                    bandIndex == TntCqAudioProcessor::BandMID ||
                    bandIndex == TntCqAudioProcessor::BandHM ||
                    bandIndex == TntCqAudioProcessor::BandHS);
    if (hasGain)
    {
        gainSlider.setEnabled(bandEnabled);
        gainLabel.setAlpha(bandEnabled ? 1.0f : 0.4f);
        gainValue.setAlpha(bandEnabled ? 1.0f : 0.4f);
        qSlider.setEnabled(bandEnabled);
        qLabel.setAlpha(bandEnabled ? 1.0f : 0.4f);
        qValue.setAlpha(bandEnabled ? 1.0f : 0.4f);
    }

    bool hasType = (bandIndex == TntCqAudioProcessor::BandLS ||
                    bandIndex == TntCqAudioProcessor::BandHS);
    if (hasType)
    {
        shelfBtn.setEnabled(bandEnabled);
        bellBtn.setEnabled(bandEnabled);
    }
}

// =============================================================================
// FreqResponseComponent
// =============================================================================
FreqResponseComponent::FreqResponseComponent(TntCqAudioProcessor& proc)
    : processorRef(proc)
{
    const double logMin = std::log10(20.0);
    const double logMax = std::log10(20000.0);
    for (int i = 0; i < kNumPoints; ++i)
    {
        double t = static_cast<double>(i) / static_cast<double>(kNumPoints - 1);
        freqHz[i] = static_cast<float>(std::pow(10.0, logMin + t * (logMax - logMin)));
    }

    startTimerHz(50);
}

FreqResponseComponent::~FreqResponseComponent()
{
    stopTimer();
}

void FreqResponseComponent::timerCallback()
{
    computeResponse();

    auto snapshot = processorRef.getLatestSpectrumSnapshot();
    if (snapshot.valid)
    {
        const int bins = juce::jmin(snapshot.numBins, TntCqAudioProcessor::kMaxSpectrumBins);
        for (int i = 0; i < bins; ++i)
        {
            float raw = snapshot.magnitudes[i];
            if (i > 0)
            {
                const float hz = static_cast<float>(i) * snapshot.sampleRate
                               / static_cast<float>(TntCqAudioProcessor::kSpectrumFftSize);
                raw *= std::pow(juce::jmax(20.0f, hz) / 1000.0f, 0.55f);
            }

            smoothedSpectrum[i] = raw > smoothedSpectrum[i]
                ? smoothedSpectrum[i] * 0.35f + raw * 0.65f
                : smoothedSpectrum[i] * 0.86f + raw * 0.14f;
        }

        for (int i = 2; i < bins - 1; ++i)
        {
            const float neighbours = (smoothedSpectrum[i - 1] + smoothedSpectrum[i + 1]) * 0.5f;
            smoothedSpectrum[i] = smoothedSpectrum[i] * 0.65f + neighbours * 0.35f;
        }
    }

    repaint();
}

void FreqResponseComponent::computeResponse()
{
    for (int i = 0; i < kNumPoints; ++i)
        responseDb[i] = static_cast<float>(processorRef.getMagnitudeAtFreq(freqHz[i]));
}

void FreqResponseComponent::drawSpectrum(juce::Graphics& g)
{
    auto snapshot = processorRef.getLatestSpectrumSnapshot();
    if (!snapshot.valid)
        return;

    const int bins = juce::jmin(snapshot.numBins, TntCqAudioProcessor::kMaxSpectrumBins);
    if (bins < 4)
        return;

    auto magToY = [this](float lin)
    {
        constexpr float minDb = -80.0f;
        constexpr float maxDb = 0.0f;
        const float db = juce::Decibels::gainToDecibels(juce::jmax(lin, 1.0e-9f), minDb);
        const float norm = juce::jlimit(0.0f, 1.0f, (db - maxDb) / (minDb - maxDb));
        return plotArea.getY() + norm * plotArea.getHeight();
    };

    juce::Path fillPath;
    juce::Path linePath;
    bool started = false;

    for (int i = 1; i < bins; ++i)
    {
        const float hz = static_cast<float>(i) * snapshot.sampleRate
                       / static_cast<float>(TntCqAudioProcessor::kSpectrumFftSize);
        if (hz < 20.0f || hz > 20000.0f)
            continue;

        const float x = static_cast<float>(freqToX(hz));
        const float y = juce::jlimit(plotArea.getY(), plotArea.getBottom(),
                                     magToY(smoothedSpectrum[i]));

        if (!started)
        {
            fillPath.startNewSubPath(x, plotArea.getBottom());
            fillPath.lineTo(x, y);
            linePath.startNewSubPath(x, y);
            started = true;
        }
        else
        {
            fillPath.lineTo(x, y);
            linePath.lineTo(x, y);
        }
    }

    if (!started)
        return;

    fillPath.lineTo(plotArea.getRight(), plotArea.getBottom());
    fillPath.closeSubPath();

    // Spectrum fill — warm gold top, dark transparent bottom
    juce::ColourGradient spectrumGrad(
        juce::Colour(TntColours::gold).withAlpha(0.18f), plotArea.getX(), plotArea.getY(),
        juce::Colour(TntColours::goldDark).withAlpha(0.04f), plotArea.getX(), plotArea.getBottom(),
        false);
    g.setGradientFill(spectrumGrad);
    g.fillPath(fillPath);

    // Spectrum line — brighter
    g.setColour(juce::Colour(TntColours::goldBright).withAlpha(0.30f));
    g.strokePath(linePath, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
    g.setColour(juce::Colour(TntColours::goldBright).withAlpha(0.75f));
    g.strokePath(linePath, juce::PathStrokeType(1.1f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
}

// ---- Coordinate conversion ------------------------------------------------

double FreqResponseComponent::freqToX(double fHz) const
{
    const double logMin = std::log10(20.0);
    const double logMax = std::log10(20000.0);
    double t = (std::log10(juce::jlimit(20.0, 20000.0, fHz)) - logMin) / (logMax - logMin);
    return plotArea.getX() + t * plotArea.getWidth();
}

double FreqResponseComponent::dbToY(double db) const
{
    const double dbMin = -18.0;
    const double dbMax =  18.0;
    double t = (juce::jlimit(dbMin, dbMax, db) - dbMin) / (dbMax - dbMin);
    return plotArea.getBottom() - t * plotArea.getHeight();
}

double FreqResponseComponent::xToFreq(double x) const
{
    const double logMin = std::log10(20.0);
    const double logMax = std::log10(20000.0);
    double t = juce::jlimit(0.0, 1.0, (x - plotArea.getX()) / plotArea.getWidth());
    return std::pow(10.0, logMin + t * (logMax - logMin));
}

double FreqResponseComponent::yToDb(double y) const
{
    const double dbMin = -18.0;
    const double dbMax =  18.0;
    double t = juce::jlimit(0.0, 1.0, (plotArea.getBottom() - y) / plotArea.getHeight());
    return dbMin + t * (dbMax - dbMin);
}

// ---- Band parameter helpers -----------------------------------------------

float FreqResponseComponent::bandFreqParam(int bandIndex) const
{
    auto* p = processorRef.apvts.getRawParameterValue(
        juce::String(bandPrefix(bandIndex)) + "freq");
    return (p != nullptr) ? p->load() : 1000.0f;
}

float FreqResponseComponent::bandGainParam(int bandIndex) const
{
    if (!bandHasGain(bandIndex))
        return 0.0f;
    auto* p = processorRef.apvts.getRawParameterValue(
        juce::String(bandPrefix(bandIndex)) + "gain");
    return (p != nullptr) ? p->load() : 0.0f;
}

bool FreqResponseComponent::bandHasGain(int bandIndex) const
{
    return bandIndex == TntCqAudioProcessor::BandLS
        || bandIndex == TntCqAudioProcessor::BandLM
        || bandIndex == TntCqAudioProcessor::BandMID
        || bandIndex == TntCqAudioProcessor::BandHM
        || bandIndex == TntCqAudioProcessor::BandHS;
}

bool FreqResponseComponent::bandHasTypeToggle(int bandIndex) const
{
    return bandIndex == TntCqAudioProcessor::BandLS
        || bandIndex == TntCqAudioProcessor::BandHS;
}

bool FreqResponseComponent::bandIsPeakMode(int bandIndex) const
{
    if (!bandHasTypeToggle(bandIndex))
        return false;

    auto* p = processorRef.apvts.getRawParameterValue(
        juce::String(bandPrefix(bandIndex)) + "type");
    return p != nullptr && p->load() >= 0.5f;
}

int FreqResponseComponent::dominantBandForFreq(float fHz) const
{
    int closest = 0;
    float minDist = 1e9f;
    for (int i = 0; i < TntCqAudioProcessor::NumBands; ++i)
    {
        float bf = bandFreqParam(i);
        float dist = std::abs(std::log10(fHz) - std::log10(bf));
        if (dist < minDist) { minDist = dist; closest = i; }
    }
    return closest;
}

juce::Point<float> FreqResponseComponent::bandScreenPos(int bandIndex) const
{
    float freq = bandFreqParam(bandIndex);
    float gain = bandGainParam(bandIndex);
    return juce::Point<float>(
        static_cast<float>(freqToX(freq)),
        static_cast<float>(dbToY(gain)));
}

int FreqResponseComponent::bandAtPosition(juce::Point<float> pos, float maxDist) const
{
    int closest = -1;
    float closestDist = maxDist;

    for (int i = 0; i < TntCqAudioProcessor::NumBands; ++i)
    {
        auto bp = bandScreenPos(i);
        float dist = pos.getDistanceFrom(bp);
        if (dist < closestDist)
        {
            closestDist = dist;
            closest = i;
        }
    }
    return closest;
}

// ---- Setting parameters ----------------------------------------------------

void FreqResponseComponent::setFreqParam(int bandIndex, float newFreqHz)
{
    auto* param = processorRef.apvts.getParameter(
        juce::String(bandPrefix(bandIndex)) + "freq");
    if (param == nullptr)
        return;

    auto range = param->getNormalisableRange();
    newFreqHz = juce::jlimit(range.start, range.end, newFreqHz);
    float norm = range.convertTo0to1(newFreqHz);

    if (!draggingFreq && !draggingGain)
        param->beginChangeGesture();

    param->setValueNotifyingHost(norm);
}

void FreqResponseComponent::setGainParam(int bandIndex, float newGainDb)
{
    auto* param = processorRef.apvts.getParameter(
        juce::String(bandPrefix(bandIndex)) + "gain");
    if (param == nullptr)
        return;

    auto range = param->getNormalisableRange();
    newGainDb = juce::jlimit(range.start, range.end, newGainDb);
    float norm = range.convertTo0to1(newGainDb);

    if (!draggingFreq && !draggingGain)
        param->beginChangeGesture();

    param->setValueNotifyingHost(norm);
}

void FreqResponseComponent::adjustQParam(int bandIndex, float delta)
{
    auto* param = processorRef.apvts.getParameter(
        juce::String(bandPrefix(bandIndex)) + "q");
    if (param == nullptr)
        return;

    auto range = param->getNormalisableRange();
    float current = param->getValue();
    float currentQ = range.convertFrom0to1(current);
    const bool isCutFilter = bandIndex == TntCqAudioProcessor::BandHP
                          || bandIndex == TntCqAudioProcessor::BandLP;
    float newQ = isCutFilter ? juce::jlimit(0.5f, 2.5f, currentQ + delta)
                             : juce::jlimit(0.3f, 10.0f, currentQ + delta);
    param->setValueNotifyingHost(range.convertTo0to1(newQ));
}

void FreqResponseComponent::toggleBandType(int bandIndex)
{
    if (!bandHasTypeToggle(bandIndex))
        return;

    if (auto* param = processorRef.apvts.getParameter(
            juce::String(bandPrefix(bandIndex)) + "type"))
    {
        const bool peak = param->getValue() >= 0.5f;
        param->setValueNotifyingHost(peak ? 0.0f : 1.0f);
        repaint();
    }
}

// ---- Mouse interaction ----------------------------------------------------

void FreqResponseComponent::mouseDown(const juce::MouseEvent& e)
{
    auto pos = e.position;
    int band = bandAtPosition(pos, 20.0f);

    if (band >= 0)
    {
        if (e.mods.isPopupMenu())
        {
            toggleBandType(band);
            return;
        }

        draggedBand = band;
        draggingFreq = true;
        draggingGain = bandHasGain(band);

        float newFreq = static_cast<float>(xToFreq(pos.x));
        setFreqParam(band, newFreq);

        if (draggingGain)
        {
            float newGain = static_cast<float>(yToDb(pos.y));
            setGainParam(band, newGain);
        }
    }
}

void FreqResponseComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (draggedBand < 0)
        return;

    auto pos = e.position;

    if (draggingFreq)
    {
        float newFreq = static_cast<float>(xToFreq(pos.x));
        setFreqParam(draggedBand, newFreq);
    }

    if (draggingGain)
    {
        float newGain = static_cast<float>(yToDb(pos.y));
        setGainParam(draggedBand, newGain);
    }
}

void FreqResponseComponent::mouseUp(const juce::MouseEvent& /*e*/)
{
    if (draggedBand >= 0)
    {
        auto* freqParam = processorRef.apvts.getParameter(
            juce::String(bandPrefix(draggedBand)) + "freq");
        if (freqParam != nullptr)
            freqParam->endChangeGesture();

        if (bandHasGain(draggedBand))
        {
            auto* gainParam = processorRef.apvts.getParameter(
                juce::String(bandPrefix(draggedBand)) + "gain");
            if (gainParam != nullptr)
                gainParam->endChangeGesture();
        }

        draggedBand = -1;
        draggingFreq = false;
        draggingGain = false;
    }
}

void FreqResponseComponent::mouseWheelMove(const juce::MouseEvent& e,
                                            const juce::MouseWheelDetails& wheel)
{
    auto pos = e.position;
    int band = bandAtPosition(pos, 24.0f);

    if (band >= 0)
    {
        float delta = wheel.deltaY * 0.5f * (wheel.isReversed ? -1.0f : 1.0f);
        adjustQParam(band, delta);
    }
}

// ---- Painting -------------------------------------------------------------

void FreqResponseComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    if (bounds.getWidth() < 4 || bounds.getHeight() < 4)
        return;

    // Plot background with subtle inner glow
    g.setColour(juce::Colour(TntColours::bg).darker(0.3f));
    g.fillRoundedRectangle(bounds, 4.0f);

    // Inner glow effect
    {
        juce::Rectangle<float> inner = bounds.reduced(1.0f);
        juce::ColourGradient innerGlow(
            juce::Colour(TntColours::goldDark).withAlpha(0.035f), inner.getX(), inner.getY(),
            juce::Colour(0xff000000).withAlpha(0.0f), inner.getCentreX(), inner.getCentreY(),
            true);
        g.setGradientFill(innerGlow);
        g.fillRoundedRectangle(inner, 3.0f);
    }

    const float marginLeft   = 34.0f;
    const float marginRight  = 8.0f;
    const float marginTop    = 28.0f;
    const float marginBottom = 0.0f;

    plotArea = bounds.withTrimmedLeft(marginLeft)
                     .withTrimmedRight(marginRight)
                     .withTrimmedTop(marginTop)
                     .withTrimmedBottom(marginBottom);

    if (auto referenceArt = getReferenceArtwork(); referenceArt.isValid())
    {
        const auto clip = plotArea.toNearestInt();
        const auto dest = plotArea.reduced(6.0f, 8.0f).toNearestInt();
        const int srcX = juce::roundToInt(referenceArt.getWidth() * 0.08f);
        const int srcY = juce::roundToInt(referenceArt.getHeight() * 0.18f);
        const int srcW = juce::roundToInt(referenceArt.getWidth() * 0.82f);
        const int srcH = juce::roundToInt(referenceArt.getHeight() * 0.48f);

        g.saveState();
        g.reduceClipRegion(clip);
        g.setOpacity(0.12f);
        g.drawImage(referenceArt,
                    dest.getX(), dest.getY(), dest.getWidth(), dest.getHeight(),
                    srcX, srcY, srcW, srcH);
        g.setOpacity(1.0f);

        juce::ColourGradient plotWash(
            juce::Colour(0xff050607).withAlpha(0.86f), plotArea.getX(), plotArea.getY(),
            juce::Colour(TntColours::bg).withAlpha(0.48f), plotArea.getCentreX(), plotArea.getBottom(),
            false);
        g.setGradientFill(plotWash);
        g.fillRect(plotArea);

        juce::ColourGradient brassSweep(
            juce::Colour(TntColours::goldDark).withAlpha(0.07f),
            plotArea.getX(), plotArea.getCentreY(),
            juce::Colour(0xff000000).withAlpha(0.0f),
            plotArea.getRight(), plotArea.getCentreY(),
            false);
        g.setGradientFill(brassSweep);
        g.fillRect(plotArea);
        g.restoreState();
    }

    // --- Grid: horizontal (dB) ---
    const float dbSteps[] = { -18.0f, -12.0f, -6.0f, 0.0f, 6.0f, 12.0f, 18.0f };
    g.setFont(juce::Font(juce::FontOptions(TntTypography::caption)));
    for (float db : dbSteps)
    {
        float y = static_cast<float>(dbToY(db));
        juce::Colour lc = (db == 0.0f)
            ? juce::Colour(TntColours::gold).withAlpha(0.18f)
            : juce::Colour(TntColours::gridLine).withAlpha(0.15f);
        g.setColour(lc);
        g.drawLine(plotArea.getX(), y, plotArea.getRight(), y, 1.0f);

        juce::String label = (db >= 0.0f)
            ? "+" + juce::String(static_cast<int>(db))
            : juce::String(static_cast<int>(db));
        g.setColour(juce::Colour(TntColours::textDim).withAlpha(0.60f));
        g.drawText(label, 1, juce::roundToInt(y - 7.0f),
                   juce::roundToInt(marginLeft - 4.0f), 14,
                   juce::Justification::centredRight, false);
    }

    // --- Grid: vertical (frequencies) ---
    const double vFreqs[] = { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 };
    for (double f : vFreqs)
    {
        float x = static_cast<float>(freqToX(f));
        g.setColour(juce::Colour(TntColours::gridLine).withAlpha(0.15f));
        g.drawLine(x, plotArea.getY(), x, plotArea.getBottom(), 1.0f);

        juce::String label = (f >= 1000.0)
            ? juce::String(static_cast<int>(f / 1000.0)) + "k"
            : juce::String(static_cast<int>(f));
        g.setColour(juce::Colour(TntColours::textDim).withAlpha(0.50f));
        g.drawText(label,
                   juce::roundToInt(x - 16.0f),
                   juce::roundToInt(plotArea.getBottom() - 14.0f),
                   32, 12, juce::Justification::centred, false);
    }

    g.setFont(juce::Font(juce::FontOptions(TntTypography::caption)));
    g.setColour(juce::Colour(TntColours::textDim).withAlpha(0.50f));
    g.drawText("Hz", juce::roundToInt(plotArea.getRight() - 22.0f),
               juce::roundToInt(plotArea.getBottom() - 14.0f),
               22, 12, juce::Justification::centred, false);

    // --- Band labels row ---
    for (int i = 0; i < TntCqAudioProcessor::NumBands; ++i)
    {
        juce::Colour col = bandCol(i);
        float freq = bandFreqParam(i);
        float cx = juce::jlimit(plotArea.getX() + 8.0f, plotArea.getRight() - 8.0f,
                                static_cast<float>(freqToX(freq)));
        float ly = marginTop - 20.0f;

        g.setColour(col);
        g.fillEllipse(cx - 4.0f, ly - 2.0f, 8.0f, 8.0f);
        g.setColour(juce::Colour(TntColours::bg));
        g.setFont(juce::Font(juce::FontOptions(7.0f, juce::Font::bold)));
        g.drawText(juce::String(i + 1), juce::roundToInt(cx - 4.0f),
                   juce::roundToInt(ly - 3.0f), 8, 8,
                   juce::Justification::centred, false);
        g.setColour(col);
        g.setFont(juce::Font(juce::FontOptions(TntTypography::body)));
        const juce::String bandLabel = bandHasTypeToggle(i) && bandIsPeakMode(i)
            ? "PK"
            : juce::String(TntColours::bandNames[i]);
        g.drawText(bandLabel,
                   juce::roundToInt(cx - 16.0f), juce::roundToInt(ly + 8.0f),
                   32, 12, juce::Justification::centred, false);
    }

    // --- Clip to plot area ---
    g.saveState();
    auto extendedClip = plotArea.withBottom(plotArea.getBottom() + 2.0f);
    g.reduceClipRegion(extendedClip.toNearestInt());

    drawSpectrum(g);

    // --- Ribbon-style EQ curve with gradient fill ---
    juce::Path fullCurve;
    bool first = true;
    for (int i = 0; i < kNumPoints; ++i)
    {
        float x = static_cast<float>(freqToX(freqHz[i]));
        float y = static_cast<float>(dbToY(responseDb[i]));
        if (first) { fullCurve.startNewSubPath(x, y); first = false; }
        else       { fullCurve.lineTo(x, y); }
    }

    // Base fill under full EQ curve — warm gold gradient
    juce::Path baseFill;
    {
        bool fFirst = true;
        for (int i = 0; i < kNumPoints; ++i)
        {
            float x = static_cast<float>(freqToX(freqHz[i]));
            float y = static_cast<float>(dbToY(responseDb[i]));
            if (fFirst) { baseFill.startNewSubPath(x, y); fFirst = false; }
            else        { baseFill.lineTo(x, y); }
        }
        baseFill.lineTo(plotArea.getRight(), plotArea.getBottom());
        baseFill.lineTo(plotArea.getX(), plotArea.getBottom());
        baseFill.closeSubPath();
        juce::ColourGradient baseGrad(
            juce::Colour(TntColours::gold).withAlpha(0.05f), plotArea.getX(), plotArea.getY(),
            juce::Colour(TntColours::goldDark).withAlpha(0.08f), plotArea.getX(), plotArea.getBottom(),
            false);
        g.setGradientFill(baseGrad);
        g.fillPath(baseFill);
    }

    // Colored segment fills per band
    for (int band = 0; band < TntCqAudioProcessor::NumBands; ++band)
    {
        auto* enParam = processorRef.apvts.getRawParameterValue(
            juce::String(bandPrefix(band)) + "enabled");
        bool enabled = (enParam != nullptr) && (enParam->load() >= 0.5f);
        if (!enabled) continue;

        float bandF = bandFreqParam(band);
        float leftF = (band > 0) ? (bandFreqParam(band - 1) + bandF) * 0.5f : 20.0f;
        float rightF = (band < TntCqAudioProcessor::NumBands - 1)
            ? (bandFreqParam(band + 1) + bandF) * 0.5f : 20000.0f;

        float leftX = juce::jmax(plotArea.getX(), static_cast<float>(freqToX(leftF)));
        float rightX = juce::jmin(plotArea.getRight(), static_cast<float>(freqToX(rightF)));

        if (rightX <= leftX) continue;

        juce::Path segmentFill;
        bool segFirst = true;
        for (int i = 0; i < kNumPoints; ++i)
        {
            float x = static_cast<float>(freqToX(freqHz[i]));
            if (x < leftX || x > rightX) continue;
            float y = static_cast<float>(dbToY(responseDb[i]));
            if (segFirst) { segmentFill.startNewSubPath(x, y); segFirst = false; }
            else          { segmentFill.lineTo(x, y); }
        }
        if (segFirst) continue;

        segmentFill.lineTo(rightX, plotArea.getBottom());
        segmentFill.lineTo(leftX, plotArea.getBottom());
        segmentFill.closeSubPath();

        juce::Colour col = bandCol(band);
        g.setColour(col.withAlpha(0.18f));
        g.fillPath(segmentFill);
    }

    // Glow line (thick, soft)
    g.setColour(juce::Colour(TntColours::gold).withAlpha(0.42f));
    g.strokePath(fullCurve, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    // Core line (thin, bright)
    g.setColour(juce::Colour(TntColours::goldBright).withAlpha(0.90f));
    g.strokePath(fullCurve, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    g.restoreState();

    // --- Band handle dots with glow ---
    for (int i = 0; i < TntCqAudioProcessor::NumBands; ++i)
    {
        auto* enParam = processorRef.apvts.getRawParameterValue(
            juce::String(bandPrefix(i)) + "enabled");
        bool enabled = (enParam != nullptr) && (enParam->load() >= 0.5f);
        if (!enabled) continue;

        auto bp = bandScreenPos(i);
        bool isDragged = (i == draggedBand);

        float cx = juce::jlimit(plotArea.getX() + 6.0f, plotArea.getRight() - 6.0f, bp.x);
        float cy = juce::jlimit(plotArea.getY() + 6.0f, plotArea.getBottom() - 6.0f, bp.y);
        float dotR = isDragged ? 8.5f : 7.0f;
        juce::Colour col = bandCol(i);

        // Outer glow ring
        g.setColour(col.withAlpha(0.15f));
        g.fillEllipse(cx - dotR - 6, cy - dotR - 6, (dotR + 6) * 2.0f, (dotR + 6) * 2.0f);

        // Middle glow
        g.setColour(col.withAlpha(0.30f));
        g.fillEllipse(cx - dotR - 2, cy - dotR - 2, (dotR + 2) * 2.0f, (dotR + 2) * 2.0f);

        // Dragged: extra glow
        if (isDragged)
        {
            g.setColour(col.withAlpha(0.4f));
            g.fillEllipse(cx - dotR - 4, cy - dotR - 4, (dotR + 4) * 2.0f, (dotR + 4) * 2.0f);
        }

        // Core dot
        g.setColour(col);
        g.fillEllipse(cx - dotR, cy - dotR, dotR * 2.0f, dotR * 2.0f);

        // Inner hole
        g.setColour(juce::Colour(TntColours::bg).darker(0.3f));
        g.fillEllipse(cx - dotR * 0.55f, cy - dotR * 0.55f, dotR * 1.1f, dotR * 1.1f);

        // Highlight (simulated top-left light source)
        g.setColour(juce::Colour(TntColours::text).withAlpha(0.25f));
        g.fillEllipse(cx - dotR * 0.35f, cy - dotR * 0.45f, dotR * 0.5f, dotR * 0.5f);

        // Band number
        g.setColour(juce::Colour(TntColours::text));
        g.setFont(juce::Font(juce::FontOptions(TntTypography::caption, juce::Font::bold)));
        g.drawText(juce::String(i + 1),
                   juce::roundToInt(cx - dotR), juce::roundToInt(cy - dotR),
                   juce::roundToInt(dotR * 2.0f), juce::roundToInt(dotR * 2.0f),
                   juce::Justification::centred, false);
    }

    // --- Logo: centered top of spectrum box ---
    {
        auto logo = getTransientLogo();
        if (logo.isValid())
        {
            float maxLogoH = 150.0f;
            float aspect = static_cast<float>(logo.getWidth()) / static_cast<float>(logo.getHeight());
            float logoH = maxLogoH;
            float logoW = logoH * aspect;

            // If logo is too wide, cap by width
            float maxLogoW = plotArea.getWidth() * 0.8f;
            if (logoW > maxLogoW)
            {
                logoW = maxLogoW;
                logoH = logoW / aspect;
            }

            float lx = plotArea.getCentreX() - logoW * 0.5f;
            float ly = plotArea.getY() + 4.0f;

            g.setOpacity(1.0f);
            g.drawImage(logo,
                        juce::Rectangle<float>(lx, ly, logoW, logoH),
                        juce::RectanglePlacement::centred);
            g.setOpacity(1.0f);
        }
    }

    // Hint text
    g.setFont(juce::Font(juce::FontOptions(TntTypography::caption)));
    g.setColour(juce::Colour(TntColours::textDim).withAlpha(0.40f));
    g.drawText("drag nodes | scroll = Q | right-click LS/HS = toggle",
               juce::roundToInt(plotArea.getX()),
               juce::roundToInt(plotArea.getBottom() - 14.0f),
               juce::roundToInt(plotArea.getWidth()), 12,
               juce::Justification::centred, false);

    // Plot area border with subtle drop shadow
    g.setColour(juce::Colour(0xff000000).withAlpha(0.3f));
    g.drawRoundedRectangle(plotArea.expanded(2.0f), 4.0f, 2.0f);
    g.setColour(juce::Colour(TntColours::border));
    g.drawRoundedRectangle(plotArea.expanded(1.0f), 3.0f, 1.0f);
}

// =============================================================================
// BottomStatusBar
// =============================================================================
BottomStatusBar::BottomStatusBar()
{
    hqBtn.setButtonText("");
    hqBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(TntColours::surface));
    hqBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(TntColours::gold));
    hqBtn.setVisible(false);
    addChildComponent(hqBtn);

    designerLabel.setText("designed by Putranto Aditomo", juce::dontSendNotification);
    designerLabel.setFont(juce::Font(juce::FontOptions(TntTypography::caption, juce::Font::italic)));
    designerLabel.setColour(juce::Label::textColourId, juce::Colour(TntColours::textMuted).withAlpha(0.55f));
    designerLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(designerLabel);
}

void BottomStatusBar::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(TntColours::bg).darker(0.25f));
    g.fillRect(b);

    if (auto referenceArt = getReferenceArtwork(); referenceArt.isValid())
    {
        const int srcY = juce::roundToInt(referenceArt.getHeight() * 0.74f);
        const int srcH = referenceArt.getHeight() - srcY;
        g.setOpacity(0.78f);
        g.drawImage(referenceArt,
                    0, 0, getWidth(), getHeight(),
                    0, srcY, referenceArt.getWidth(), srcH);
        g.setOpacity(1.0f);
    }

    juce::ColourGradient topShade(
        juce::Colour(TntColours::bg).withAlpha(0.94f), b.getX(), b.getY(),
        juce::Colour(TntColours::bg).withAlpha(0.10f), b.getX(), b.getCentreY(),
        false);
    g.setGradientFill(topShade);
    g.fillRect(b);

    juce::ColourGradient sideVignette(
        juce::Colour(0xff000000).withAlpha(0.55f), b.getX(), b.getCentreY(),
        juce::Colour(0xff000000).withAlpha(0.0f), b.getCentreX(), b.getCentreY(),
        false);
    g.setGradientFill(sideVignette);
    g.fillRect(juce::Rectangle<float>(b.getX(), b.getY(), b.getWidth() * 0.25f, b.getHeight()));
    g.setGradientFill(sideVignette);
    g.fillRect(juce::Rectangle<float>(b.getRight() - b.getWidth() * 0.25f, b.getY(),
                                      b.getWidth() * 0.25f, b.getHeight()));

    g.setColour(juce::Colour(TntColours::goldBright).withAlpha(0.14f));
    g.drawLine(b.getX(), b.getY() + 1.0f, b.getRight(), b.getY() + 1.0f, 1.0f);
    g.setColour(juce::Colour(TntColours::border).withAlpha(0.55f));
    g.drawLine(b.getX(), b.getY(), b.getRight(), b.getY(), 1.0f);
}

void BottomStatusBar::resized()
{
    auto area = getLocalBounds().reduced(TntSpacing::md, TntSpacing::sm);
    auto labelArea = area.removeFromBottom(22);
    designerLabel.setBounds(labelArea);
    hqBtn.setBounds(area.removeFromRight(1));
}

// =============================================================================
// TntCqAudioProcessorEditor
// =============================================================================
TntCqAudioProcessorEditor::TntCqAudioProcessorEditor(TntCqAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processorRef(p),
      freqResponseComp(p),
      outputMeter(p)
{
    setSize(860, 520);
    setResizable(false, false);

    setLookAndFeel(&tntLAF);

    addAndMakeVisible(topBar);
    addAndMakeVisible(freqResponseComp);

    for (int i = 0; i < TntCqAudioProcessor::NumBands; ++i)
    {
        bandPanels[i] = std::make_unique<BandControlPanel>(i, processorRef.apvts);
        addAndMakeVisible(bandPanels[i].get());
        bandPanels[i]->setVisible(false);
    }

    addAndMakeVisible(statusBar);
    addAndMakeVisible(outputMeter);

    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processorRef.apvts, "bypass", topBar.bypassToggle);

    smoothAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processorRef.apvts, "coeff_smoothing", topBar.smoothToggle);

    // Guard: prevent onChange from firing during editor construction
    // (editor gets destroyed/recreated when switching plugins in Reaper)
    applyingStoredState = true;

    auto presetSelected = [this]()
    {
        if (!applyingStoredState)
            applyPreset(topBar.presetCombo.getSelectedId());
    };

    topBar.presetCombo.onChange = presetSelected;
    topBar.prevPresetBtn.onClick = [this]() { selectAdjacentPreset(-1); };
    topBar.nextPresetBtn.onClick = [this]() { selectAdjacentPreset(1); };

    topBar.deletePresetBtn.onClick = [this]()
    {
        savedUserPreset = {};
        userPresetName = "Saved User";
        if (topBar.presetCombo.getSelectedId() == 20)
            topBar.presetCombo.setSelectedId(1, juce::sendNotification);
        if (topBar.presetCombo.indexOfItemId(20) >= 0)
            topBar.presetCombo.changeItemText(20, userPresetName);
    };
    topBar.saveBtn.onClick = [this]() { saveUserPreset(); };
    topBar.abBtn.onClick = [this]() { switchAB(); };
    topBar.expandBtn.onClick = [this]() { toggleExpanded(); };

    stateA = processorRef.apvts.copyState();
    stateB = processorRef.apvts.copyState();
    syncPresetLabels();

    applyingStoredState = false;
}

TntCqAudioProcessorEditor::~TntCqAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void TntCqAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(TntColours::bg));

    auto b = getLocalBounds().toFloat();
    juce::ColourGradient shellGlow(
        juce::Colour(TntColours::goldDark).withAlpha(0.08f), b.getCentreX(), b.getBottom(),
        juce::Colour(0xff000000).withAlpha(0.0f), b.getCentreX(), b.getY(),
        false);
    g.setGradientFill(shellGlow);
    g.fillRect(b);

    g.setColour(juce::Colour(TntColours::goldDark).withAlpha(0.45f));
    g.drawRoundedRectangle(b.reduced(7.0f), 8.0f, 1.0f);
}

void TntCqAudioProcessorEditor::applyPreset(int presetId)
{
    struct PresetData
    {
        const char* name;
        float freq[7];
        float gain[7];
        float q[7];
        bool enabled[7];
        int type2;
        int type6;
        float outputGain;
    };

    static const PresetData presets[] = {
        { "Default Preset",
          { 20.0f, 100.0f, 500.0f, 1200.0f, 3000.0f, 8000.0f, 20000.0f },
          { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
          { 0.7071f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.7071f },
          { true, true, true, true, true, true, true }, 0, 0, 0.0f },
        { "Low Cut Cleanup",
          { 45.0f, 120.0f, 350.0f, 1100.0f, 2500.0f, 9000.0f, 20000.0f },
          { 0.0f, -1.5f, -1.0f, -0.4f, 0.0f, 0.5f, 0.0f },
          { 0.7071f, 0.8f, 1.2f, 1.1f, 1.0f, 0.7f, 0.7071f },
          { true, true, true, true, true, true, true }, 0, 0, 0.0f },
        { "Vocal Presence",
          { 75.0f, 160.0f, 420.0f, 1200.0f, 3200.0f, 11000.0f, 18000.0f },
          { 0.0f, -1.0f, -2.2f, 0.5f, 2.4f, 1.2f, 0.0f },
          { 0.7071f, 0.9f, 1.6f, 1.2f, 1.1f, 0.8f, 0.7071f },
          { true, true, true, true, true, true, true }, 0, 0, -0.5f },
        { "Mix Polish",
          { 30.0f, 90.0f, 550.0f, 1600.0f, 4200.0f, 12000.0f, 20000.0f },
          { 0.0f, 1.0f, -1.5f, 0.4f, -0.8f, 1.8f, 0.0f },
          { 0.7071f, 0.7f, 1.0f, 1.1f, 1.3f, 0.7f, 0.7071f },
          { true, true, true, true, true, true, true }, 0, 0, 0.0f },
        { "Air Lift",
          { 25.0f, 120.0f, 700.0f, 1800.0f, 3500.0f, 14000.0f, 20000.0f },
          { 0.0f, 0.0f, -0.8f, 0.0f, 0.6f, 3.0f, 0.0f },
          { 0.7071f, 0.8f, 1.0f, 1.1f, 1.1f, 0.55f, 0.7071f },
          { true, true, true, true, true, true, true }, 0, 0, -1.0f }
    };

    if (presetId == 20 && savedUserPreset.isValid())
    {
        applyingStoredState = true;
        processorRef.apvts.replaceState(savedUserPreset.createCopy());
        applyingStoredState = false;
        if (showingStateA) stateA = processorRef.apvts.copyState();
        else               stateB = processorRef.apvts.copyState();
        syncPresetLabels();
        return;
    }

    const int numPresets = static_cast<int>(sizeof(presets) / sizeof(presets[0]));
    const int index = juce::jlimit(0, numPresets - 1, presetId - 1);
    const auto& preset = presets[index];

    auto setParam = [this](const juce::String& id, float value)
    {
        if (auto* param = processorRef.apvts.getParameter(id))
        {
            const auto range = param->getNormalisableRange();
            param->setValueNotifyingHost(range.convertTo0to1(value));
        }
    };

    auto setBool = [this](const juce::String& id, bool value)
    {
        if (auto* param = processorRef.apvts.getParameter(id))
            param->setValueNotifyingHost(value ? 1.0f : 0.0f);
    };

    applyingStoredState = true;
    for (int i = 0; i < TntCqAudioProcessor::NumBands; ++i)
    {
        const juce::String prefix = juce::String("band") + juce::String(i + 1) + "_";
        setBool(prefix + "enabled", preset.enabled[i]);
        setParam(prefix + "freq", preset.freq[i]);
        if (i == TntCqAudioProcessor::BandHP || i == TntCqAudioProcessor::BandLP)
        {
            setParam(prefix + "q", preset.q[i]);
        }
        else if (i >= TntCqAudioProcessor::BandLS && i <= TntCqAudioProcessor::BandHS)
        {
            setParam(prefix + "gain", preset.gain[i]);
            setParam(prefix + "q", preset.q[i]);
        }
    }
    setParam("band2_type", static_cast<float>(preset.type2));
    setParam("band6_type", static_cast<float>(preset.type6));
    setParam("output_gain", preset.outputGain);
    setBool("bypass", false);
    applyingStoredState = false;

    if (showingStateA) stateA = processorRef.apvts.copyState();
    else               stateB = processorRef.apvts.copyState();
    syncPresetLabels();
}

void TntCqAudioProcessorEditor::selectAdjacentPreset(int direction)
{
    const int numItems = topBar.presetCombo.getNumItems();
    if (numItems <= 0)
        return;

    int index = topBar.presetCombo.getSelectedItemIndex();
    if (index < 0)
        index = 0;

    index = (index + direction + numItems) % numItems;
    topBar.presetCombo.setSelectedItemIndex(index, juce::sendNotification);
}

void TntCqAudioProcessorEditor::saveUserPreset()
{
    auto* window = new juce::AlertWindow("Save Preset",
                                         "Name this EQ preset:",
                                         juce::AlertWindow::NoIcon,
                                         this);
    window->addTextEditor("presetName", userPresetName, "Preset name");
    window->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
    window->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    window->enterModalState(true,
        juce::ModalCallbackFunction::create(
            [this, window](int result)
            {
                if (result == 1)
                    saveUserPresetAs(window->getTextEditorContents("presetName"));
            }),
        true);
}

void TntCqAudioProcessorEditor::saveUserPresetAs(const juce::String& presetName)
{
    auto name = presetName.trim();
    if (name.isEmpty())
        name = "Saved User";

    userPresetName = name;
    savedUserPreset = processorRef.apvts.copyState();
    if (topBar.presetCombo.indexOfItemId(20) < 0)
        topBar.presetCombo.addItem(userPresetName, 20);
    else
        topBar.presetCombo.changeItemText(20, userPresetName);

    topBar.presetCombo.setSelectedId(20, juce::dontSendNotification);
    syncPresetLabels();
}

void TntCqAudioProcessorEditor::switchAB()
{
    if (showingStateA)
    {
        stateA = processorRef.apvts.copyState();
        if (stateB.isValid())
            processorRef.apvts.replaceState(stateB.createCopy());
        showingStateA = false;
    }
    else
    {
        stateB = processorRef.apvts.copyState();
        if (stateA.isValid())
            processorRef.apvts.replaceState(stateA.createCopy());
        showingStateA = true;
    }

    topBar.abBtn.setToggleState(!showingStateA, juce::dontSendNotification);
    syncPresetLabels();
}

void TntCqAudioProcessorEditor::toggleExpanded()
{
    isExpanded = !isExpanded;

    const int targetW = isExpanded ? 1280 : 860;
    const int targetH = isExpanded ? 760 : 520;
    setSize(targetW, targetH);

    topBar.expandBtn.setButtonText(isExpanded ? "NORMAL" : "EXPAND");
    resized();
}

void TntCqAudioProcessorEditor::syncPresetLabels()
{
    juce::String name = topBar.presetCombo.getText();
    if (name.isEmpty())
        name = "Default Preset";

    topBar.presetNameLabel.setText(name + (showingStateA ? "  A" : "  B"),
                                   juce::dontSendNotification);
}

void TntCqAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    topBar.setBounds(area.removeFromTop(56));
    outputMeter.setBounds(area.removeFromRight(34));

    auto bottomArea = area.removeFromBottom(118);
    statusBar.setBounds(bottomArea);

    freqResponseComp.setBounds(area.reduced(TntSpacing::sm, TntSpacing::sm));

    int panelW = area.getWidth() / TntCqAudioProcessor::NumBands;
    for (int i = 0; i < TntCqAudioProcessor::NumBands; ++i)
    {
        if (bandPanels[i] == nullptr) continue;
        bandPanels[i]->setBounds(area.getX() + i * panelW + 2,
                                  area.getBottom(),
                                  panelW - 4,
                                  0);
    }
}
