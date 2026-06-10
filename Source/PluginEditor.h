#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// =============================================================================
// Colour constants — "Forged Iron" theme
// =============================================================================
namespace TntColours
{
    // Backgrounds
    static constexpr juce::uint32 bg           = 0xff08090b;
    static constexpr juce::uint32 sidebar      = 0xff0d0e11;
    static constexpr juce::uint32 surface      = 0xff15171b;
    static constexpr juce::uint32 surfaceHigh  = 0xff1d2025;
    static constexpr juce::uint32 border       = 0xff2f3338;

    // Red-metal accents
    static constexpr juce::uint32 gold         = 0xffd83832;
    static constexpr juce::uint32 goldBright   = 0xffff5548;
    static constexpr juce::uint32 goldDim      = 0xff8f3a35;
    static constexpr juce::uint32 goldDark     = 0xff411918;

    // Text
    static constexpr juce::uint32 text         = 0xffe6e2dc;
    static constexpr juce::uint32 textDim      = 0xff9d9891;
    static constexpr juce::uint32 textMuted    = 0xff68625e;

    // Grid
    static constexpr juce::uint32 gridLine     = 0xff1a1c21;
    static constexpr juce::uint32 gridMajor    = 0xff24272d;

    // Band colours — iron-to-red spectrum
    static constexpr juce::uint32 bandColour[7] = {
        0xffff6150,
        0xfff34e41,
        0xffeb4438,
        0xffdc392f,
        0xffc8302a,
        0xffad2925,
        0xff7c2422
    };

    static constexpr const char* bandNames[7] = {
        "FOUNDATION", "WARMTH", "BODY", "PRESENCE", "CLARITY", "AIR", "LPF"
    };

    // VU meters
    static constexpr juce::uint32 vuGreen  = 0xff4ade80;
    static constexpr juce::uint32 vuYellow = 0xfffacc15;
    static constexpr juce::uint32 vuRed    = 0xfff87171;
}

// =============================================================================
// Typography — 4 sizes only
// =============================================================================
namespace TntTypography
{
    constexpr float display = 20.0f;   // logo, brand name
    constexpr float title   = 13.0f;   // section headers, band names, preset name
    constexpr float body    = 11.0f;   // labels, values, frequencies, gains
    constexpr float caption = 9.0f;    // fine print, hints, version
}

// =============================================================================
// Spacing — 8px grid system
// =============================================================================
namespace TntSpacing
{
    constexpr int unit = 8;
    constexpr int xs   = 4;
    constexpr int sm   = 8;
    constexpr int md   = 16;
    constexpr int lg   = 24;
    constexpr int xl   = 32;
}

// =============================================================================
// Custom LookAndFeel
// =============================================================================
class TntLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TntLookAndFeel();

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height,
                      bool isButtonDown, int buttonX, int buttonY,
                      int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override;
};

// =============================================================================
class FreqResponseComponent;

// =============================================================================
// SidebarComponent — Left panel (not used in final UI, kept for compilation)
// =============================================================================
class SidebarComponent : public juce::Component
{
public:
    SidebarComponent();
    ~SidebarComponent() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    juce::ComboBox presetCombo;
    juce::TextButton prevPresetBtn, nextPresetBtn;
    juce::TextButton addPresetBtn, deletePresetBtn, loadPresetBtn;

private:
    juce::Label logoLabel;
    juce::Label subBrandLabel;
    juce::Label presetSectionLabel;
    juce::Label aboutSectionLabel, aboutDescLabel, versionLabel;
    juce::Label brandingLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SidebarComponent)
};

// =============================================================================
// OutputMeterComponent — Right panel: VU meters + output gain
// =============================================================================
class OutputMeterComponent : public juce::Component,
                             private juce::Timer
{
public:
    explicit OutputMeterComponent(TntCqAudioProcessor& proc);
    ~OutputMeterComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;

private:
    TntCqAudioProcessor& processorRef;
    juce::Label outputLabel;
    juce::Label outputValueLabel;
    juce::Slider outputGainFader;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> faderAttachment;

    float levelDbL = -120.0f;
    float levelDbR = -120.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OutputMeterComponent)
};

