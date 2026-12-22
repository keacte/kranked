#include "PluginEditor.h"
#include "FaceplateLayout.h"
#include "BinaryData.h"

#if JucePlugin_Build_Standalone
 #include <juce_audio_utils/juce_audio_utils.h>
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

using namespace juce;
static_assert (FP::numKnobs == 8, "PluginEditor.h knob arrays must match the faceplate");

namespace L
{
    constexpr int W = FP::plateW, stripH = 260, H = FP::plateH + stripH;
    const Rectangle<float> strip { 30.0f, (float) FP::plateH + 4.0f, (float) W - 60.0f, (float) stripH - 14.0f };
    const Rectangle<int> lamps { W - 560, FP::plateH + 14, 510, 90 };
    constexpr int cardsY = FP::plateH + 112, cardH = 136, addW = 170, gapX = 14;
    const Colour red { 0xffff2a3a };
    // head colours: Head 1 red, Head 2 blue, Head 3 purple, Head 4 dark red
    const Colour headColour[4] = { Colour (0xffff2a3a), Colour (0xff3d8bff), Colour (0xffa95cff), Colour (0xffa10e22) };
    const Colour headDark[4]   = { Colour (0xff8a0016), Colour (0xff0b2a7a), Colour (0xff3d0d78), Colour (0xff3a0109) };
    const Colour silver { 0xffd4d8db };
    const Colour ink    { 0xffece7dc };
    const Colour mute   { 0xff9aa1a6 };
    const Colour accent { 0xffffb347 };
    // Selector lights sit evenly on a circle round each knob; names sit just outside their light.
    // Same geometry as the web version: 3-way at -55/0/+55 deg, 7-way from -120 to +120 deg in 40 deg steps.
    inline float selAngle (int i, int n) { return n == 3 ? -55.0f + 55.0f * (float) i : -120.0f + 240.0f * (float) i / (float) (n - 1); }
    constexpr float dotRadius = 43.0f, labelGap = 11.0f;
}

static Typeface::Ptr narrowFace()
{
    static Typeface::Ptr t = Typeface::createSystemTypefaceFor (BinaryData::ArchivoNarrow_ttf, (size_t) BinaryData::ArchivoNarrow_ttfSize);
    return t;
}
static Font narrow (float h) { return Font (FontOptions (narrowFace()).withHeight (h)); }

// ============================================================== look and feel
AmpLook::AmpLook()
{
    setColour (Slider::thumbColourId, L::accent);
    setColour (Slider::trackColourId, L::accent);
    setColour (Slider::backgroundColourId, Colour (0xff0c0e10));
    setColour (Slider::textBoxTextColourId, L::ink);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (ToggleButton::textColourId, L::ink);
    setColour (ToggleButton::tickColourId, L::accent);
    setColour (ToggleButton::tickDisabledColourId, Colour (0xff6b6f73));
    setColour (ComboBox::backgroundColourId, Colour (0xff23272b));
    setColour (ComboBox::outlineColourId, Colour (0xff3a4046));
    setColour (ComboBox::textColourId, L::ink);
    setColour (ComboBox::arrowColourId, L::accent);
    setColour (PopupMenu::backgroundColourId, Colour (0xff1a1d20));
    setColour (PopupMenu::textColourId, L::ink);
    setColour (PopupMenu::highlightedBackgroundColourId, L::accent);
    setColour (PopupMenu::highlightedTextColourId, Colour (0xff1a1208));
}

