#pragma once

#include <JuceHeader.h>

// Biquad Class with optional coefficient smoothing
class Biquad {
public:
  Biquad() { reset(); }
  void reset() {
    x1 = x2 = y1 = y2 = 0.0f;
    initialized = false;
    isSmoothing = false;
  }

  void updateCoefficients(int type, float freq, float q, float gain,
                          double sampleRate) {
    float A = std::pow(10.0f, gain / 40.0f);
    float omega = 2.0f * juce::MathConstants<float>::pi * freq / (float)sampleRate;
    float sn = std::sin(omega);
    float cs = std::cos(omega);
    float alpha = sn / (2.0f * q);

    float b0, b1, b2, a0, a1, a2;

    if (type == 0) { // Bell
      b0 = 1.0f + alpha * A;
      b1 = -2.0f * cs;
      b2 = 1.0f - alpha * A;
      a0 = 1.0f + alpha / A;
      a1 = -2.0f * cs;
      a2 = 1.0f - alpha / A;
    } else if (type == 1) { // LowShelf
      float beta = std::sqrt(A) / q;
      b0 = A * ((A + 1.0f) - (A - 1.0f) * cs + beta * sn);
      b1 = 2.0f * A * ((A - 1.0f) - (A + 1.0f) * cs);
      b2 = A * ((A + 1.0f) - (A - 1.0f) * cs - beta * sn);
      a0 = (A + 1.0f) + (A - 1.0f) * cs + beta * sn;
      a1 = -2.0f * ((A - 1.0f) + (A + 1.0f) * cs);
      a2 = (A + 1.0f) + (A - 1.0f) * cs - beta * sn;
    } else if (type == 2) { // HighShelf
      float beta = std::sqrt(A) / q;
      b0 = A * ((A + 1.0f) + (A - 1.0f) * cs + beta * sn);
      b1 = -2.0f * A * ((A - 1.0f) + (A + 1.0f) * cs);
      b2 = A * ((A + 1.0f) + (A - 1.0f) * cs - beta * sn);
      a0 = (A + 1.0f) - (A - 1.0f) * cs + beta * sn;
      a1 = 2.0f * ((A - 1.0f) - (A + 1.0f) * cs);
      a2 = (A + 1.0f) - (A - 1.0f) * cs - beta * sn;
    } else if (type == 3) { // LowCut (HPF)
      b0 = (1.0f + cs) / 2.0f;
      b1 = -(1.0f + cs);
      b2 = (1.0f + cs) / 2.0f;
      a0 = 1.0f + alpha;
      a1 = -2.0f * cs;
      a2 = 1.0f - alpha;
    } else if (type == 4) { // HighCut (LPF)
      b0 = (1.0f - cs) / 2.0f;
      b1 = 1.0f - cs;
      b2 = (1.0f - cs) / 2.0f;
      a0 = 1.0f + alpha;
      a1 = -2.0f * cs;
      a2 = 1.0f - alpha;
    } else { // Bandpass (type=5)
      b0 = alpha;
      b1 = 0;
      b2 = -alpha;
      a0 = 1.0f + alpha;
      a1 = -2.0f * cs;
      a2 = 1.0f - alpha;
    }

    target_ca0 = b0 / a0; target_ca1 = b1 / a0; target_ca2 = b2 / a0;
    target_cb1 = a1 / a0; target_cb2 = a2 / a0;

    if (!initialized) {
        ca0 = target_ca0; ca1 = target_ca1; ca2 = target_ca2;
        cb1 = target_cb1; cb2 = target_cb2;
        initialized = true;
        isSmoothing = false;
    } else {
        isSmoothing = true;
    }
  }

  float process(float x, bool useSmoothing) {
    if (useSmoothing && isSmoothing) {
        const float alpha = 0.005f;
        ca0 += alpha * (target_ca0 - ca0);
        ca1 += alpha * (target_ca1 - ca1);
        ca2 += alpha * (target_ca2 - ca2);
        cb1 += alpha * (target_cb1 - cb1);
        cb2 += alpha * (target_cb2 - cb2);

        if (std::abs(target_ca0 - ca0) < 1e-6f && std::abs(target_cb1 - cb1) < 1e-6f) {
            ca0 = target_ca0; ca1 = target_ca1; ca2 = target_ca2;
            cb1 = target_cb1; cb2 = target_cb2;
            isSmoothing = false;
        }
    } else if (!useSmoothing) {
        ca0 = target_ca0; ca1 = target_ca1; ca2 = target_ca2;
        cb1 = target_cb1; cb2 = target_cb2;
        isSmoothing = false;
    }

    float y = ca0 * x + ca1 * x1 + ca2 * x2 - cb1 * y1 - cb2 * y2;
    x2 = x1;
    x1 = x;
    y2 = y1;
    y1 = y;
    return y;
  }

private:
  float x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  float ca0 = 0, ca1 = 0, ca2 = 0, cb1 = 0, cb2 = 0;
  float target_ca0 = 0, target_ca1 = 0, target_ca2 = 0, target_cb1 = 0, target_cb2 = 0;
  bool initialized = false;
  bool isSmoothing = false;
};

