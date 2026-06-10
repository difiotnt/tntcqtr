#include "PluginProcessor.h"
#include "PluginEditor.h"

// =============================================================================
TntCqAudioProcessor::TntCqAudioProcessor()
    : juce::AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    // Initialize smoothed gains to unity (0 dB)
    for (int i = 0; i < NumBands; ++i)
        smoothedBandGain[i].setCurrentAndTargetValue(1.0f);
    smoothedOutputGain.setCurrentAndTargetValue(1.0f);

    // Set ramp lengths — short for responsive feel, long enough to avoid zipper
    // noise. Band gains ramp per-block (~35ms at 256-sample blocks).
    for (int i = 0; i < NumBands; ++i)
        smoothedBandGain[i].reset(6);
    smoothedOutputGain.reset(64);

    // Initialise output level meters
    outputLevelL.reset(128);
    outputLevelR.reset(128);
    outputLevelL.setCurrentAndTargetValue(-120.0f);
    outputLevelR.setCurrentAndTargetValue(-120.0f);
}

TntCqAudioProcessor::~TntCqAudioProcessor() = default;

// =============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
TntCqAudioProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    // Helper: create a frequency parameter with log-friendly range
    auto makeFreqParam = [](const String& id, int versionHint,
                            const String& name,
                            float minHz, float maxHz, float defaultHz)
    {
        return std::make_unique<AudioParameterFloat>(
            ParameterID { id, versionHint }, name,
            NormalisableRange<float>(minHz, maxHz, 1.0f,
                1.0f / std::log2(maxHz / minHz)),  // skew for log feel
            defaultHz,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction(
                    [](float v, int)
                    {
                        if (v >= 1000.0f)
                            return String(v / 1000.0f, 2) + " kHz";
                        return String(static_cast<int>(v)) + " Hz";
                    })
                .withLabel("Hz"));
    };

    // Helper: create a gain parameter (-18 .. +18 dB)
    auto makeGainParam = [](const String& id, int versionHint,
                            const String& name)
    {
        return std::make_unique<AudioParameterFloat>(
            ParameterID { id, versionHint }, name,
            NormalisableRange<float>(-18.0f, 18.0f, 0.1f),
            0.0f,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction(
                    [](float v, int)
                    {
                        if (v >= 0.0f)
                            return "+" + String(v, 1) + " dB";
                        return String(v, 1) + " dB";
                    })
                .withLabel("dB"));
    };

    // Helper: create a Q parameter
    auto makeQParam = [](const String& id, int versionHint,
                         const String& name)
    {
        return std::make_unique<AudioParameterFloat>(
            ParameterID { id, versionHint }, name,
            NormalisableRange<float>(0.3f, 10.0f, 0.01f,
                1.0f / std::log2(10.0f / 0.3f)),  // skew for log feel
            1.0f,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction(
                    [](float v, int) { return String(v, 2); })
                .withLabel("Q"));
    };

    // Helper: create an enable toggle
    auto makeEnableParam = [](const String& id, int versionHint,
                              const String& name, bool defaultVal)
    {
        return std::make_unique<AudioParameterBool>(
            ParameterID { id, versionHint }, name, defaultVal);
    };

    // Helper: create a filter type choice (Shelf / Bell) for LS and HS
    auto makeTypeParam = [](const String& id, int versionHint,
                            const String& name)
    {
        return std::make_unique<AudioParameterChoice>(
            ParameterID { id, versionHint }, name,
            StringArray { "Shelf", "Bell" }, 0);
    };

    // -------------------------------------------------------------------------
    // Band 1 — High Pass Filter (HPF)
    // -------------------------------------------------------------------------
    layout.add(makeEnableParam("band1_enabled", 1, "HP Enable", true));
    layout.add(makeFreqParam("band1_freq", 1, "HP Freq", 20.0f, 2000.0f, 20.0f));
    layout.add(std::make_unique<AudioParameterFloat>(
        ParameterID { "band1_q", 1 }, "HP Resonance",
        NormalisableRange<float>(0.5f, 2.5f, 0.01f, 0.55f),
        0.7071f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction([](float v, int) { return String(v, 2); })
            .withLabel("Q")));

    // -------------------------------------------------------------------------
    // Band 2 — Low Shelf / Bell (switchable)
    // -------------------------------------------------------------------------
    layout.add(makeEnableParam("band2_enabled", 1, "LS Enable", true));
    layout.add(makeTypeParam("band2_type", 1, "LS Type"));
    layout.add(makeFreqParam("band2_freq", 1, "LS Freq", 20.0f, 2000.0f, 100.0f));
    layout.add(makeGainParam("band2_gain", 1, "LS Gain"));
    layout.add(makeQParam("band2_q", 1, "LS Q"));

    // -------------------------------------------------------------------------
    // Band 3 — Low Mid Bell
    // -------------------------------------------------------------------------
    layout.add(makeEnableParam("band3_enabled", 1, "LM Enable", true));
    layout.add(makeFreqParam("band3_freq", 1, "LM Freq", 80.0f, 5000.0f, 500.0f));
    layout.add(makeGainParam("band3_gain", 1, "LM Gain"));
    layout.add(makeQParam("band3_q", 1, "LM Q"));

    // -------------------------------------------------------------------------
    // Band 4 — Mid Bell
    // -------------------------------------------------------------------------
    layout.add(makeEnableParam("band4_enabled", 1, "MID Enable", true));
    layout.add(makeFreqParam("band4_freq", 1, "MID Freq", 150.0f, 10000.0f, 1200.0f));
    layout.add(makeGainParam("band4_gain", 1, "MID Gain"));
    layout.add(makeQParam("band4_q", 1, "MID Q"));

    // -------------------------------------------------------------------------
    // Band 5 — High Mid Bell
    // -------------------------------------------------------------------------
    layout.add(makeEnableParam("band5_enabled", 1, "HM Enable", true));
    layout.add(makeFreqParam("band5_freq", 1, "HM Freq", 500.0f, 20000.0f, 3000.0f));
    layout.add(makeGainParam("band5_gain", 1, "HM Gain"));
    layout.add(makeQParam("band5_q", 1, "HM Q"));

    // -------------------------------------------------------------------------
    // Band 6 — High Shelf / Bell (switchable)
    // -------------------------------------------------------------------------
    layout.add(makeEnableParam("band6_enabled", 1, "HS Enable", true));
    layout.add(makeTypeParam("band6_type", 1, "HS Type"));
    layout.add(makeFreqParam("band6_freq", 1, "HS Freq", 1000.0f, 20000.0f, 8000.0f));
    layout.add(makeGainParam("band6_gain", 1, "HS Gain"));
    layout.add(makeQParam("band6_q", 1, "HS Q"));

    // -------------------------------------------------------------------------
    // Band 7 — Low Pass Filter (LPF)
    // -------------------------------------------------------------------------
    layout.add(makeEnableParam("band7_enabled", 1, "LP Enable", true));
    layout.add(makeFreqParam("band7_freq", 1, "LP Freq", 1000.0f, 20000.0f, 20000.0f));
    layout.add(std::make_unique<AudioParameterFloat>(
        ParameterID { "band7_q", 1 }, "LP Resonance",
        NormalisableRange<float>(0.5f, 2.5f, 0.01f, 0.55f),
        0.7071f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction([](float v, int) { return String(v, 2); })
            .withLabel("Q")));

    // -------------------------------------------------------------------------
    // Output Gain
    // -------------------------------------------------------------------------
    layout.add(std::make_unique<AudioParameterFloat>(
        ParameterID { "output_gain", 1 }, "Output",
        NormalisableRange<float>(-18.0f, 18.0f, 0.1f),
        0.0f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction(
                [](float v, int)
                {
                    if (v >= 0.0f)
                        return "+" + String(v, 1) + " dB";
                    return String(v, 1) + " dB";
                })
            .withLabel("dB")));

    layout.add(std::make_unique<AudioParameterBool>(
        ParameterID { "bypass", 1 }, "Bypass", false));

    layout.add(std::make_unique<AudioParameterBool>(
        ParameterID { "coeff_smoothing", 1 }, "Coeff Smoothing", false));

    return layout;
}