void AmpLook::drawSilverKnob (Graphics& g, Point<float> c, float d, float angle, bool triangle)
{
    const float r = d * 0.5f;
    g.setColour (Colours::black.withAlpha (0.65f));
    g.fillEllipse (Rectangle<float> (d + 4, d + 4).withCentre (c.translated (0, 7)));
    g.setColour (Colour (0xff050505));
    g.fillEllipse (Rectangle<float> (d + 4, d + 4).withCentre (c));
    // knurled skirt (black)
    g.setColour (Colour (0xff2b2d30));
    g.fillEllipse (Rectangle<float> (d, d).withCentre (c));
    g.setColour (Colour (0xff08090a));
    const int teeth = triangle ? 36 : 45;
    for (int i = 0; i < teeth; ++i)
    {
        const float a = MathConstants<float>::twoPi * (float) i / (float) teeth;
        g.drawLine ({ c.getPointOnCircumference (r * 0.74f, a), c.getPointOnCircumference (r - 0.5f, a) }, 2.0f);
    }
    // spun aluminium cap
    const float cr = r * 0.76f;
    g.setColour (Colour (0xff2a2a2a));
    g.fillEllipse (Rectangle<float> (cr * 2 + 2, cr * 2 + 2).withCentre (c));
    const int seg = 64;
    for (int i = 0; i < seg; ++i)
    {
        const float a0 = MathConstants<float>::twoPi * (float) i / seg, a1 = MathConstants<float>::twoPi * (float) (i + 1) / seg + 0.01f;
        const float b = 0.5f + 0.5f * std::cos (4.0f * (a0 + 0.2f));
        Path p; p.addPieSegment (Rectangle<float> (cr * 2, cr * 2).withCentre (c), a0, a1, 0.0f);
        g.setColour (Colour (0xff0d0e0f).interpolatedWith (Colour (0xff3b3e42), b));
        g.fillPath (p);
    }
    g.setColour (Colours::black.withAlpha (0.25f));
    g.drawEllipse (Rectangle<float> (cr * 2, cr * 2).withCentre (c), 1.0f);
    {   // satin highlight
        ColourGradient hl (Colours::white.withAlpha (0.16f), c.x - cr * 0.3f, c.y - cr * 0.45f, Colours::transparentWhite, c.x + cr * 0.2f, c.y + cr * 0.2f, true);
        g.setGradientFill (hl); g.fillEllipse (Rectangle<float> (cr * 2, cr * 2).withCentre (c));
    }
    g.setColour (Colour (0xff2c2f33));
    g.fillEllipse (Rectangle<float> (cr * 0.32f, cr * 0.32f).withCentre (c));
    // pointer (white on the black cap)
    g.setColour (Colour (0xffeef0f1));
    g.drawLine ({ c.getPointOnCircumference (cr * 0.22f, angle), c.getPointOnCircumference (cr * 0.95f, angle) }, 3.0f);
    if (triangle)
    {
        Path t;
        t.addTriangle (c.getPointOnCircumference (r + 11.0f, angle),
                       c.getPointOnCircumference (r + 2.0f, angle - 0.11f),
                       c.getPointOnCircumference (r + 2.0f, angle + 0.11f));
        g.setColour (L::silver);
        g.fillPath (t);
    }
}

void AmpLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const auto area = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    g.setColour (Colour (0xff8e9499));
    g.setFont (narrow (18.0f));
    const bool gateOff = s.getProperties().contains ("isGate") && s.getValue() < 0.05;
    g.drawText (gateOff ? String ("OFF") : String (s.getValue(), 1), area.withHeight (22), Justification::centred);

    const float d = FP::knob[0].getWidth();
    const Point<float> c (area.getCentreX(), area.getBottom() - 12.0f - d * 0.5f);
    g.setColour (L::silver.withAlpha (0.75f));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * (float) i / 10.0f;
        g.drawLine ({ c.getPointOnCircumference (d * 0.5f + 4.0f, a), c.getPointOnCircumference (d * 0.5f + 10.0f, a) }, 1.4f);
    }
    drawSilverKnob (g, c, d, start + pos * (end - start), false);
}

// ============================================================== selector dial
Selector::Selector (RangedAudioParameter& p, int index)
    : dialIndex (index), att (p, [this] (float v) { idx = jlimit (0, jmax (0, options.size() - 1), (int) std::lround (v)); repaint(); })
{
    options = p.getAllValueStrings();
    setBounds (FP::sel[index].expanded (130, 76).toNearestInt());
    att.sendInitialUpdate();
    setMouseCursor (MouseCursor::PointingHandCursor);
}

Point<float> Selector::knobCentre() const { return FP::sel[dialIndex].getCentre() - getPosition().toFloat(); }

Point<float> Selector::dotCentre (int i) const
{
    const float a = degreesToRadians (L::selAngle (i, options.size()));
    return knobCentre() + Point<float> (std::sin (a), -std::cos (a)) * L::dotRadius;
}

Rectangle<float> Selector::labelBounds (int i) const
{
    const float a = degreesToRadians (L::selAngle (i, options.size())), sn = std::sin (a), cs = std::cos (a);
    const auto anchor = dotCentre (i) + Point<float> (sn, -cs) * L::labelGap;
    const auto f = narrow (17.0f).boldened();
    const float w = GlyphArrangement::getStringWidth (f, options[i]) + 2.0f, h = f.getHeight();
    return { anchor.x + w * (-0.5f + 0.5f * sn), anchor.y + h * (-0.5f - 0.5f * cs), w, h };
}

