#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
void Biquad::set (double sr, double f, bool hp) noexcept
{
    f = juce::jlimit (10.0, sr * 0.45, f);
    const double w0 = juce::MathConstants<double>::twoPi * f / sr;
    const double c = std::cos (w0), s = std::sin (w0);
    const double alpha = s / (2.0 * 0.70710678);
    const double a0 = 1.0 + alpha;

    double nb0, nb1;
    if (hp) { nb0 = (1.0 + c) * 0.5; nb1 = -(1.0 + c); }
    else    { nb0 = (1.0 - c) * 0.5; nb1 =  (1.0 - c); }

    b0 = (float) (nb0 / a0);
    b1 = (float) (nb1 / a0);
    b2 = (float) (nb0 / a0);
    a1 = (float) (-2.0 * c / a0);
    a2 = (float) ((1.0 - alpha) / a0);
}

void OnePole::set (double sr, double f) noexcept
{
    f = juce::jlimit (10.0, sr * 0.45, f);
    a = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * f / sr));
}

//==============================================================================
static juce::String hzToText (float v, int)
{
    return v < 1000.0f ? juce::String (juce::roundToInt (v)) + " Hz"
                       : juce::String (v / 1000.0f, 2) + " kHz";
}

static float textToHz (const juce::String& t)
{
    auto v = t.retainCharacters ("0123456789.,").replaceCharacter (',', '.').getFloatValue();
    if (t.containsIgnoreCase ("k")) v *= 1000.0f;
    return v;
}

juce::AudioProcessorValueTreeState::ParameterLayout MateoDelayAudioProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto oneDec = [] (const String& suffix)
    {
        return AudioParameterFloatAttributes()
                 .withLabel (suffix)
                 .withStringFromValueFunction ([] (float v, int) { return String (v, 1); });
    };

    auto dbAttr = AudioParameterFloatAttributes()
                    .withLabel ("dB")
                    .withStringFromValueFunction ([] (float v, int) { return String (v, 1); });

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::mode, 1 }, "Delay Mode",
                                                         StringArray { "Delay", "TempoDelay" }, 0));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::gainL, 1 }, "Gain L",
                                                        NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, dbAttr));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::gainR, 1 }, "Gain R",
                                                        NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, dbAttr));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::mixL, 1 }, "Mix L",
                                                        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, oneDec ("%")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::mixR, 1 }, "Mix R",
                                                        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, oneDec ("%")));

    NormalisableRange<float> msRange (1.0f, 2000.0f, 0.1f);
    msRange.setSkewForCentre (300.0f);
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::delayL, 1 }, "Delay L", msRange, 212.1f, oneDec ("ms")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::delayR, 1 }, "Delay R", msRange, 219.7f, oneDec ("ms")));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::fbL, 1 }, "Feedback L",
                                                        NormalisableRange<float> (0.0f, 95.0f, 0.1f), 35.0f, oneDec ("%")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::fbR, 1 }, "Feedback R",
                                                        NormalisableRange<float> (0.0f, 95.0f, 0.1f), 35.0f, oneDec ("%")));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::tempo, 1 }, "Tempo",
                                                        NormalisableRange<float> (30.0f, 300.0f, 0.1f), 120.0f, oneDec ("BPM")));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::sync, 1 }, "Host Sync", true));

    StringArray dens;
    for (auto d : kDenominators) dens.add ("/ " + String (d));

    p.push_back (std::make_unique<AudioParameterInt>    (ParameterID { ParamIDs::numL, 1 }, "L-Delay Num", 1, 16, 1));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::denL, 1 }, "L-Delay Den", dens, 3));   // 1/4
    p.push_back (std::make_unique<AudioParameterInt>    (ParameterID { ParamIDs::numR, 1 }, "R-Delay Num", 1, 16, 3));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::denR, 1 }, "R-Delay Den", dens, 5));   // 3/8

    NormalisableRange<float> hpRange (20.0f, 2000.0f, 1.0f);
    hpRange.setSkewForCentre (200.0f);
    NormalisableRange<float> lpRange (500.0f, 20000.0f, 1.0f);
    lpRange.setSkewForCentre (3200.0f);

    auto hzAttr = AudioParameterFloatAttributes()
                    .withLabel ("Hz")
                    .withStringFromValueFunction (hzToText)
                    .withValueFromStringFunction (textToHz);

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::hpFreq, 1 }, "Highpass", hpRange, 226.0f, hzAttr));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::lpFreq, 1 }, "Lowpass",  lpRange, 3200.0f, hzAttr));

    StringArray filterModes { "off", "6 dB", "12 dB" };
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::hpMode, 1 }, "HP Mode", filterModes, 1));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::lpMode, 1 }, "LP Mode", filterModes, 1));

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::outMode, 1 }, "Output",
                                                         StringArray { "stereo", "ping-pong", "mono" }, 0));

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::link, 1 },     "Link L/R", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::meterOut, 1 }, "Meter Output", false));

    return { p.begin(), p.end() };
}