// =============================================================================
const juce::String TntCqAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool TntCqAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // Only support stereo or mono (mono-in/stereo-out also accepted)
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::disabled()
     && layouts.getMainInputChannelSet() != layouts.getMainOutputChannelSet())
        return false;

    return true;
}

bool TntCqAudioProcessor::acceptsMidi() const  { return false; }
bool TntCqAudioProcessor::producesMidi() const { return false; }
double TntCqAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int TntCqAudioProcessor::getNumPrograms()           { return 1; }
int TntCqAudioProcessor::getCurrentProgram()        { return 0; }
void TntCqAudioProcessor::setCurrentProgram(int)     {}
const juce::String TntCqAudioProcessor::getProgramName(int) { return {}; }
void TntCqAudioProcessor::changeProgramName(int, const juce::String&) {}

// =============================================================================
void TntCqAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void TntCqAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr)
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

bool TntCqAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* TntCqAudioProcessor::createEditor()
{
    return new TntCqAudioProcessorEditor(*this);
}

// =============================================================================
// Lifecycle
// =============================================================================
void TntCqAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    if (sampleRate <= 0.0)
        return;

    currentSampleRate = sampleRate;

    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < NumBands; ++i)
            biquads[ch][i].reset();

    for (int i = 0; i < NumBands; ++i)
        smoothedBandGain[i].setCurrentAndTargetValue(1.0f);
    smoothedOutputGain.setCurrentAndTargetValue(1.0f);

    for (int i = 0; i < NumBands; ++i)
        bandWasEnabled[i] = false;
    // Biquads start uninitialized; coefficients are set on first processBlock

    spectrumFifo.fill(0.0f);
    spectrumFftData.fill(0.0f);
    spectrumFifoIndex = 0;
    for (auto& snapshot : spectrumSnapshots)
        snapshot = SpectrumSnapshot {};
}