void Selector::paint (Graphics& g)
{
    g.setFont (narrow (17.0f).boldened());
    for (int i = 0; i < options.size(); ++i)
    {
        const bool on = i == idx;
        const auto dot = Rectangle<float> (6, 6).withCentre (dotCentre (i));
        g.setColour (Colours::black.withAlpha (0.6f)); g.fillEllipse (dot.expanded (1));
        if (on)
        {
            g.setColour (Colour (0x99ff2814)); g.fillEllipse (dot.expanded (4));
            g.setColour (Colour (0xffff2a1a));
        }
        else g.setColour (Colour (0xff3b0907));
        g.fillEllipse (dot);
        g.setColour (on ? Colour (0xfff4f5f6) : L::silver.withAlpha (0.5f));
        g.drawText (options[i], labelBounds (i), Justification::centred, false);
    }
    const auto s = FP::sel[dialIndex] - getPosition().toFloat();
    AmpLook::drawSilverKnob (g, s.getCentre(), s.getWidth(), degreesToRadians (L::selAngle (idx, options.size())), false);
}

bool Selector::hitTest (int x, int y)
{
    const Point<float> pt ((float) x, (float) y);
    if (pt.getDistanceFrom (knobCentre()) < FP::sel[dialIndex].getWidth() * 0.5f + 4.0f) return true;
    for (int i = 0; i < options.size(); ++i)
        if (pt.getDistanceFrom (dotCentre (i)) < 9.0f || labelBounds (i).expanded (3).contains (pt)) return true;
    return false;
}

void Selector::choose (int n)
{
    if (n != idx) att.setValueAsCompleteGesture ((float) n);
}

void Selector::mouseDown (const MouseEvent& e)
{
    for (int i = 0; i < options.size(); ++i)
        if (e.position.getDistanceFrom (dotCentre (i)) < 9.0f || labelBounds (i).expanded (3).contains (e.position)) { choose (i); return; }
    choose ((idx + 1) % options.size());
}

void Selector::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w)
{
    if (w.deltaY > 0) choose (jmin (options.size() - 1, idx + 1));
    else if (w.deltaY < 0) choose (jmax (0, idx - 1));
}

// ============================================================== standby toggle
void BatToggle::paintButton (Graphics& g, bool, bool)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const bool up = ! getToggleState();   // lever up = amp engaged
    g.setColour (Colours::black.withAlpha (0.7f)); g.fillEllipse (Rectangle<float> (28, 28).withCentre (c.translated (0, 3)));
    g.setColour (Colour (0xff555555)); g.fillEllipse (Rectangle<float> (26, 26).withCentre (c));
    g.setColour (Colour (0xffc8ccd0)); g.fillEllipse (Rectangle<float> (22, 22).withCentre (c));
    g.setColour (Colour (0xff8a8f93)); g.fillEllipse (Rectangle<float> (18, 18).withCentre (c));
    g.setColour (Colour (0xffe4e6e8)); g.fillEllipse (Rectangle<float> (14, 14).withCentre (c));
    g.setColour (Colour (0xff2a2a2a)); g.fillEllipse (Rectangle<float> (10, 10).withCentre (c));
    const Rectangle<float> bat (c.x - 5.0f, up ? c.y - 28.0f : c.y, 10.0f, 28.0f);
    g.setColour (Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (bat.translated (0, 2), 5);
    ColourGradient chrome = ColourGradient::horizontal (Colour (0xff7a7a7a), bat.getX(), Colour (0xff8a8a8a), bat.getRight());
    chrome.addColour (0.45, Colour (0xfff6f6f6));
    g.setGradientFill (chrome); g.fillRoundedRectangle (bat, 5);
}

