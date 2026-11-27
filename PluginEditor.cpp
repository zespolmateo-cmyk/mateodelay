#include "PluginEditor.h"

using namespace juce;
using namespace MateoColours;

static constexpr int kWidth  = 880;
static constexpr int kHeight = 440;

static Font uiFont (float h, bool bold = false)
{
    return Font (FontOptions (h).withStyle (bold ? "Bold" : "Regular"));
}

//==============================================================================
// LookAndFeel
//==============================================================================
MateoLookAndFeel::MateoLookAndFeel()
{
    setColour (ResizableWindow::backgroundColourId, bg);
    setColour (Slider::textBoxTextColourId, text);
    setColour (Slider::textBoxBackgroundColourId, well);
    setColour (Slider::textBoxOutlineColourId, panelEdge);
    setColour (Slider::textBoxHighlightColourId, accent.withAlpha (0.4f));
    setColour (Slider::backgroundColourId, well);
    setColour (Slider::thumbColourId, accent);
    setColour (Slider::trackColourId, accent);
    setColour (TextButton::buttonColourId, panel);
    setColour (TextButton::buttonOnColourId, accent);
    setColour (TextButton::textColourOffId, dim);
    setColour (TextButton::textColourOnId, bg);
    setColour (ComboBox::backgroundColourId, well);
    setColour (ComboBox::textColourId, text);
    setColour (ComboBox::outlineColourId, panelEdge);
    setColour (ComboBox::arrowColourId, accent);
    setColour (PopupMenu::backgroundColourId, panel);
    setColour (PopupMenu::textColourId, text);
    setColour (PopupMenu::highlightedBackgroundColourId, accent);
    setColour (PopupMenu::highlightedTextColourId, bg);
    setColour (Label::textColourId, text);
    setColour (TextEditor::backgroundColourId, well);
    setColour (TextEditor::textColourId, text);
    setColour (TextEditor::highlightColourId, accent.withAlpha (0.4f));
    setColour (CaretComponent::caretColourId, accent);
}

void MateoLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h,
                                         float sliderPos, float minPos, float maxPos,
                                         Slider::SliderStyle style, Slider& s)
{
    if (style != Slider::LinearVertical)
    {
        // LinearBar (tempo): flat well with accent fill
        auto r = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
        g.setColour (well);
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (s.findColour (Slider::trackColourId).withAlpha (s.isEnabled() ? 0.35f : 0.12f));
        g.fillRoundedRectangle (r.withRight (sliderPos), 4.0f);
        g.setColour (panelEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
        ignoreUnused (minPos, maxPos);
        return;
    }

    const auto fill = s.findColour (Slider::trackColourId);
    const float cx = (float) x + (float) w * 0.5f;
    const float top = (float) y, bottom = (float) (y + h);

    // tick marks
    g.setColour (panelEdge.brighter (0.25f));
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = top + (bottom - top) * (float) i / 10.0f;
        const float len = (i % 5 == 0) ? 9.0f : 5.0f;
        g.drawHorizontalLine ((int) ty, cx - 16.0f - len, cx - 16.0f);
        g.drawHorizontalLine ((int) ty, cx + 16.0f, cx + 16.0f + len);
    }

    // track
    auto track = Rectangle<float> (cx - 2.5f, top, 5.0f, bottom - top);
    g.setColour (well);
    g.fillRoundedRectangle (track, 2.5f);
    g.setColour (fill.withAlpha (s.isEnabled() ? 0.9f : 0.3f));
    g.fillRoundedRectangle (track.withTop (sliderPos), 2.5f);

    // glow
    g.setColour (fill.withAlpha (0.12f));
    g.fillRoundedRectangle (track.withTop (sliderPos).expanded (3.0f, 0.0f), 4.0f);

    // thumb
    auto thumb = Rectangle<float> (30.0f, 16.0f).withCentre ({ cx, sliderPos });
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (thumb.translated (0.0f, 2.0f), 4.0f);
    g.setGradientFill (ColourGradient (Colour (0xfff2f4f7), thumb.getX(), thumb.getY(),
                                       Colour (0xffaab2bd), thumb.getX(), thumb.getBottom(), false));
    g.fillRoundedRectangle (thumb, 4.0f);
    g.setColour (Colour (0xff6b7480));
    for (int i = -1; i <= 1; i += 2)
        g.drawHorizontalLine ((int) (sliderPos + (float) i * 4.0f), thumb.getX() + 6.0f, thumb.getRight() - 6.0f);
    g.setColour (fill);
    g.fillRect (thumb.getX() + 4.0f, sliderPos - 1.0f, thumb.getWidth() - 8.0f, 2.0f);

    ignoreUnused (minPos, maxPos);
}

void MateoLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&,
                                             bool isHighlighted, bool isDown)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();

    Colour c = on ? b.findColour (TextButton::buttonOnColourId) : panel.brighter (0.06f);
    if (isDown)             c = c.darker (0.2f);
    else if (isHighlighted) c = c.brighter (0.12f);

    g.setColour (c);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? c.brighter (0.3f) : panelEdge.brighter (0.1f));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void MateoLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool,
                                     int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setColour (well);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (box.hasKeyboardFocus (false) ? accent : panelEdge);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    Path arrow;
    const float ax = (float) w - 11.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (accent);
    g.fillPath (arrow);
}

Font MateoLookAndFeel::getTextButtonFont (TextButton&, int buttonHeight)
{
    return uiFont (jmin (13.0f, (float) buttonHeight * 0.6f), true);
}

Font MateoLookAndFeel::getComboBoxFont (ComboBox&)
{
    return uiFont (13.0f, true);
}

Label* MateoLookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (uiFont (12.5f, true));
    l->setColour (Label::textColourId, text);
    l->setColour (Label::backgroundColourId, well);
    l->setColour (Label::outlineColourId, panelEdge);
    l->setJustificationType (Justification::centred);
    return l;
}

//==============================================================================
// Level meter
//==============================================================================
void LevelMeter::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (well);
    g.fillRoundedRectangle (r, 5.0f);

    const float minDb = -40.0f, maxDb = 10.0f;
    auto inner = r.reduced (6.0f, 8.0f);
    auto scaleArea = inner.removeFromLeft (22.0f);
    const float barW = (inner.getWidth() - 6.0f) * 0.5f;

    auto dbToY = [&] (float db)
    {
        return jmap (jlimit (minDb, maxDb, db), minDb, maxDb, inner.getBottom(), inner.getY());
    };

    // scale
    g.setFont (uiFont (9.5f));
    for (float db = maxDb; db >= minDb; db -= 10.0f)
    {
        const float yy = dbToY (db);
        g.setColour (db > 0.0f ? Colour (0xffff5a5a) : dim);
        g.drawText (db > 0.0f ? "+" + String ((int) db) : String ((int) db),
                    Rectangle<float> (scaleArea.getX() - 4.0f, yy - 6.0f, scaleArea.getWidth(), 12.0f),
                    Justification::centredRight);
        g.setColour (panelEdge);
        g.drawHorizontalLine ((int) yy, inner.getX(), inner.getRight());
    }

    ColourGradient grad (Colour (0xffff4d4d), 0.0f, dbToY (maxDb), Colour (0xff2fd17a), 0.0f, dbToY (minDb), false);
    grad.addColour (1.0 - (double) ((0.0f - minDb) / (maxDb - minDb)), Colour (0xfff2d34a));
    grad.addColour (1.0 - (double) ((-12.0f - minDb) / (maxDb - minDb)), Colour (0xff6fe08a));

    for (int c = 0; c < 2; ++c)
    {
        auto bar = Rectangle<float> (inner.getX() + 4.0f + (float) c * (barW + 4.0f), inner.getY(), barW - 2.0f, inner.getHeight());
        g.setColour (Colours::white.withAlpha (0.04f));
        g.fillRoundedRectangle (bar, 2.0f);

        const float db = Decibels::gainToDecibels (level[c], -100.0f);
        if (db > minDb)
        {
            auto lit = bar.withTop (dbToY (db));
            g.setGradientFill (grad);
            g.fillRoundedRectangle (lit, 2.0f);
        }
    }

    g.setColour (dim);
    g.setFont (uiFont (10.0f, true));
    g.drawText ("L", Rectangle<float> (inner.getX() + 4.0f, r.getBottom() - 9.0f, barW, 9.0f), Justification::centred);
    g.drawText ("R", Rectangle<float> (inner.getX() + 8.0f + barW, r.getBottom() - 9.0f, barW, 9.0f), Justification::centred);
}