void TntCqAudioProcessor::releaseResources()
{
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < NumBands; ++i)
            biquads[ch][i].reset();
}

// =============================================================================
// updateBiquadCoefficients
// =============================================================================
void TntCqAudioProcessor::updateBiquadCoefficients(int bandIndex, double sampleRate)
{
    static const char* bandPrefixes[NumBands] = {
        "band1_", "band2_", "band3_", "band4_", "band5_", "band6_", "band7_"
    };

    auto getFloat = [&](const char* name) -> float {
        auto* p = apvts.getRawParameterValue(juce::String(bandPrefixes[bandIndex]) + name);
        return p != nullptr ? p->load() : 0.0f;
    };

    float freq = getFloat("freq");
    float sr = static_cast<float>(sampleRate);
    freq = juce::jmax(10.0f, juce::jmin(freq, sr * 0.49f));

    int type = 0;   // default Bell
    float q = 1.0f;
    float gainDB = 0.0f;

    switch (bandIndex)
    {
    case BandHP:
    {
        type = 3; // LowCut (HPF)
        auto* qp = apvts.getRawParameterValue("band1_q");
        q = qp != nullptr ? qp->load() : 0.7071f;
        gainDB = 0.0f;
        break;
    }

    case BandLS:
    {
        auto* tp = apvts.getRawParameterValue("band2_type");
        q = getFloat("q");
        gainDB = getFloat("gain");
        type = (tp != nullptr && tp->load() >= 0.5f) ? 0 : 1; // Bell or LowShelf
        break;
    }

    case BandLM:
    case BandMID:
    case BandHM:
    {
        type = 0; // Bell
        q = getFloat("q");
        gainDB = getFloat("gain");
        break;
    }

    case BandHS:
    {
        auto* tp = apvts.getRawParameterValue("band6_type");
        q = getFloat("q");
        gainDB = getFloat("gain");
        type = (tp != nullptr && tp->load() >= 0.5f) ? 0 : 2; // Bell or HighShelf
        break;
    }

    case BandLP:
    {
        type = 4; // HighCut (LPF)
        auto* qp = apvts.getRawParameterValue("band7_q");
        q = qp != nullptr ? qp->load() : 0.7071f;
        gainDB = 0.0f;
        break;
    }
    }

    for (int ch = 0; ch < 2; ++ch)
        biquads[ch][bandIndex].updateCoefficients(type, freq, q, gainDB, sampleRate);
}