// ============================================================== editor
// ============================================================== head card
HeadCard::HeadCard (TriCircuitProcessor& p, TriCircuitEditor& e, int h) : proc (p), ed (e), head (h)
{
    onBtn.setClickingTogglesState (true);
    phaseBtn.setClickingTogglesState (true);
    for (auto* b : { &onBtn, &phaseBtn, &removeBtn })
    {
        b->setColour (TextButton::buttonColourId, Colour (0xff23272b));
        b->setColour (TextButton::buttonOnColourId, L::headColour[h]);
        b->setColour (TextButton::textColourOffId, L::ink);
        b->setColour (TextButton::textColourOnId, Colours::white);
        addAndMakeVisible (*b);
    }
    onBtn.onStateChange = [this] { onBtn.setButtonText (onBtn.getToggleState() ? "On" : "Off"); repaint(); };
    phaseBtn.setTooltip ("Flip phase");
    removeBtn.onClick = [this] { ed.removeHead (head); };
    for (auto* s : { &level, &pan })
    {
        s->setSliderStyle (Slider::LinearHorizontal);
        s->setTextBoxStyle (Slider::TextBoxRight, false, 62, 20);
        s->setColour (Slider::thumbColourId, L::headColour[h]);
        s->setColour (Slider::trackColourId, L::headColour[h].withAlpha (0.7f));
        addAndMakeVisible (*s);
    }
    level.setDoubleClickReturnValue (true, 0.0);
    pan.setDoubleClickReturnValue (true, 0.0);
    onA    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid (h, "on"), onBtn);
    phaseA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid (h, "phase"), phaseBtn);
    levelA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pid (h, "mixlevel"), level);
    panA   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pid (h, "pan"), pan);
    level.setTextValueSuffix (" dB");
    onBtn.setButtonText (onBtn.getToggleState() ? "On" : "Off");
}

void HeadCard::resized()
{
    const int w = getWidth();
    level.setBounds (56, 54, w - 64, 22);
    pan.setBounds (56, 78, w - 64, 22);
    onBtn.setBounds (10, 104, 58, 26);
    phaseBtn.setBounds (74, 104, 40, 26);
    removeBtn.setBounds (w - 86, 104, 76, 26);
    removeBtn.setVisible (proc.numHeads() > 1);
}

void HeadCard::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (Colour (0xff1f2327)); g.fillRoundedRectangle (r, 10);
    g.setColour (selected ? L::headColour[head] : Colour (0xff353b41)); g.drawRoundedRectangle (r, 10, selected ? 2.0f : 1.0f);

    // little red grille with valves showing
    const bool on = onBtn.getToggleState();
    const Rectangle<float> mini (10, 10, 84, 34);
    ColourGradient rg (on ? L::headColour[head] : Colour (0xff3a3d41), mini.getCentreX(), mini.getCentreY() + 4,
                       on ? L::headDark[head] : Colour (0xff141516), mini.getRight(), mini.getBottom(), true);
    g.setGradientFill (rg); g.fillRoundedRectangle (mini, 4);
    g.setColour (Colour (0xff0b0b0c));
    for (float x = mini.getX() + 4; x < mini.getRight() - 2; x += 6)
        for (float y = mini.getY() + 4; y < mini.getBottom() - 2; y += 6)
            g.drawEllipse (x - 2.5f, y - 2.5f, 5.0f, 5.0f, 1.2f);
    g.setColour (Colour (0xff4a4d51)); g.drawRoundedRectangle (mini, 4, 1.5f);

    const int amp = jlimit (0, tc::kNumModels - 1, (int) std::lround (proc.apvts.getRawParameterValue (pid (head, "amp"))->load()));
    const int mod = jlimit (0, 2, (int) std::lround (proc.apvts.getRawParameterValue (pid (head, "mod"))->load()));
    const char* mods[3] = { "Normal", "Hi-Gain", "Hot-Wired" };
    g.setColour (L::ink); g.setFont (narrow (19.0f).boldened());
    g.drawText ("Head " + String (head + 1), 104, 8, 120, 20, Justification::centredLeft);
    g.setColour (L::mute); g.setFont (narrow (16.0f));
    g.drawText (String (tc::models()[(size_t) amp].name) + " - " + mods[mod], 104, 28, getWidth() - 110, 18, Justification::centredLeft);
    if (selected) { g.setColour (L::headColour[head].brighter (0.2f)); g.setFont (narrow (15.0f)); g.drawText ("Editing", getWidth() - 80, 8, 70, 20, Justification::centredRight); }
    g.setColour (L::mute); g.setFont (narrow (16.0f));
    g.drawText ("Level", 10, 54, 44, 22, Justification::centredLeft);
    g.drawText ("Pan", 10, 78, 44, 22, Justification::centredLeft);
}