//==============================================================================
MateoDelayAudioProcessor::MateoDelayAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MateoDelay", createLayout())
{
    for (int c = 0; c < 2; ++c)
    {
        meterLevel[(size_t) c] = 0.0f;
        peakHold[(size_t) c] = 0.0f;
    }

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    pMode = get (ParamIDs::mode);
    pGain[0] = get (ParamIDs::gainL);   pGain[1] = get (ParamIDs::gainR);
    pMix[0]  = get (ParamIDs::mixL);    pMix[1]  = get (ParamIDs::mixR);
    pDelay[0]= get (ParamIDs::delayL);  pDelay[1]= get (ParamIDs::delayR);
    pFb[0]   = get (ParamIDs::fbL);     pFb[1]   = get (ParamIDs::fbR);
    pTempo   = get (ParamIDs::tempo);   pSync    = get (ParamIDs::sync);
    pNum[0]  = get (ParamIDs::numL);    pNum[1]  = get (ParamIDs::numR);
    pDen[0]  = get (ParamIDs::denL);    pDen[1]  = get (ParamIDs::denR);
    pHp      = get (ParamIDs::hpFreq);  pLp      = get (ParamIDs::lpFreq);
    pHpMode  = get (ParamIDs::hpMode);  pLpMode  = get (ParamIDs::lpMode);
    pOutMode = get (ParamIDs::outMode); pMeterOut= get (ParamIDs::meterOut);
}

bool MateoDelayAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo())
        return false;

    return in.size() <= out.size();
}

void MateoDelayAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    bufSize = (int) std::ceil (sr * 6.0) + 8;   // up to ~6 s of delay

    for (auto& b : buffer)
        b.assign ((size_t) bufSize, 0.0f);

    writePos = 0;
    delaySmoothCoeff = (float) (1.0 - std::exp (-1.0 / (0.05 * sr)));   // ~50 ms glide

    for (int c = 0; c < 2; ++c)
    {
        hpBq[(size_t) c].reset(); lpBq[(size_t) c].reset();
        hp1[(size_t) c].reset();  lp1[(size_t) c].reset();

        gainSm[(size_t) c].reset (sr, 0.03);
        mixSm[(size_t) c].reset (sr, 0.03);
        fbSm[(size_t) c].reset (sr, 0.03);

        gainSm[(size_t) c].setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pGain[c]->load()));
        mixSm[(size_t) c].setCurrentAndTargetValue (pMix[c]->load() * 0.01f);
        fbSm[(size_t) c].setCurrentAndTargetValue (pFb[c]->load() * 0.01f);
    }

    const bool tempoMode = pMode->load() > 0.5f;
    for (int c = 0; c < 2; ++c)
        curDelay[(size_t) c] = targetDelaySamples (tempoMode, pDelay[c]->load(), (int) pNum[c]->load(),
                                                   (int) pDen[c]->load(), pTempo->load());
    lastHp = lastLp = -1.0f;
}

float MateoDelayAudioProcessor::targetDelaySamples (bool tempoMode, float ms, int num, int denIndex, double bpm) const noexcept
{
    double samples;
    if (! tempoMode)
    {
        samples = ms * 0.001 * sr;
    }
    else
    {
        const int den = kDenominators[(size_t) juce::jlimit (0, (int) kDenominators.size() - 1, denIndex)];
        const double wholeNoteSec = 240.0 / juce::jmax (1.0, bpm);
        samples = (double) num / (double) den * wholeNoteSec * sr;
    }
    return (float) juce::jlimit (1.0, (double) bufSize - 4.0, samples);
}

float MateoDelayAudioProcessor::readDelay (int ch, float delaySamples) const noexcept
{
    float rp = (float) writePos - delaySamples;
    while (rp < 0.0f) rp += (float) bufSize;

    const int i0 = (int) rp;
    const int i1 = (i0 + 1) % bufSize;
    const float frac = rp - (float) i0;
    const auto& b = buffer[(size_t) ch];
    return b[(size_t) i0] + frac * (b[(size_t) i1] - b[(size_t) i0]);
}

float MateoDelayAudioProcessor::filterSample (int ch, float x, int hpMode, int lpMode) noexcept
{
    const auto c = (size_t) ch;
    if (hpMode == 1) x = hp1[c].hp (x);
    else if (hpMode == 2) x = hpBq[c].process (x);

    if (lpMode == 1) x = lp1[c].lp (x);
    else if (lpMode == 2) x = lpBq[c].process (x);
    return x;
}