// =============================================================================
// processBlock
// =============================================================================
void TntCqAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Clear unused output channels
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const double sampleRate = (currentSampleRate > 0.0) ? currentSampleRate : getSampleRate();
    const int numSamples = buffer.getNumSamples();

    // Parameter ID prefixes per band
    static const char* bandPrefixes[NumBands] = {
        "band1_", "band2_", "band3_", "band4_", "band5_", "band6_", "band7_"
    };

    auto* bypassParam = apvts.getRawParameterValue("bypass");
    const bool bypassed = bypassParam != nullptr && bypassParam->load() >= 0.5f;

    if (!bypassed)
    {
        // Per-block: update smoothed gain targets from APVTS
        for (int i = 0; i < NumBands; ++i)
        {
            auto* gainParam = apvts.getRawParameterValue(
                String(bandPrefixes[i]) + "gain");
            if (gainParam != nullptr)
            {
                float gainDB = gainParam->load();
                smoothedBandGain[i].setTargetValue(
                    juce::Decibels::decibelsToGain(gainDB, -120.0f));
            }
        }

        auto* outputGainParam = apvts.getRawParameterValue("output_gain");
        float outputGainDB = (outputGainParam != nullptr) ? outputGainParam->load() : 0.0f;
        smoothedOutputGain.setTargetValue(
            juce::Decibels::decibelsToGain(outputGainDB, -120.0f));

        // Read smoothing param
        auto* smoothParam = apvts.getRawParameterValue("coeff_smoothing");
        const bool useSmoothing = smoothParam != nullptr && smoothParam->load() >= 0.5f;

        // Collect enabled state per band and update coefficients
        bool enabled[NumBands];
        for (int i = 0; i < NumBands; ++i)
        {
            auto* enabledParam = apvts.getRawParameterValue(
                String(bandPrefixes[i]) + "enabled");
            enabled[i] = (enabledParam != nullptr) && (enabledParam->load() >= 0.5f);

            // Detect enable transition: off -> on resets filter to prevent transients
            if (enabled[i] && !bandWasEnabled[i])
            {
                biquads[0][i].reset();
                biquads[1][i].reset();
                updateBiquadCoefficients(i, sampleRate);
            }
            bandWasEnabled[i] = enabled[i];

            if (enabled[i])
                updateBiquadCoefficients(i, sampleRate);
        }

        // Process sample-by-sample through all bands
        if (numSamples > 0 && totalNumOutputChannels > 0)
        {
            auto* left = buffer.getWritePointer(0);
            auto* right = (totalNumInputChannels > 1) ? buffer.getWritePointer(1) : nullptr;

            for (int s = 0; s < numSamples; ++s)
            {
                float inL = left[s];
                float inR = right ? right[s] : inL;

                for (int i = 0; i < NumBands; ++i)
                {
                    if (enabled[i])
                    {
                        inL = biquads[0][i].process(inL, useSmoothing);
                        inR = biquads[1][i].process(inR, useSmoothing);
                    }
                }

                // Apply output gain with per-sample smoothing
                float gain = smoothedOutputGain.getNextValue();
                left[s] = inL * gain;
                if (right) right[s] = inR * gain;
            }
        }


    }

    if (numSamples > 0 && totalNumOutputChannels > 0)
    {
        const auto* left = buffer.getReadPointer(0);
        const auto* right = (totalNumOutputChannels > 1) ? buffer.getReadPointer(1) : nullptr;
        float peakL = 0.0f, peakR = 0.0f;
        for (int s = 0; s < numSamples; ++s)
        {
            peakL = juce::jmax(peakL, std::abs(left[s]));
            if (right != nullptr)
                peakR = juce::jmax(peakR, std::abs(right[s]));
        }
        if (right == nullptr) peakR = peakL;
        outputLevelL.setTargetValue(juce::Decibels::gainToDecibels(
            juce::jmax(peakL, 1e-6f), -120.0f));
        outputLevelR.setTargetValue(juce::Decibels::gainToDecibels(
            juce::jmax(peakR, 1e-6f), -120.0f));
        outputLevelL.skip(static_cast<int>(numSamples));
        outputLevelR.skip(static_cast<int>(numSamples));

        updateSpectrumAnalyser(buffer);
    }
}