// =============================================================================
class TntCqAudioProcessor : public juce::AudioProcessor
{
public:
    // -------------------------------------------------------------------------
    TntCqAudioProcessor();
    ~TntCqAudioProcessor() override;

    // -------------------------------------------------------------------------
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    // -------------------------------------------------------------------------
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    // -------------------------------------------------------------------------
    const juce::String getName() const override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // -------------------------------------------------------------------------
    juce::AudioProcessorValueTreeState apvts;

    // -------------------------------------------------------------------------
    // Band indices
    enum BandIndex
    {
        BandHP = 0,  // High Pass
        BandLS = 1,  // Low Shelf / Bell (switchable)
        BandLM = 2,  // Low Mid (Bell)
        BandMID = 3, // Mid (Bell)
        BandHM = 4,  // High Mid (Bell)
        BandHS = 5,  // High Shelf / Bell (switchable)
        BandLP = 6,  // Low Pass
        NumBands = 7
    };

    // -------------------------------------------------------------------------
    // Compute the combined magnitude response (in dB) at a given frequency.
    // Used by the editor to draw the EQ curve.
    double getMagnitudeAtFreq(double freqHz) const;

    // -------------------------------------------------------------------------
    // Output level metering for the VU meters in the editor.
    // Returns the current peak level in dB for the given channel (0 = L, 1 = R).
    float getOutputLevelDb(int channel) const;

    static constexpr int kSpectrumFftOrder = 11;
    static constexpr int kSpectrumFftSize = 1 << kSpectrumFftOrder;
    static constexpr int kMaxSpectrumBins = kSpectrumFftSize / 2 + 1;

    struct SpectrumSnapshot
    {
        float magnitudes[kMaxSpectrumBins] = {};
        int numBins = 0;
        float sampleRate = 44100.0f;
        bool valid = false;
    };

    SpectrumSnapshot getLatestSpectrumSnapshot() const
    {
        const int readIdx = 1 - spectrumWriteIndex.load(std::memory_order_acquire);
        return spectrumSnapshots[readIdx];
    }

private:
    // -------------------------------------------------------------------------
    // Parameter layout
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // -------------------------------------------------------------------------
    // Hand-written Biquad filters: [channel][band]
    Biquad biquads[2][NumBands]; // 0=L, 1=R

    // Update biquad coefficients for a band
    void updateBiquadCoefficients(int bandIndex, double sampleRate);

    // -------------------------------------------------------------------------
    // Smoothed gain values (multiplicative for dB-to-linear interpolation)
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedBandGain[NumBands];
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedOutputGain;

    // -------------------------------------------------------------------------
    // Track previous enable state per band to detect transitions
    // (for filter reset when re-enabling)
    mutable bool bandWasEnabled[NumBands] = {false, false, false, false, false, false, false};

    // -------------------------------------------------------------------------
    void updateSpectrumAnalyser(const juce::AudioBuffer<float>& buffer);

    // -------------------------------------------------------------------------
    // Output peak followers (smoothed peak levels for VU meters)
    juce::LinearSmoothedValue<float> outputLevelL, outputLevelR;
    double currentSampleRate = 0.0;

    juce::dsp::FFT spectrumFft { kSpectrumFftOrder };
    juce::dsp::WindowingFunction<float> spectrumWindow {
        static_cast<size_t>(kSpectrumFftSize),
        juce::dsp::WindowingFunction<float>::hann,
        false
    };
    std::array<float, kSpectrumFftSize> spectrumFifo {};
    std::array<float, kSpectrumFftSize * 2> spectrumFftData {};
    int spectrumFifoIndex = 0;
    SpectrumSnapshot spectrumSnapshots[2];
    std::atomic<int> spectrumWriteIndex { 0 };

    // -------------------------------------------------------------------------
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TntCqAudioProcessor)
};
