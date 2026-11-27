#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <vector>

namespace ParamIDs
{
    inline constexpr const char* mode     = "mode";      // 0 = Delay (ms), 1 = TempoDelay
    inline constexpr const char* gainL    = "gainL";
    inline constexpr const char* gainR    = "gainR";
    inline constexpr const char* mixL     = "mixL";
    inline constexpr const char* mixR     = "mixR";
    inline constexpr const char* delayL   = "delayL";
    inline constexpr const char* delayR   = "delayR";
    inline constexpr const char* fbL      = "fbL";
    inline constexpr const char* fbR      = "fbR";
    inline constexpr const char* tempo    = "tempo";
    inline constexpr const char* sync     = "sync";
    inline constexpr const char* numL     = "numL";
    inline constexpr const char* denL     = "denL";
    inline constexpr const char* numR     = "numR";
    inline constexpr const char* denR     = "denR";
    inline constexpr const char* hpFreq   = "hpFreq";
    inline constexpr const char* lpFreq   = "lpFreq";
    inline constexpr const char* hpMode   = "hpMode";
    inline constexpr const char* lpMode   = "lpMode";
    inline constexpr const char* outMode  = "outMode";
    inline constexpr const char* link     = "link";
    inline constexpr const char* meterOut = "meterOut";
}

// Denominators offered in TempoDelay mode (note value = num / den of a whole note)
inline const std::array<int, 10> kDenominators { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32 };

//==============================================================================
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void reset() noexcept { z1 = z2 = 0; }
    void setLowpass  (double sr, double f) noexcept { set (sr, f, false); }
    void setHighpass (double sr, double f) noexcept { set (sr, f, true); }

private:
    void set (double sr, double f, bool hp) noexcept;
};

struct OnePole
{
    float a = 0, z = 0;
    void set (double sr, double f) noexcept;
    float lp (float x) noexcept { z += a * (x - z); return z; }
    float hp (float x) noexcept { return x - lp (x); }
    void reset() noexcept { z = 0; }
};

//==============================================================================
class MateoDelayAudioProcessor : public juce::AudioProcessor
{
public:
    MateoDelayAudioProcessor();
    ~MateoDelayAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Mateo Delay"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;

    // Metering (read by the editor)
    std::array<std::atomic<float>, 2> meterLevel;
    std::array<std::atomic<float>, 2> peakHold;
    std::atomic<double> effectiveBpm { 120.0 };
    void resetPeaks() noexcept { peakHold[0] = 0.0f; peakHold[1] = 0.0f; }

private:
    float readDelay (int ch, float delaySamples) const noexcept;
    float filterSample (int ch, float x, int hpMode, int lpMode) noexcept;
    float targetDelaySamples (bool tempoMode, float ms, int num, int denIndex, double bpm) const noexcept;

    double sr = 44100.0;
    std::array<std::vector<float>, 2> buffer;
    int bufSize = 0, writePos = 0;
    std::array<float, 2> curDelay { 1000.0f, 1000.0f };
    float delaySmoothCoeff = 0.001f;

    std::array<Biquad, 2> hpBq, lpBq;
    std::array<OnePole, 2> hp1, lp1;
    float lastHp = -1.0f, lastLp = -1.0f;

    std::array<juce::SmoothedValue<float>, 2> gainSm, mixSm, fbSm;

    // cached parameter pointers
    std::atomic<float>* pMode; std::atomic<float>* pGain[2]; std::atomic<float>* pMix[2];
    std::atomic<float>* pDelay[2]; std::atomic<float>* pFb[2]; std::atomic<float>* pTempo;
    std::atomic<float>* pSync; std::atomic<float>* pNum[2]; std::atomic<float>* pDen[2];
    std::atomic<float>* pHp; std::atomic<float>* pLp; std::atomic<float>* pHpMode;
    std::atomic<float>* pLpMode; std::atomic<float>* pOutMode; std::atomic<float>* pMeterOut;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoDelayAudioProcessor)
};