void TntCqAudioProcessor::updateSpectrumAnalyser(const juce::AudioBuffer<float>& buffer)
{
    const int channels = buffer.getNumChannels();
    const int samples = buffer.getNumSamples();
    if (channels <= 0 || samples <= 0 || currentSampleRate <= 0.0)
        return;

    const auto* left = buffer.getReadPointer(0);
    const auto* right = (channels > 1) ? buffer.getReadPointer(1) : nullptr;

    for (int s = 0; s < samples; ++s)
    {
        const float mono = right != nullptr ? (left[s] + right[s]) * 0.5f : left[s];
        spectrumFifo[static_cast<size_t>(spectrumFifoIndex++)] = mono;

        if (spectrumFifoIndex == kSpectrumFftSize)
        {
            spectrumFifoIndex = 0;
            spectrumFftData.fill(0.0f);
            std::copy(spectrumFifo.begin(), spectrumFifo.end(), spectrumFftData.begin());
            spectrumWindow.multiplyWithWindowingTable(spectrumFftData.data(),
                                                       static_cast<size_t>(kSpectrumFftSize));
            spectrumFft.performFrequencyOnlyForwardTransform(spectrumFftData.data());

            const int wIdx = spectrumWriteIndex.load(std::memory_order_relaxed);
            auto& snapshot = spectrumSnapshots[wIdx];
            snapshot.numBins = kMaxSpectrumBins;
            snapshot.sampleRate = static_cast<float>(currentSampleRate);
            snapshot.valid = true;

            const float normalise = static_cast<float>(kSpectrumFftSize) * 0.5f;
            for (int i = 0; i < kMaxSpectrumBins; ++i)
                snapshot.magnitudes[i] = spectrumFftData[static_cast<size_t>(i)] / normalise;

            spectrumWriteIndex.store(1 - wIdx, std::memory_order_release);
        }
    }
}