void HeadCard::mouseDown (const MouseEvent& e)
{
    if (e.y < 50) ed.selectHead (head);
}

// ============================================================== editor
TriCircuitEditor::TriCircuitEditor (TriCircuitProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    plates[0] = ImageCache::getFromMemory (BinaryData::faceplate_0_jpg, BinaryData::faceplate_0_jpgSize);
    plates[1] = ImageCache::getFromMemory (BinaryData::faceplate_1_jpg, BinaryData::faceplate_1_jpgSize);
    plates[2] = ImageCache::getFromMemory (BinaryData::faceplate_2_jpg, BinaryData::faceplate_2_jpgSize);
    plates[3] = ImageCache::getFromMemory (BinaryData::faceplate_3_jpg, BinaryData::faceplate_3_jpgSize);
    glows[0]  = ImageCache::getFromMemory (BinaryData::valveglow_0_jpg, BinaryData::valveglow_0_jpgSize);
    glows[1]  = ImageCache::getFromMemory (BinaryData::valveglow_1_jpg, BinaryData::valveglow_1_jpgSize);
    glows[2]  = ImageCache::getFromMemory (BinaryData::valveglow_2_jpg, BinaryData::valveglow_2_jpgSize);
    glows[3]  = ImageCache::getFromMemory (BinaryData::valveglow_3_jpg, BinaryData::valveglow_3_jpgSize);
    setLookAndFeel (&look);

    const double defs[FP::numKnobs] = { 6.0, 5.0, 5.0, 5.5, 5.0, 5.0, 5.0, 4.4 };
    for (int i = 0; i < FP::numKnobs; ++i)
    {
        auto& s = knobs[(size_t) i];
        s.setSliderStyle (Slider::RotaryVerticalDrag);
        s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
        s.setMouseDragSensitivity (220);
        s.setVelocityModeParameters (1.0, 1, 0.0, true, ModifierKeys::shiftModifier);
        s.setDoubleClickReturnValue (true, defs[i]);
        if (i == 7) s.getProperties().set ("isGate", true);
        addAndMakeVisible (s);
        const auto k = FP::knob[i];
        const float top = FP::value[i].getY() - 2.0f;
        s.setBounds (Rectangle<float> (k.getX() - 14.0f, top, k.getWidth() + 28.0f, k.getBottom() + 12.0f - top).toNearestInt());
    }

    addAndMakeVisible (standby);
    standby.setBounds (FP::stomp.toNearestInt());
    standbyA = std::make_unique<BA> (proc.apvts, "standby", standby);

    input.setSliderStyle (Slider::LinearHorizontal);
    input.setTextBoxStyle (Slider::TextBoxRight, false, 70, 22);
    input.setTextValueSuffix (" dB");
    input.setDoubleClickReturnValue (true, 0.0);
    addAndMakeVisible (input);
    inputA = std::make_unique<SA> (proc.apvts, "input", input);

    addAndMakeVisible (cab);
    cabA  = std::make_unique<BA> (proc.apvts, "cab", cab);

    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Example settings");
    presetBox.onChange = [this] { const int i = presetBox.getSelectedItemIndex(); if (i >= 0) proc.setCurrentProgram (i); };
    addAndMakeVisible (presetBox);

    for (int h = 0; h < kMaxHeads; ++h)
    {
        cards[(size_t) h] = std::make_unique<HeadCard> (proc, *this, h);
        addChildComponent (*cards[(size_t) h]);
    }
    addBtn.setColour (TextButton::buttonColourId, Colour (0xff1a1d20));
    addBtn.setColour (TextButton::textColourOffId, L::ink);
    addBtn.onClick = [this] { proc.addHead(); bindHead (proc.editHead.load()); layoutCards(); };
    addAndMakeVisible (addBtn);

    bindHead (jlimit (0, proc.numHeads() - 1, proc.editHead.load()));

    // resizable, keeping the amp's proportions; the last size is saved with the session
    // read the saved size first: setting the limits resizes the window, which would overwrite it
    const float startScale = jlimit (0.45f, 1.3f, (float) (double) proc.apvts.state.getProperty ("uiScale", 0.74));
    setResizable (true, true);
    setResizeLimits ((int) (L::W * 0.45f), (int) (L::H * 0.45f), (int) (L::W * 1.3f), (int) (L::H * 1.3f));
    getConstrainer()->setFixedAspectRatio ((double) L::W / (double) L::H);
    setSize (roundToInt (L::W * startScale), roundToInt (L::H * startScale));
    startTimerHz (30);

   #if JucePlugin_Build_Standalone
    // The standalone app mutes the input by default (to stop speaker/mic feedback), which leaves an amp silent.
    // Unmute it once on first run; it can be muted again under Options > Audio/MIDI Settings.
    if (proc.wrapperType == AudioProcessor::wrapperType_Standalone)
        if (auto* holder = StandalonePluginHolder::getInstance())
            if (holder->settings != nullptr && ! holder->settings->getBoolValue ("krankedInputUnmuted", false))
            {
                holder->getMuteInputValue().setValue (false);
                holder->settings->setValue ("krankedInputUnmuted", true);
            }
   #endif
}

