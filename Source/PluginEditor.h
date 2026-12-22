#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

// Spun-aluminium knobs, silver ticks
class AmpLook : public juce::LookAndFeel_V4
{
public:
    AmpLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    static void drawSilverKnob (juce::Graphics&, juce::Point<float> centre, float diameter, float angle, bool triangle);
};

// 3-way rotary selector (AMP / MOD / MIC) with labelled positions and red indicator dots
class Selector : public juce::Component
{
public:
    Selector (juce::RangedAudioParameter&, int index);   // index 0..2 = which dial on the faceplate
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    bool hitTest (int x, int y) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    juce::StringArray options;
private:
    void choose (int);
    juce::Point<float> knobCentre() const;
    juce::Point<float> dotCentre (int) const;
    juce::Rectangle<float> labelBounds (int) const;
    int dialIndex, idx = 0;
    juce::ParameterAttachment att;
};

// Chrome bat toggle; toggled = standby (bypassed)
class BatToggle : public juce::Button
{
public:
    BatToggle() : juce::Button ("Standby") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool, bool) override;
};

class TriCircuitEditor;

// One head's card in the rig strip: select-to-edit, on/off, phase flip, level, pan, remove
class HeadCard : public juce::Component
{
public:
    HeadCard (TriCircuitProcessor&, TriCircuitEditor&, int head);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    bool selected = false;
private:
    TriCircuitProcessor& proc;
    TriCircuitEditor& ed;
    int head;
    juce::TextButton onBtn, phaseBtn { juce::String::fromUTF8 ("\xc3\x98") }, removeBtn { "Remove" };
    juce::Slider level, pan;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onA, phaseA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelA, panA;
};

class TriCircuitEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TriCircuitEditor (TriCircuitProcessor&);
    ~TriCircuitEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void selectHead (int);
    void removeHead (int);

private:
    void timerCallback() override;
    void repaintNative (juce::Rectangle<float>);
    void bindHead (int);
    void layoutCards();
    float scale = 1.0f;

    TriCircuitProcessor& proc;
    AmpLook look;
    std::array<juce::Image, kMaxHeads> plates, glows;   // one colour set per head

    std::array<juce::Slider, 8> knobs;
    juce::Slider input;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::array<std::unique_ptr<SA>, 8> knobA;
    std::unique_ptr<SA> inputA;
    std::unique_ptr<Selector> ampSel, modSel, micSel;
    BatToggle standby;
    juce::ToggleButton cab { "Cab sim" };
    std::unique_ptr<BA> standbyA, cabA;
    juce::ComboBox presetBox;
    std::array<std::unique_ptr<HeadCard>, kMaxHeads> cards;
    juce::TextButton addBtn { "+  Add head" };
    int boundHead = -1, shownHeads = -1, tick = 0;

    std::array<float, tc::kMaxStages> lamp {};
    float glow = 0.35f, flicker = 0.0f, phase = 0.0f;
    int stutter = 0;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TriCircuitEditor)
};