// =============================================================================
// getMagnitudeAtFreq — compute response directly from APVTS parameter values.
// (Reads params live → instant visual feedback, no audio-thread dependency.)
// =============================================================================
double TntCqAudioProcessor::getMagnitudeAtFreq(double freqHz) const
{
    auto* bypassParam = apvts.getRawParameterValue("bypass");
    if (bypassParam != nullptr && bypassParam->load() >= 0.5f)
        return 0.0;

    const double sampleRate = currentSampleRate;
    if (sampleRate <= 0.0 || freqHz <= 0.0)
        return 0.0;

    freqHz = juce::jmin(freqHz, sampleRate * 0.49);
    const double w     = 2.0 * juce::MathConstants<double>::pi * freqHz / sampleRate;
    const double cosW  = std::cos(w);
    const double sinW  = std::sin(w);
    const double cos2W = std::cos(2.0 * w);
    const double sin2W = std::sin(2.0 * w);

    double totalMagLinear = 1.0;
    const float sr = static_cast<float>(sampleRate);

    static const char* px[NumBands] = {
        "band1_", "band2_", "band3_", "band4_", "band5_", "band6_", "band7_"
    };

    // Helper lambda: evaluate a biquad from raw coefficients
    auto evalBiquad = [&](double b0, double b1, double b2,
                           double a1, double a2) -> double
    {
        double nr = b0 + b1 * cosW + b2 * cos2W;
        double ni =     -(b1 * sinW + b2 * sin2W);
        double dr = 1.0 + a1 * cosW + a2 * cos2W;
        double di =     -(a1 * sinW + a2 * sin2W);
        double ms = (nr * nr + ni * ni) / (dr * dr + di * di);
        return std::sqrt(juce::jmax(ms, 1e-20));
    };

    for (int i = 0; i < NumBands; ++i)
    {
        // Enabled?
        auto* en = apvts.getRawParameterValue(juce::String(px[i]) + "enabled");
        if (en == nullptr || en->load() < 0.5f)
            continue;

        // Band frequency from APVTS (clamped)
        float bf = juce::jmin(
            apvts.getRawParameterValue(juce::String(px[i]) + "freq")->load(),
            sr * 0.49f);
        bf = juce::jmax(bf, 10.0f);   // hard floor prevents nullptr from JUCE factories

        // Compute ideal biquad coefficients from current parameter values.
        // We use JUCE's factory functions — they allocate, but the display
        // runs at low priority and modern allocators handle this fine.
        using Coeffs = juce::dsp::IIR::Coefficients<float>;

        switch (i)
        {
        case BandHP:
        {
            auto* qp = apvts.getRawParameterValue("band1_q");
            const float q = qp != nullptr ? qp->load() : 0.7071f;
            auto c = Coeffs::makeHighPass(sr, bf, q);
            if (c == nullptr) break;
            totalMagLinear *= evalBiquad(
                c->coefficients[0], c->coefficients[1], c->coefficients[2],
                c->coefficients[3], c->coefficients[4]);
            break;
        }
        case BandLS:
        {
            auto* tp = apvts.getRawParameterValue("band2_type");
            float q   = apvts.getRawParameterValue("band2_q")->load();
            float g   = juce::Decibels::decibelsToGain(
                apvts.getRawParameterValue("band2_gain")->load(), -120.0f);
            bool isBell = (tp != nullptr && tp->load() >= 0.5f);
            auto c = isBell ? Coeffs::makePeakFilter(sr, bf, q, g)
                            : Coeffs::makeLowShelf(sr, bf, q, g);
            if (c == nullptr) break;
            totalMagLinear *= evalBiquad(
                c->coefficients[0], c->coefficients[1], c->coefficients[2],
                c->coefficients[3], c->coefficients[4]);
            break;
        }
        case BandLM:
        case BandMID:
        case BandHM:
        {
            float q = apvts.getRawParameterValue(juce::String(px[i]) + "q")->load();
            float g = juce::Decibels::decibelsToGain(
                apvts.getRawParameterValue(juce::String(px[i]) + "gain")->load(), -120.0f);
            auto c = Coeffs::makePeakFilter(sr, bf, q, g);
            if (c == nullptr) break;
            totalMagLinear *= evalBiquad(
                c->coefficients[0], c->coefficients[1], c->coefficients[2],
                c->coefficients[3], c->coefficients[4]);
            break;
        }
        case BandHS:
        {
            auto* tp = apvts.getRawParameterValue("band6_type");
            float q   = apvts.getRawParameterValue("band6_q")->load();
            float g   = juce::Decibels::decibelsToGain(
                apvts.getRawParameterValue("band6_gain")->load(), -120.0f);
            bool isBell = (tp != nullptr && tp->load() >= 0.5f);
            auto c = isBell ? Coeffs::makePeakFilter(sr, bf, q, g)
                            : Coeffs::makeHighShelf(sr, bf, q, g);
            if (c == nullptr) break;
            totalMagLinear *= evalBiquad(
                c->coefficients[0], c->coefficients[1], c->coefficients[2],
                c->coefficients[3], c->coefficients[4]);
            break;
        }
        case BandLP:
        {
            auto* qp = apvts.getRawParameterValue("band7_q");
            const float q = qp != nullptr ? qp->load() : 0.7071f;
            auto c = Coeffs::makeLowPass(sr, bf, q);
            if (c == nullptr) break;
            totalMagLinear *= evalBiquad(
                c->coefficients[0], c->coefficients[1], c->coefficients[2],
                c->coefficients[3], c->coefficients[4]);
            break;
        }
        }
    }

    return 20.0 * std::log10(juce::jmax(totalMagLinear, 1e-10));
}

// =============================================================================
float TntCqAudioProcessor::getOutputLevelDb(int channel) const
{
    float val = (channel == 0) ? outputLevelL.getCurrentValue()
                               : outputLevelR.getCurrentValue();
    return juce::jlimit(-120.0f, 12.0f, val);
}

// =============================================================================
// JUCE plugin factory
// =============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TntCqAudioProcessor();
}