//==============================================================================
// ChoiceButtons
//==============================================================================
ChoiceButtons::ChoiceButtons (RangedAudioParameter& param, const StringArray& labels, bool vertical)
    : isVertical (vertical)
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = buttons.add (new TextButton (labels[i]));
        b->onClick = [this, i] { attachment->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }

    attachment = std::make_unique<ParameterAttachment> (param, [this] (float v)
    {
        const int idx = roundToInt (v);
        for (int i = 0; i < buttons.size(); ++i)
            buttons[i]->setToggleState (i == idx, dontSendNotification);
    });
    attachment->sendInitialUpdate();
}

void ChoiceButtons::resized()
{
    auto r = getLocalBounds();
    const int n = buttons.size();
    if (n == 0) return;

    if (isVertical)
    {
        const int h = r.getHeight() / n;
        for (auto* b : buttons) b->setBounds (r.removeFromTop (h).reduced (0, 2));
    }
    else
    {
        const int w = r.getWidth() / n;
        for (auto* b : buttons) b->setBounds (r.removeFromLeft (w).reduced (2, 0));
    }
}

//==============================================================================
// Editor
//==============================================================================
MateoDelayAudioProcessorEditor::MateoDelayAudioProcessorEditor (MateoDelayAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      tabs   (*p.apvts.getParameter (ParamIDs::mode),   { "DELAY", "TEMPO DELAY" }, false),
      hpMode (*p.apvts.getParameter (ParamIDs::hpMode), { "off", "6 dB", "12 dB" }, true),
      lpMode (*p.apvts.getParameter (ParamIDs::lpMode), { "off", "6 dB", "12 dB" }, true)
{
    setLookAndFeel (&lnf);

    addAndMakeVisible (tabs);
    addAndMakeVisible (hpMode);
    addAndMakeVisible (lpMode);

    // ---- input section ----
    addAndMakeVisible (meter);
    peakLabel.setJustificationType (Justification::centred);
    peakLabel.setFont (uiFont (14.0f, true));
    peakLabel.setColour (Label::textColourId, accent);
    peakLabel.setColour (Label::backgroundColourId, well);
    peakLabel.setColour (Label::outlineColourId, panelEdge);
    addAndMakeVisible (peakLabel);

    resetButton.setTooltip ("Reset peak hold");
    resetButton.onClick = [this] { proc.resetPeaks(); };
    addAndMakeVisible (resetButton);

    ioButton.setClickingTogglesState (true);
    ioButton.setTooltip ("Meter: input / output");
    addAndMakeVisible (ioButton);
    buttonAtts.push_back (std::make_unique<ButtonAtt> (proc.apvts, ParamIDs::meterOut, ioButton));

    // ---- sliders ----
    auto addSlider = [this] (Slider& s, const char* id, Colour c)
    {
        setupVSlider (s, c);
        sliderAtts.push_back (std::make_unique<SliderAtt> (proc.apvts, id, s));
    };

    addSlider (gainL,  ParamIDs::gainL,  accent);  addSlider (gainR,  ParamIDs::gainR,  accent2);
    addSlider (mixL,   ParamIDs::mixL,   accent);  addSlider (mixR,   ParamIDs::mixR,   accent2);
    addSlider (delayL, ParamIDs::delayL, accent);  addSlider (delayR, ParamIDs::delayR, accent2);
    addSlider (numL,   ParamIDs::numL,   accent);  addSlider (numR,   ParamIDs::numR,   accent2);
    addSlider (fbL,    ParamIDs::fbL,    accent);  addSlider (fbR,    ParamIDs::fbR,    accent2);
    addSlider (hpSlider, ParamIDs::hpFreq, accent);
    addSlider (lpSlider, ParamIDs::lpFreq, accent);

    tempoSlider.setSliderStyle (Slider::LinearBar);
    tempoSlider.setColour (Slider::trackColourId, accent);
    tempoSlider.setColour (Slider::textBoxTextColourId, text);
    addAndMakeVisible (tempoSlider);
    sliderAtts.push_back (std::make_unique<SliderAtt> (proc.apvts, ParamIDs::tempo, tempoSlider));

    syncButton.setClickingTogglesState (true);
    syncButton.setTooltip ("Follow host tempo");
    addAndMakeVisible (syncButton);
    buttonAtts.push_back (std::make_unique<ButtonAtt> (proc.apvts, ParamIDs::sync, syncButton));

    hostBpmLabel.setJustificationType (Justification::centred);
    hostBpmLabel.setFont (uiFont (12.5f, true));
    hostBpmLabel.setColour (Label::textColourId, accent);
    hostBpmLabel.setColour (Label::backgroundColourId, well);
    hostBpmLabel.setColour (Label::outlineColourId, panelEdge);
    hostBpmLabel.setInterceptsMouseClicks (false, false);
    addChildComponent (hostBpmLabel);

    // denominators
    for (auto* box : { &denL, &denR })
    {
        int id = 1;
        for (auto d : kDenominators) box->addItem ("/ " + String (d), id++);
        box->setJustificationType (Justification::centred);
        addAndMakeVisible (*box);
    }
    comboAtts.push_back (std::make_unique<ComboAtt> (proc.apvts, ParamIDs::denL, denL));
    comboAtts.push_back (std::make_unique<ComboAtt> (proc.apvts, ParamIDs::denR, denR));

    outMode.addItemList ({ "stereo", "ping-pong", "mono" }, 1);
    outMode.setJustificationType (Justification::centred);
    addAndMakeVisible (outMode);
    comboAtts.push_back (std::make_unique<ComboAtt> (proc.apvts, ParamIDs::outMode, outMode));

    linkButton.setClickingTogglesState (true);
    linkButton.setTooltip ("Link left and right faders");
    addAndMakeVisible (linkButton);
    buttonAtts.push_back (std::make_unique<ButtonAtt> (proc.apvts, ParamIDs::link, linkButton));

    linkPair (gainL, gainR);
    linkPair (mixL, mixR);
    linkPair (delayL, delayR);
    linkPair (numL, numR);
    linkPair (fbL, fbR);

    modeWatcher = std::make_unique<ParameterAttachment> (*proc.apvts.getParameter (ParamIDs::mode),
                                                         [this] (float) { updateModeVisibility(); });
    modeWatcher->sendInitialUpdate();

    setSize (kWidth, kHeight);
    startTimerHz (30);
}

MateoDelayAudioProcessorEditor::~MateoDelayAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MateoDelayAudioProcessorEditor::setupVSlider (Slider& s, Colour fill)
{
    s.setSliderStyle (Slider::LinearVertical);
    s.setTextBoxStyle (Slider::TextBoxBelow, false, 46, 20);
    s.setColour (Slider::trackColourId, fill);
    s.setMouseDragSensitivity (300);
    s.setDoubleClickReturnValue (false, 0.0);
    addAndMakeVisible (s);
}

void MateoDelayAudioProcessorEditor::linkPair (Slider& a, Slider& b)
{
    auto make = [this] (Slider& src, Slider& dst)
    {
        src.onValueChange = [this, &src, &dst]
        {
            if (linking || ! linkButton.getToggleState() || ! src.isMouseOverOrDragging (true))
                return;
            const ScopedValueSetter<bool> guard (linking, true);
            dst.setValue (src.getValue(), sendNotificationSync);
        };
    };
    make (a, b);
    make (b, a);
}

void MateoDelayAudioProcessorEditor::updateModeVisibility()
{
    const bool tempoMode = proc.apvts.getRawParameterValue (ParamIDs::mode)->load() > 0.5f;

    delayL.setVisible (! tempoMode);
    delayR.setVisible (! tempoMode);

    for (Component* c : { (Component*) &numL, (Component*) &numR, (Component*) &denL, (Component*) &denR,
                          (Component*) &tempoSlider, (Component*) &syncButton })
        c->setVisible (tempoMode);

    repaint();
}

void MateoDelayAudioProcessorEditor::timerCallback()
{
    for (size_t c = 0; c < 2; ++c)
    {
        const float v = proc.meterLevel[c].exchange (0.0f);
        shown[c] = jmax (v, shown[c] * 0.82f);
    }
    meter.setLevels (shown[0], shown[1]);

    const float hold = jmax (proc.peakHold[0].load(), proc.peakHold[1].load());
    const float holdDb = Decibels::gainToDecibels (hold, -100.0f);
    peakLabel.setText (hold <= 0.0f ? "-inf dB" : String (holdDb, 1) + " dB", dontSendNotification);
    peakLabel.setColour (Label::textColourId, holdDb > 0.0f ? Colour (0xffff5a5a) : accent);

    ioButton.setButtonText (ioButton.getToggleState() ? "OUT" : "IN");

    const bool tempoMode = proc.apvts.getRawParameterValue (ParamIDs::mode)->load() > 0.5f;
    const bool sync = syncButton.getToggleState();
    tempoSlider.setEnabled (! sync);
    hostBpmLabel.setVisible (tempoMode && sync);
    if (tempoMode && sync)
        hostBpmLabel.setText (String (proc.effectiveBpm.load(), 1) + " BPM", dontSendNotification);
}

//==============================================================================
void MateoDelayAudioProcessorEditor::paint (Graphics& g)
{
    // background
    g.setGradientFill (ColourGradient (Colour (0xff171a21), 0.0f, 0.0f, bg, 0.0f, (float) getHeight(), false));
    g.fillAll();

    // header bar
    auto header = getLocalBounds().removeFromTop (52);
    g.setColour (Colours::black.withAlpha (0.25f));
    g.fillRect (header);
    g.setColour (panelEdge);
    g.drawHorizontalLine (header.getBottom(), 0.0f, (float) getWidth());

    g.setFont (uiFont (24.0f, true));
    g.setColour (accent);
    g.drawText ("MATEO", 18, 10, 90, 32, Justification::centredLeft);
    g.setColour (text);
    g.drawText ("DELAY", 104, 10, 90, 32, Justification::centredLeft);
    g.setFont (uiFont (10.5f));
    g.setColour (dim);
    g.drawText ("stereo delay  |  v1.0", getWidth() - 170, 10, 155, 32, Justification::centredRight);

    // panels
    auto drawPanel = [&] (Rectangle<int> r, const String& title)
    {
        auto rf = r.toFloat();
        g.setColour (panel);
        g.fillRoundedRectangle (rf, 8.0f);
        g.setColour (panelEdge);
        g.drawRoundedRectangle (rf.reduced (0.5f), 8.0f, 1.0f);
        g.setColour (accent.withAlpha (0.8f));
        g.fillRoundedRectangle (rf.getX() + 12.0f, rf.getY() + 10.0f, 3.0f, 14.0f, 1.5f);
        g.setColour (text);
        g.setFont (uiFont (13.0f, true));
        g.drawText (title.toUpperCase(), r.getX() + 20, r.getY() + 8, r.getWidth() - 24, 18, Justification::centredLeft);
    };

    drawPanel (secInput,  "Input");
    drawPanel (secGain,   "Gain");
    drawPanel (secDelay,  "Delay");
    drawPanel (secFilter, "Filter");
    drawPanel (secMode,   "Mode");

    const bool tempoMode = proc.apvts.getRawParameterValue (ParamIDs::mode)->load() > 0.5f;

    auto subLabel = [&] (Rectangle<int> col, const String& t)
    {
        g.setColour (dim);
        g.setFont (uiFont (11.5f, true));
        g.drawText (t, col.getX(), col.getY(), col.getWidth(), 16, Justification::centred);
    };

    subLabel (colGain, "L        R");
    subLabel (colMix, "Mix");
    subLabel (colDelay, tempoMode ? "L-Delay  Tempo  R-Delay" : "Delay");
    subLabel (colFb, "Feedback");
    subLabel (colHp, "Highpass");
    subLabel (colLp, "Lowpass");
    subLabel (modeOutLbl, "Output");
    subLabel (modeHpLbl, "HP-Mode");
    subLabel (modeLpLbl, "LP-Mode");

    // column separators in delay section
    g.setColour (panelEdge);
    g.drawVerticalLine (colDelay.getX() - 6, (float) colDelay.getY() + 4.0f, (float) colDelay.getBottom() - 4.0f);
    g.drawVerticalLine (colFb.getX() - 6,    (float) colFb.getY() + 4.0f,    (float) colFb.getBottom() - 4.0f);
    g.drawVerticalLine (colLp.getX() - 6,    (float) colLp.getY() + 4.0f,    (float) colLp.getBottom() - 4.0f);
}

void MateoDelayAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    auto header = area.removeFromTop (52);
    tabs.setBounds (header.withX (210).withWidth (250).reduced (0, 12));

    area = area.reduced (12).withTrimmedTop (2);

    secInput  = area.removeFromLeft (104); area.removeFromLeft (8);
    secGain   = area.removeFromLeft (112); area.removeFromLeft (8);
    secMode   = area.removeFromRight (118); area.removeFromRight (8);
    secFilter = area.removeFromRight (150); area.removeFromRight (8);
    secDelay  = area;

    auto content = [] (Rectangle<int> sec) { return sec.withTrimmedTop (32).reduced (8, 0).withTrimmedBottom (10); };

    // ---- input ----
    {
        auto r = content (secInput);
        auto bottom = r.removeFromBottom (24);
        resetButton.setBounds (bottom.removeFromLeft (bottom.getWidth() / 2).reduced (2, 0));
        ioButton.setBounds (bottom.reduced (2, 0));
        r.removeFromBottom (6);
        peakLabel.setBounds (r.removeFromBottom (26));
        r.removeFromBottom (6);
        meter.setBounds (r);
    }

    auto placePair = [] (Rectangle<int> r, Slider& a, Slider& b)
    {
        const int w = r.getWidth() / 2;
        a.setBounds (r.removeFromLeft (w).reduced (1, 0));
        b.setBounds (r.reduced (1, 0));
    };

    // ---- gain ----
    {
        colGain = content (secGain);
        placePair (colGain.withTrimmedTop (20), gainL, gainR);
    }

    // ---- delay ----
    {
        auto r = content (secDelay);
        linkButton.setBounds (secDelay.getRight() - 64, secDelay.getY() + 8, 52, 20);

        const int colW = (r.getWidth() - 24) / 3;
        colMix   = r.removeFromLeft (colW); r.removeFromLeft (12);
        colDelay = r.removeFromLeft (colW); r.removeFromLeft (12);
        colFb    = r;

        placePair (colMix.withTrimmedTop (20), mixL, mixR);
        placePair (colDelay.withTrimmedTop (20), delayL, delayR);
        placePair (colFb.withTrimmedTop (20), fbL, fbR);

        // tempo layout
        auto t = colDelay.withTrimmedTop (20);
        auto tempoRow = t.removeFromTop (24);
        syncButton.setBounds (tempoRow.removeFromRight (48));
        tempoRow.removeFromRight (4);
        tempoSlider.setBounds (tempoRow);
        hostBpmLabel.setBounds (tempoSlider.getBounds());
        t.removeFromTop (6);
        auto dens = t.removeFromBottom (22);
        t.removeFromBottom (4);
        placePair (t, numL, numR);
        denL.setBounds (dens.removeFromLeft (dens.getWidth() / 2).reduced (3, 0));
        denR.setBounds (dens.reduced (3, 0));
    }

    // ---- filter ----
    {
        auto r = content (secFilter);
        colHp = r.removeFromLeft ((r.getWidth() - 12) / 2); r.removeFromLeft (12);
        colLp = r;
        hpSlider.setBounds (colHp.withTrimmedTop (20));
        lpSlider.setBounds (colLp.withTrimmedTop (20));
        hpSlider.setTextBoxStyle (Slider::TextBoxBelow, false, colHp.getWidth(), 20);
        lpSlider.setTextBoxStyle (Slider::TextBoxBelow, false, colLp.getWidth(), 20);
    }

    // ---- mode ----
    {
        auto r = content (secMode);
        modeOutLbl = r.removeFromTop (18);
        outMode.setBounds (r.removeFromTop (24));
        r.removeFromTop (10);
        modeHpLbl = r.removeFromTop (18);
        hpMode.setBounds (r.removeFromTop (84));
        r.removeFromTop (8);
        modeLpLbl = r.removeFromTop (18);
        lpMode.setBounds (r.removeFromTop (84));
    }
}
