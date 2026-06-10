# Coefficient Smoothing Toggle for TNT CQ Transient

> **For Hermes:** Use delegate_task to implement this plan.

**Goal:** Add a "Coefficient Smoothing" toggle parameter that, when ON, uses exponential coefficient interpolation (anti-crackle) on the hand-written Biquad filters; when OFF, snaps coefficients instantly (current behavior).

**Architecture:** Replace JUCE `ProcessorDuplicator<IIR::Filter>` with a simple hand-written `Biquad` struct per channel. The math is identical (Audio EQ Cookbook). The only difference is optional coefficient smoothing. `getMagnitudeAtFreq()` reads directly from APVTS params so it is unaffected.

**Files to modify:**
- `/Volumes/Ext SSD Data/CODING_M4/tnt_cq_transientr/Source/PluginProcessor.h`
- `/Volumes/Ext SSD Data/CODING_M4/tnt_cq_transientr/Source/PluginProcessor.cpp`

**Deploy to:** `~/Library/Audio/Plug-Ins/VST3/` and AU

---

## Implementation Steps

### Step 1: Add Biquad struct + smoothing param to PluginProcessor.h

Replace `FilterType` alias and `filters[]` with:
```cpp
// --- Hand-written Biquad (same math as JUCE IIR, with optional smoothing) ---
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0;
    float a1 = 0, a2 = 0;
    float z1 = 0, z2 = 0;

    // Smoothed targets
    float targetB0 = 1, targetB1 = 0, targetB2 = 0;
    float targetA1 = 0, targetA2 = 0;

    void reset() { z1 = z2 = 0; }

    void setCoefficients(float nb0, float nb1, float nb2, float na1, float na2, bool snap)
    {
        if (snap) { b0 = nb0; b1 = nb1; b2 = nb2; a1 = na1; a2 = na2; }
        targetB0 = nb0; targetB1 = nb1; targetB2 = nb2;
        targetA1 = na1; targetA2 = na2;
    }

    float processSample(float in, float alpha)
    {
        // Smooth coefficients toward target
        b0 += alpha * (targetB0 - b0);
        b1 += alpha * (targetB1 - b1);
        b2 += alpha * (targetB2 - b2);
        a1 += alpha * (targetA1 - a1);
        a2 += alpha * (targetA2 - a2);

        float out = b0 * in + z1;
        z1 = b1 * in - a1 * out + z2;
        z2 = b2 * in - a2 * out;
        return out;
    }
};

static constexpr float kSmoothingAlpha = 0.005f;

Biquad biquads[2][NumBands]; // [channel][band]
bool bandWasEnabled[NumBands] = { ... };
```

Add member: `void updateBiquadCoefficients(int bandIndex, double sampleRate);`

Keep `updateFilterCoefficients()` for now (we'll repurpose or remove it).

### Step 2: Add "coeff_smoothing" parameter to createParameterLayout()

In `createParameterLayout()`, before `return layout;`, add:
```cpp
layout.add(std::make_unique<AudioParameterBool>(
    ParameterID { "coeff_smoothing", 1 }, "Coeff Smoothing", false));
```

### Step 3: Implement updateBiquadCoefficients()

Same logic as `updateFilterCoefficients()` but computes raw b0/b1/b2/a1/a2 coefficients using Audio EQ Cookbook formulas for each filter type (HP, LP, Peak, LowShelf, HighShelf). Then calls `biquads[ch][band].setCoefficients(...)` for each channel.

Filter coefficient formulas (Audio EQ Cookbook):
- **Peak:** A = sqrt(gain), alpha = sin/(2*Q), b0 = 1 + alpha*A, b1 = -2*cos, b2 = 1 - alpha*A, a0 = 1 + alpha/A, a1 = -2*cos, a2 = 1 - alpha/A (then normalize)
- **LowShelf:** similar with A, beta
- **HighShelf:** similar
- **HP/LP:** standard 2nd-order

### Step 4: Update processBlock()

Replace `filters[i].process(context)` with sample-by-sample loop:
```cpp
// Read smoothing param once per block
auto* smoothParam = apvts.getRawParameterValue("coeff_smoothing");
const bool smoothing = smoothParam != nullptr && smoothParam->load() >= 0.5f;
const float alpha = smoothing ? kSmoothingAlpha : 0.0f; // 0 = instant (skip smoothing math)

for (int s = 0; s < numSamples; ++s)
{
    float leftS  = left[s];
    float rightS = right ? right[s] : leftS;
    for (int i = 0; i < NumBands; ++i)
    {
        if (enabled[i])
        {
            leftS  = biquads[0][i].processSample(leftS, alpha);
            rightS = biquads[1][i].processSample(rightS, alpha);
        }
    }
    left[s] = leftS;
    if (right) right[s] = rightS;
}
```

### Step 5: Update prepareToPlay() and releaseResources()

- `prepareToPlay`: reset all biquads, initialize coefficients
- `releaseResources`: reset biquad states

### Step 6: Build + Deploy

```bash
cd "/Volumes/Ext SSD Data/CODING_M4/tnt_cq_transientr"
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j8
```

VST3 + AU auto-deploy via COPY_PLUGIN_AFTER_BUILD.
