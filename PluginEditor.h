#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace MateoColours
{
    const juce::Colour bg        { 0xff111318 };
    const juce::Colour panel     { 0xff1a1e26 };
    const juce::Colour panelEdge { 0xff2a303c };
    const juce::Colour well      { 0xff0c0e12 };
    const juce::Colour accent    { 0xff35d0c2 };   // teal
    const juce::Colour accent2   { 0xffff8a3d };   // orange (right channel)
    const juce::Colour text      { 0xffd8dde6 };
    const juce::Colour dim       { 0xff7b8594 };
}

//==============================================================================
class MateoLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MateoLookAndFeel();

    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h,
                           float sliderPos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool isHighlighted, bool isDown) override;

    void drawComboBox (juce::Graphics&, int w, int h, bool isDown,
                       int bx, int by, int bw, int bh, juce::ComboBox&) override;

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

//==============================================================================
class LevelMeter : public juce::Component
{
public:
    void setLevels (float l, float r) { level[0] = l; level[1] = r; repaint(); }
    void paint (juce::Graphics&) override;

private:
    float level[2] { 0.0f, 0.0f };
};

//==============================================================================
/** Row/column of radio-style buttons bound to a choice parameter. */
class ChoiceButtons : public juce::Component
{
public:
    ChoiceButtons (juce::RangedAudioParameter& param, const juce::StringArray& labels, bool vertical);
    void resized() override;

    juce::OwnedArray<juce::TextButton> buttons;

private:
    std::unique_ptr<juce::ParameterAttachment> attachment;
    bool isVertical;
};

//==============================================================================
class MateoDelayAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit MateoDelayAudioProcessorEditor (MateoDelayAudioProcessor&);
    ~MateoDelayAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupVSlider (juce::Slider&, juce::Colour fill);
    void linkPair (juce::Slider& a, juce::Slider& b);
    void updateModeVisibility();

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    MateoDelayAudioProcessor& proc;
    MateoLookAndFeel lnf;

    // header / tabs
    ChoiceButtons tabs;

    // input
    LevelMeter meter;
    juce::Label peakLabel;
    juce::TextButton resetButton { "R" }, ioButton { "IN" };

    // sliders
    juce::Slider gainL, gainR, mixL, mixR, delayL, delayR, numL, numR, fbL, fbR, hpSlider, lpSlider, tempoSlider;
    juce::ComboBox denL, denR, outMode;
    juce::TextButton syncButton { "HOST" }, linkButton { "LINK" };
    juce::Label hostBpmLabel;

    ChoiceButtons hpMode, lpMode;

    std::vector<std::unique_ptr<SliderAtt>> sliderAtts;
    std::vector<std::unique_ptr<ButtonAtt>> buttonAtts;
    std::vector<std::unique_ptr<ComboAtt>>  comboAtts;
    std::unique_ptr<juce::ParameterAttachment> modeWatcher;

    // layout rects used by paint()
    juce::Rectangle<int> secInput, secGain, secDelay, secFilter, secMode;
    juce::Rectangle<int> colMix, colDelay, colFb, colHp, colLp, colGain;
    juce::Rectangle<int> modeOutLbl, modeHpLbl, modeLpLbl;

    float shown[2] { 0.0f, 0.0f };
    bool linking = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoDelayAudioProcessorEditor)
};