// =============================================================================
// TopBarComponent — Center top bar: brand, preset nav, A/B, bypass
// =============================================================================
class TopBarComponent : public juce::Component
{
public:
    TopBarComponent();
    ~TopBarComponent() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    juce::ComboBox presetCombo;
    juce::TextButton prevPresetBtn, nextPresetBtn;
    juce::Label presetNameLabel;
    juce::TextButton saveBtn, deletePresetBtn, expandBtn, abBtn;
    juce::ToggleButton bypassToggle;
    juce::ToggleButton smoothToggle;

private:
    juce::Label logoLabel, subBrandLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TopBarComponent)
};

// =============================================================================
// BandControlPanel — One band's control panel (knobs + shelf/bell for LS/HS)
// =============================================================================
class BandControlPanel : public juce::Component
{
public:
    BandControlPanel(int bandIdx, juce::AudioProcessorValueTreeState& apvts);
    ~BandControlPanel() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setEnabled(bool shouldBeEnabled);
    bool isEnabled() const;

    int getBandIndex() const { return bandIndex; }

private:
    int bandIndex;
    juce::AudioProcessorValueTreeState& apvts;

    juce::Label bandHeaderLabel;
    juce::ToggleButton enableToggle;
    juce::Label freqLabel, gainLabel, qLabel;
    juce::Label freqValue, gainValue, qValue;
    juce::Slider freqSlider, gainSlider, qSlider;
    juce::TextButton shelfBtn, bellBtn;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> enableAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> freqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> qAttachment;

    bool bandEnabled = true;

    void updateToggleVisuals();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BandControlPanel)
};

// =============================================================================
// FreqResponseComponent — Interactive EQ graph
// =============================================================================
class FreqResponseComponent : public juce::Component,
                               private juce::Timer
{
public:
    explicit FreqResponseComponent(TntCqAudioProcessor& proc);
    ~FreqResponseComponent() override;

    void paint(juce::Graphics& g) override;
    void timerCallback() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e,
                        const juce::MouseWheelDetails& wheel) override;

private:
    TntCqAudioProcessor& processorRef;

    static constexpr int kNumPoints = 256;
    float responseDb[kNumPoints] = {};
    float freqHz[kNumPoints]     = {};
    float smoothedSpectrum[TntCqAudioProcessor::kMaxSpectrumBins] = {};

    void computeResponse();
    void drawSpectrum(juce::Graphics& g);

    double freqToX(double freqHz) const;
    double dbToY(double db) const;
    double xToFreq(double x) const;
    double yToDb(double y) const;

    juce::Rectangle<float> plotArea;

    int draggedBand = -1;
    bool draggingGain = false;
    bool draggingFreq = false;

    int bandAtPosition(juce::Point<float> pos, float maxDist = 18.0f) const;
    juce::Point<float> bandScreenPos(int bandIndex) const;
    float bandFreqParam(int bandIndex) const;
    float bandGainParam(int bandIndex) const;
    bool  bandHasGain(int bandIndex) const;
    bool  bandHasTypeToggle(int bandIndex) const;
    bool  bandIsPeakMode(int bandIndex) const;

    void setFreqParam(int bandIndex, float newFreqHz);
    void setGainParam(int bandIndex, float newGainDb);
    void adjustQParam(int bandIndex, float delta);
    void toggleBandType(int bandIndex);

    int dominantBandForFreq(float fHz) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FreqResponseComponent)
};

// =============================================================================
// BottomStatusBar — designer credit
// =============================================================================
class BottomStatusBar : public juce::Component
{
public:
    BottomStatusBar();
    ~BottomStatusBar() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    juce::TextButton hqBtn;

private:
    juce::Label designerLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BottomStatusBar)
};

// =============================================================================
// Editor
// =============================================================================
class TntCqAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit TntCqAudioProcessorEditor(TntCqAudioProcessor&);
    ~TntCqAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    TntCqAudioProcessor& processorRef;
    TntLookAndFeel tntLAF;

    TopBarComponent topBar;
    FreqResponseComponent freqResponseComp;
    BottomStatusBar statusBar;
    OutputMeterComponent outputMeter;

    std::unique_ptr<BandControlPanel> bandPanels[TntCqAudioProcessor::NumBands];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> smoothAttachment;

    juce::ValueTree stateA, stateB, savedUserPreset;
    juce::String userPresetName { "Saved User" };
    bool showingStateA = true;
    bool applyingStoredState = false;
    bool isExpanded = false;

    void applyPreset(int presetId);
    void selectAdjacentPreset(int direction);
    void saveUserPreset();
    void saveUserPresetAs(const juce::String& presetName);
    void switchAB();
    void toggleExpanded();
    void syncPresetLabels();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TntCqAudioProcessorEditor)
};