TriCircuitEditor::~TriCircuitEditor() { stopTimer(); setLookAndFeel (nullptr); }

// Point the faceplate's knobs and selector dials at one head's parameters
void TriCircuitEditor::bindHead (int h)
{
    h = jlimit (0, kMaxHeads - 1, h);
    proc.editHead = h;
    boundHead = h;
    const char* ids[FP::numKnobs] = { "drive", "low", "mid", "high", "presence", "depth", "level", "gatek" };
    for (int i = 0; i < FP::numKnobs; ++i)
    {
        knobA[(size_t) i].reset();
        knobA[(size_t) i] = std::make_unique<SA> (proc.apvts, pid (h, ids[i]), knobs[(size_t) i]);
    }
    for (auto* sel : { &ampSel, &modSel, &micSel }) if (*sel != nullptr) removeChildComponent (sel->get());
    ampSel = std::make_unique<Selector> (*proc.apvts.getParameter (pid (h, "amp")), 0);
    modSel = std::make_unique<Selector> (*proc.apvts.getParameter (pid (h, "mod")), 1);
    micSel = std::make_unique<Selector> (*proc.apvts.getParameter (pid (h, "mic")), 2);
    for (auto* sel : { ampSel.get(), modSel.get(), micSel.get() }) { addAndMakeVisible (*sel); sel->setTransform (AffineTransform::scale (scale)); }
    for (int i = 0; i < kMaxHeads; ++i) { cards[(size_t) i]->selected = (i == h); cards[(size_t) i]->repaint(); }
    for (auto& l : lamp) l = 0.0f;
    repaint();
}

void TriCircuitEditor::selectHead (int h)
{
    if (h < proc.numHeads()) bindHead (h);
}

void TriCircuitEditor::removeHead (int h)
{
    proc.removeHead (h);
    bindHead (proc.editHead.load());
    layoutCards();
}

void TriCircuitEditor::layoutCards()
{
    const int n = proc.numHeads();
    shownHeads = n;
    const float innerW = L::strip.getWidth() - 32.0f;
    const int cardW = (int) ((innerW - (float) L::addW - (float) (kMaxHeads * L::gapX)) / (float) kMaxHeads);
    int x = (int) L::strip.getX() + 16;
    for (int i = 0; i < kMaxHeads; ++i)
    {
        auto& c = *cards[(size_t) i];
        c.setVisible (i < n);
        c.setBounds (x + i * (cardW + L::gapX), L::cardsY, cardW, L::cardH);
        c.setTransform (AffineTransform::scale (scale));
        c.resized();
    }
    addBtn.setVisible (n < kMaxHeads);
    addBtn.setBounds (x + n * (cardW + L::gapX), L::cardsY, L::addW, L::cardH);
    addBtn.setTransform (AffineTransform::scale (scale));
}

void TriCircuitEditor::resized()
{
    // every child is laid out in native (unscaled) coordinates, then scaled as a whole
    const int y0 = FP::plateH;
    presetBox.setBounds (54, y0 + 44, 270, 30);
    input.setBounds (360, y0 + 44, 290, 28);
    cab.setBounds (690, y0 + 44, 140, 30);
    scale = (float) getWidth() / (float) L::W;
    layoutCards();
    for (auto* c : getChildren()) c->setTransform (AffineTransform::scale (scale));
    proc.apvts.state.setProperty ("uiScale", scale, nullptr);
}

void TriCircuitEditor::repaintNative (Rectangle<float> r)
{
    repaint ((r * scale).getSmallestIntegerContainer().expanded (2));
}

