#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "AmpEngine.h"

constexpr int kMaxHeads = 4;

// Parameter IDs: head 1 keeps the plain names ("drive", "amp"...), heads 2-4 are prefixed ("h2_drive").
inline juce::String pid (int head, const char* name)
{
    return head == 0 ? juce::String (name) : "h" + juce::String (head + 1) + "_" + name;
}

class TriCircuitProcessor : public juce::AudioProcessor
{
public:
    TriCircuitProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Tri-Circuit GT"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // Example settings, exposed to the host as factory presets. They load into the head being edited.
    struct Preset { const char* name; int amp, mod, mic; float drive, low, mid, high, presence, depth, level, input; bool gate; };
    static const std::array<Preset, 13>& presets();
    int getNumPrograms() override { return (int) presets().size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    // Rig helpers used by the editor
    int numHeads() const;
    void setNumHeads (int n);
    void copyHead (int from, int to);     // copies every per-head setting
    void addHead();                       // new head starts as a copy of the edited head
    void removeHead (int head);

    juce::AudioProcessorValueTreeState apvts;

    // Which head the editor is showing: its stage lamps are metered, and presets load into it.
    std::atomic<int> editHead { 0 };

    std::array<std::atomic<float>, tc::kMaxStages> stagePeak {};
    std::atomic<float> outLevel { 0.0f };

    static const char* const headParamNames[];
    static const int numHeadParams;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct HeadPtrs
    {
        std::atomic<float>* drive = nullptr; std::atomic<float>* low = nullptr; std::atomic<float>* mid = nullptr;
        std::atomic<float>* high = nullptr; std::atomic<float>* pres = nullptr; std::atomic<float>* depth = nullptr;
        std::atomic<float>* level = nullptr; std::atomic<float>* amp = nullptr; std::atomic<float>* mod = nullptr;
        std::atomic<float>* mic = nullptr; std::atomic<float>* on = nullptr; std::atomic<float>* mixDb = nullptr;
        std::atomic<float>* pan = nullptr; std::atomic<float>* phase = nullptr;
        std::atomic<float>* gate = nullptr;   // GATE knob
    };
    tc::Params readHead (int h) const;

    int currentProgram = 0;
    std::array<tc::Engine, kMaxHeads> engines;
    std::array<tc::Params, kMaxHeads> current;
    std::array<bool, kMaxHeads> primed {};
    std::array<float, kMaxHeads> gL {}, gR {};
    float smooth = 0.001f;

    std::array<HeadPtrs, kMaxHeads> hp;
    std::atomic<float>* pInput = nullptr; std::atomic<float>* pCab = nullptr;
    std::atomic<float>* pBypass = nullptr; std::atomic<float>* pHeads = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TriCircuitProcessor)
};