void MateoDelayAudioProcessor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n = audio.getNumSamples();

    for (int i = numIn; i < numOut; ++i)
        audio.clear (i, 0, n);

    if (bufSize <= 0 || numOut == 0)
        return;

    // ---- tempo -------------------------------------------------------------
    double bpm = pTempo->load();
    if (pSync->load() > 0.5f)
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto hostBpm = pos->getBpm())
                    bpm = *hostBpm;
    effectiveBpm = bpm;

    const bool tempoMode = pMode->load() > 0.5f;
    float target[2];
    for (int c = 0; c < 2; ++c)
    {
        target[c] = targetDelaySamples (tempoMode, pDelay[c]->load(), (int) pNum[c]->load(), (int) pDen[c]->load(), bpm);
        gainSm[(size_t) c].setTargetValue (juce::Decibels::decibelsToGain (pGain[c]->load()));
        mixSm[(size_t) c].setTargetValue (pMix[c]->load() * 0.01f);
        fbSm[(size_t) c].setTargetValue (pFb[c]->load() * 0.01f);
    }

    // ---- filters -----------------------------------------------------------
    const float hpF = pHp->load(), lpF = pLp->load();
    if (hpF != lastHp)
    {
        for (int c = 0; c < 2; ++c) { hpBq[(size_t) c].setHighpass (sr, hpF); hp1[(size_t) c].set (sr, hpF); }
        lastHp = hpF;
    }
    if (lpF != lastLp)
    {
        for (int c = 0; c < 2; ++c) { lpBq[(size_t) c].setLowpass (sr, lpF); lp1[(size_t) c].set (sr, lpF); }
        lastLp = lpF;
    }

    const int hpMode  = (int) pHpMode->load();
    const int lpMode  = (int) pLpMode->load();
    const int outMode = (int) pOutMode->load();   // 0 stereo, 1 ping-pong, 2 mono
    const bool meterOutput = pMeterOut->load() > 0.5f;

    float* outL = audio.getWritePointer (0);
    float* outR = numOut > 1 ? audio.getWritePointer (1) : nullptr;
    const bool stereoIn = numIn > 1;

    float peak[2] = { 0.0f, 0.0f };

    for (int i = 0; i < n; ++i)
    {
        const float rawL = outL[i];
        const float rawR = stereoIn ? outR[i] : rawL;

        float inL = rawL * gainSm[0].getNextValue();
        float inR = rawR * gainSm[1].getNextValue();

        const float mL = mixSm[0].getNextValue(), mR = mixSm[1].getNextValue();
        const float fL = fbSm[0].getNextValue(),  fR = fbSm[1].getNextValue();

        curDelay[0] += (target[0] - curDelay[0]) * delaySmoothCoeff;
        curDelay[1] += (target[1] - curDelay[1]) * delaySmoothCoeff;

        const float wetL = filterSample (0, readDelay (0, curDelay[0]), hpMode, lpMode);
        const float wetR = filterSample (1, readDelay (1, curDelay[1]), hpMode, lpMode);

        float wL, wR, oWetL, oWetR, dryL = inL, dryR = inR;

        switch (outMode)
        {
            case 1: // ping-pong: summed input enters left line, echoes bounce L <-> R
            {
                const float sum = 0.5f * (inL + inR);
                wL = sum + fL * wetR;
                wR = fR * wetL;
                oWetL = wetL; oWetR = wetR;
                break;
            }
            case 2: // mono
            {
                const float sum = 0.5f * (inL + inR);
                wL = sum + fL * wetL;
                wR = sum + fR * wetR;
                oWetL = oWetR = 0.5f * (wetL + wetR);
                dryL = dryR = sum;
                break;
            }
            default: // stereo
                wL = inL + fL * wetL;
                wR = inR + fR * wetR;
                oWetL = wetL; oWetR = wetR;
                break;
        }

        buffer[0][(size_t) writePos] = juce::jlimit (-4.0f, 4.0f, wL);
        buffer[1][(size_t) writePos] = juce::jlimit (-4.0f, 4.0f, wR);
        if (++writePos >= bufSize) writePos = 0;

        const float yL = dryL * (1.0f - mL) + oWetL * mL;
        const float yR = dryR * (1.0f - mR) + oWetR * mR;

        if (outR != nullptr) { outL[i] = yL; outR[i] = yR; }
        else                 { outL[i] = 0.5f * (yL + yR); }

        if (meterOutput)
        {
            peak[0] = juce::jmax (peak[0], std::abs (yL));
            peak[1] = juce::jmax (peak[1], std::abs (outR != nullptr ? yR : yL));
        }
        else
        {
            peak[0] = juce::jmax (peak[0], std::abs (inL));
            peak[1] = juce::jmax (peak[1], std::abs (inR));
        }
    }

    for (size_t c = 0; c < 2; ++c)
    {
        if (peak[c] > meterLevel[c].load()) meterLevel[c] = peak[c];
        if (peak[c] > peakHold[c].load())   peakHold[c]   = peak[c];
    }
}

//==============================================================================
void MateoDelayAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MateoDelayAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* MateoDelayAudioProcessor::createEditor()
{
    return new MateoDelayAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MateoDelayAudioProcessor();
}