void TriCircuitEditor::paint (Graphics& g)
{
    g.fillAll (Colour (0xff111315));
    g.addTransform (AffineTransform::scale (scale));
    const int eh = jlimit (0, kMaxHeads - 1, proc.editHead.load());
    // the amp glows in the colour of the head being edited
    g.drawImage (plates[(size_t) eh], Rectangle<float> (0, 0, (float) FP::plateW, (float) FP::plateH));

    // valve glow: blend in the "hot" render of the grille. It follows the output level,
    // with a slow heater flicker and the odd neon stutter so the valves look alive.
    const float hot = jlimit (0.0f, 1.0f, 0.18f + 0.82f * (glow - 0.35f) / 0.65f + flicker);
    if (hot > 0.01f)
    {
        g.setOpacity (hot);
        g.drawImage (glows[(size_t) eh], FP::grille);
        g.setOpacity (1.0f);
    }

    const int amp = jlimit (0, tc::kNumModels - 1, (int) std::lround (proc.apvts.getRawParameterValue (pid (eh, "amp"))->load()));

    // pilot jewel
    const bool on = ! standby.getToggleState();
    const auto jr = FP::led;
    g.setColour (Colour (0xff444444)); g.fillEllipse (jr.expanded (6));
    g.setColour (Colour (0xffb8bcc0)); g.fillEllipse (jr.expanded (4));
    if (on)
    {
        ColourGradient halo (Colour (0x88ff2814), jr.getCentreX(), jr.getCentreY(), Colour (0x00ff2814), jr.getCentreX() + 34, jr.getCentreY(), true);
        g.setGradientFill (halo); g.fillEllipse (jr.expanded (30));
    }
    ColourGradient jg (on ? Colour (0xffffd2c4) : Colour (0xff6a1a14), jr.getX() + 11, jr.getY() + 10,
                       on ? Colour (0xffa8130a) : Colour (0xff2a0705), jr.getRight(), jr.getBottom(), true);
    if (on) jg.addColour (0.4, Colour (0xffff2a1a));
    g.setGradientFill (jg); g.fillEllipse (jr);
    g.setColour (Colours::white.withAlpha (on ? 0.15f : 0.07f));
    for (int i = 0; i < 6; ++i)
    {
        Path facet; const auto c = jr.getCentre(); const float a = MathConstants<float>::twoPi * (float) i / 6.0f;
        facet.startNewSubPath (c); facet.lineTo (c.getPointOnCircumference (14, a)); facet.lineTo (c.getPointOnCircumference (14, a + 0.5f)); facet.closeSubPath();
        g.fillPath (facet);
    }

    // which head the faceplate is editing
    if (proc.numHeads() > 1)
    {
        const Rectangle<float> tag (FP::grille.getX() + 14, FP::grille.getBottom() - 34, 170, 24);
        g.setColour (Colours::black.withAlpha (0.7f)); g.fillRoundedRectangle (tag, 5);
        g.setColour (L::headColour[eh]); g.drawRoundedRectangle (tag, 5, 1.2f);
        g.setColour (L::ink); g.setFont (narrow (16.0f).boldened());
        g.drawText ("EDITING HEAD " + String (eh + 1), tag, Justification::centred);
    }

    // bottom strip
    g.setColour (Colour (0xff1a1d20)); g.fillRoundedRectangle (L::strip, 12);
    g.setColour (Colour (0xff2c3136)); g.drawRoundedRectangle (L::strip.reduced (0.5f), 12, 1);
    g.setColour (L::ink); g.setFont (narrow (19.0f).boldened());
    g.drawText ("Example settings", 54, FP::plateH + 18, 260, 20, Justification::centredLeft);
    g.drawText ("Input trim", 360, FP::plateH + 18, 260, 20, Justification::centredLeft);
    g.drawText ("Rig", 54, L::cardsY - 26, 200, 20, Justification::centredLeft);
    g.setColour (L::mute); g.setFont (narrow (16.0f));
    const int n = proc.numHeads();
    g.drawText (n > 1 ? String (n) + " heads in parallel. Click a head to edit it on the amp." : "One head. Add another to blend amps in parallel.",
                90, L::cardsY - 26, 600, 20, Justification::centredLeft);

    // stage lamps for the head being edited
    const int modIdx = jlimit (0, 2, (int) std::lround (proc.apvts.getRawParameterValue (pid (eh, "mod"))->load()));
    const auto& M = tc::models()[(size_t) amp];
    auto la = L::lamps.toFloat();
    const char* topo[tc::kNumModels] = { "12AX7 stages + cathode follower", "12AX7 + cold clipper + cathode follower", "J201 JFET stages + active EQ",
                                         "12AX7 + Top Boost stack, class A EL84s", "12AX7 stages + mid-heavy stack, EL34s", "five 12AX7 stages + cold clipper",
                                         "12AX7 + Fender stack, 6L6s with feedback" };
    g.setColour (L::ink); g.setFont (narrow (19.0f).boldened());
    g.drawText ("Head " + String (eh + 1) + ": " + String (M.name) + " - " + topo[amp], la.removeFromTop (22), Justification::centredLeft);
    int li = 0, col = 0;
    const float cw = la.getWidth() / 4.0f;
    for (int i = 0; i < M.nSt; ++i)
    {
        const auto& d = M.st[(size_t) i];
        if (d.kind == tc::K::Drive) continue;
        const bool active = tc::stageActive (d, modIdx);
        const Rectangle<float> cell (la.getX() + cw * (float) (col % 4), la.getY() + 4 + 30.0f * (float) (col / 4), cw, 26);
        ++col;
        const float v = active ? jmin (1.0f, lamp[(size_t) li++] / 1.1f) : 0.0f;
        const auto c = Point<float> (cell.getX() + 9, cell.getCentreY());
        if (v > 0.15f)
        {
            ColourGradient halo (Colour (0xffe9b44a).withAlpha (v * 0.7f), c.x, c.y, Colour (0x00e9b44a), c.x + 8 + 12 * v, c.y, true);
            g.setGradientFill (halo); g.fillEllipse (Rectangle<float> (16 + 24 * v, 16 + 24 * v).withCentre (c));
        }
        g.setColour (Colour::fromFloatRGBA ((58 + 197 * v) / 255.0f, (40 + 150 * v) / 255.0f, (20 + 60 * v) / 255.0f, active ? 1.0f : 0.35f));
        g.fillEllipse (Rectangle<float> (14, 14).withCentre (c));
        g.setColour (L::ink.withAlpha (active ? 0.9f : 0.35f));
        g.setFont (narrow (16.5f));
        g.drawText (d.name, cell.withTrimmedLeft (22), Justification::centredLeft);
    }
}

void TriCircuitEditor::timerCallback()
{
    for (size_t i = 0; i < lamp.size(); ++i)
        lamp[i] = jmax (proc.stagePeak[i].exchange (0.0f), lamp[i] * 0.8f);
    const float rms = proc.outLevel.exchange (0.0f);
    const float f = jlimit (0.0f, 1.0f, (20.0f * std::log10 (rms + 1e-9f) + 48.0f) / 48.0f);
    const float tgt = standby.getToggleState() ? 0.3f : 0.35f + 0.65f * f;
    glow += (tgt - glow) * 0.25f;

    phase += 1.0f / 30.0f;
    const bool engaged = ! standby.getToggleState();
    float fl = 0.05f * std::sin (phase * 6.3f) + 0.035f * std::sin (phase * 11.7f + 1.3f) + 0.02f * (rng.nextFloat() - 0.5f);
    if (engaged && rng.nextInt (240) == 0) stutter = 4;             // occasional neon stutter
    if (stutter > 0) { fl -= (stutter % 2 == 0) ? 0.16f : 0.0f; --stutter; }
    fl += 0.11f * std::sin (phase * 1.14f);                         // slow breathing of the red backlight
    flicker = engaged ? fl : -0.18f;
    repaintNative (FP::grille);
    repaintNative (FP::led.expanded (36));
    repaintNative (L::lamps.toFloat());

    // follow changes made by the host (automation, loading a project, undo)
    const int n = proc.numHeads();
    if (n != shownHeads) layoutCards();
    const int eh = jlimit (0, n - 1, proc.editHead.load());
    if (eh != boundHead) bindHead (eh);
    if (++tick % 8 == 0) for (auto& c : cards) if (c->isVisible()) c->repaint();

    if (presetBox.getSelectedItemIndex() != proc.getCurrentProgram() && presetBox.getSelectedItemIndex() >= 0)
        presetBox.setSelectedItemIndex (proc.getCurrentProgram(), dontSendNotification);
}
