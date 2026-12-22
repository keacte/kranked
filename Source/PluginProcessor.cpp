#include "PluginProcessor.h"
#include "PluginEditor.h"

const char* const TriCircuitProcessor::headParamNames[] = { "drive", "low", "mid", "high", "presence", "depth", "level",
                                                             "amp", "mod", "mic", "on", "mixlevel", "pan", "phase", "gatek" };
const int TriCircuitProcessor::numHeadParams = 15;

TriCircuitProcessor::TriCircuitProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TriCircuitGT", createLayout())
{
    for (int h = 0; h < kMaxHeads; ++h)
    {
        auto& p = hp[(size_t) h];
        auto get = [&] (const char* n) { return apvts.getRawParameterValue (pid (h, n)); };
        p.drive = get ("drive"); p.low = get ("low"); p.mid = get ("mid"); p.high = get ("high");
        p.pres = get ("presence"); p.depth = get ("depth"); p.level = get ("level");
        p.amp = get ("amp"); p.mod = get ("mod"); p.mic = get ("mic");
        p.on = get ("on"); p.mixDb = get ("mixlevel"); p.pan = get ("pan"); p.phase = get ("phase");
        p.gate = get ("gatek");
    }
    pInput  = apvts.getRawParameterValue ("input");
    pCab    = apvts.getRawParameterValue ("cab");
    pBypass = apvts.getRawParameterValue ("standby");
    pHeads  = apvts.getRawParameterValue ("heads");
    for (auto& s : stagePeak) s.store (0.0f);
}

juce::AudioProcessorValueTreeState::ParameterLayout TriCircuitProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    const StringArray amps { "Marshall", "Mesa", "Randall", "Vox", "Orange", "Peavey", "Fender" };
    const StringArray mods { "Normal", "Hi-Gain", "Hot-Wired" };
    const StringArray mics { "Classic", "Center", "Off-axis" };

    for (int h = 0; h < kMaxHeads; ++h)
    {
        const String pre = h == 0 ? String() : "Head " + String (h + 1) + " ";
        auto knob = [&] (const char* id, const char* name, float def)
        {
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (h, id), 1 }, pre + name,
                                                          NormalisableRange<float> (0.0f, 10.0f, 0.01f), def));
        };
        knob ("drive", "Drive", 6.0f);   knob ("low", "Low", 5.0f);        knob ("mid", "Mid", 5.0f);
        knob ("high", "High", 5.5f);     knob ("presence", "Presence", 5.0f); knob ("depth", "Depth", 5.0f);
        knob ("level", "Level", 5.0f);
        // GATE knob: each head has its own noise gate. 0 = off, then the threshold rises from -80 dB to -30 dB.
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (h, "gatek"), 1 }, pre + "Gate",
                                                      NormalisableRange<float> (0.0f, 10.0f, 0.01f), 4.4f,
                                                      AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
                                                      {
                                                          return v < 0.05f ? String ("Off") : String (v, 1) + " (" + String (roundToInt (-80.0f + 5.0f * v)) + " dB)";
                                                      })));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid (h, "amp"), 1 }, pre + "Amp", amps, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid (h, "mod"), 1 }, pre + "Mod", mods, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid (h, "mic"), 1 }, pre + "Mic", mics, 0));
        // rig mixer
        const String hn = "Head " + String (h + 1) + " ";
        l.add (std::make_unique<AudioParameterBool> (ParameterID { pid (h, "on"), 1 }, hn + "On", true));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (h, "mixlevel"), 1 }, hn + "Mix Level",
                                                      NormalisableRange<float> (-30.0f, 10.0f, 0.1f), 0.0f,
                                                      AudioParameterFloatAttributes().withLabel ("dB")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (h, "pan"), 1 }, hn + "Pan",
                                                      NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f,
                                                      AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
                                                      {
                                                          if (std::abs (v) < 0.03f) return String ("C");
                                                          return String (v < 0 ? "L" : "R") + String (roundToInt (std::abs (v) * 100.0f));
                                                      })));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { pid (h, "phase"), 1 }, hn + "Phase Flip", false));
    }
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "heads", 1 }, "Heads", 1, kMaxHeads, 1));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "input", 1 }, "Input trim", NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
                                                  AudioParameterFloatAttributes().withLabel ("dB")));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "cab", 1 }, "Cab sim", true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "standby", 1 }, "Standby (bypass)", false));
    return l;
}

const std::array<TriCircuitProcessor::Preset, 13>& TriCircuitProcessor::presets()
{
    //                                   amp mod mic  drive low  mid  high pres depth level input gate
    static const std::array<Preset, 13> p {{
        { "Plexi crunch",        0, 0, 0, 5.5f, 4.5f, 5.0f, 6.5f, 5.0f, 5.0f, 5.5f, 0.0f, false },
        { "Edge of breakup",     0, 0, 2, 3.0f, 5.0f, 5.0f, 5.0f, 5.0f, 5.0f, 6.2f, 0.0f, false },
        { "80s hair metal lead", 0, 1, 1, 7.5f, 5.0f, 6.5f, 6.5f, 6.0f, 5.0f, 5.0f, 0.0f, true  },
        { "Hot-rodded Brit",     0, 2, 0, 6.5f, 5.5f, 5.0f, 6.0f, 5.0f, 5.0f, 5.0f, 0.0f, true  },
        { "Modern chug",         1, 1, 0, 7.0f, 6.0f, 5.0f, 5.5f, 5.0f, 5.0f, 5.0f, 0.0f, true  },
        { "Wall of doom",        1, 2, 2, 8.5f, 7.0f, 5.0f, 4.0f, 4.0f, 7.0f, 4.8f, 0.0f, true  },
        { "Thrash scoop",        2, 2, 1, 8.0f, 7.0f, 3.5f, 7.0f, 5.0f, 6.5f, 5.0f, 0.0f, true  },
        { "Tight modern metal",  2, 1, 1, 6.5f, 4.5f, 5.0f, 6.5f, 5.0f, 5.0f, 5.0f, 3.0f, true  },
        { "Vox chime",           3, 0, 1, 4.5f, 4.5f, 5.0f, 6.0f, 5.0f, 5.0f, 5.8f, 0.0f, false },
        { "Orange stoner fuzz",  4, 1, 0, 7.0f, 6.5f, 6.5f, 4.5f, 5.0f, 6.0f, 5.0f, 0.0f, true  },
        { "Fender clean sparkle",6, 0, 1, 3.0f, 5.5f, 4.0f, 6.2f, 5.0f, 5.0f, 6.2f, 0.0f, false },
        { "Blackface edge",      6, 1, 0, 6.5f, 5.0f, 5.0f, 5.5f, 5.0f, 5.0f, 5.2f, 0.0f, false },
        { "Peavey metal rhythm", 5, 1, 0, 6.0f, 5.5f, 4.5f, 6.0f, 6.0f, 6.0f, 4.8f, 0.0f, true  } }};
    return p;
}

const juce::String TriCircuitProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, (int) presets().size()) ? juce::String (presets()[(size_t) index].name) : juce::String();
}

void TriCircuitProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets().size())) return;
    currentProgram = index;
    const auto& p = presets()[(size_t) index];
    const int h = juce::jlimit (0, kMaxHeads - 1, editHead.load());
    auto set = [this] (const juce::String& id, float v)
    {
        if (auto* prm = apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    set (pid (h, "amp"), (float) p.amp); set (pid (h, "mod"), (float) p.mod); set (pid (h, "mic"), (float) p.mic);
    set (pid (h, "drive"), p.drive); set (pid (h, "low"), p.low); set (pid (h, "mid"), p.mid); set (pid (h, "high"), p.high);
    set (pid (h, "presence"), p.presence); set (pid (h, "depth"), p.depth); set (pid (h, "level"), p.level);
    set ("input", p.input); set (pid (h, "gatek"), p.gate ? 4.4f : 0.0f);
}

// ---------------------------------------------------------------- rig helpers
int TriCircuitProcessor::numHeads() const { return juce::jlimit (1, kMaxHeads, (int) std::lround (pHeads->load())); }

void TriCircuitProcessor::setNumHeads (int n)
{
    if (auto* prm = apvts.getParameter ("heads")) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) juce::jlimit (1, kMaxHeads, n)));
}

void TriCircuitProcessor::copyHead (int from, int to)
{
    for (int i = 0; i < numHeadParams; ++i)
    {
        auto* src = apvts.getParameter (pid (from, headParamNames[i]));
        auto* dst = apvts.getParameter (pid (to, headParamNames[i]));
        if (src != nullptr && dst != nullptr) dst->setValueNotifyingHost (src->getValue());
    }
}

void TriCircuitProcessor::addHead()
{
    const int n = numHeads();
    if (n >= kMaxHeads) return;
    copyHead (juce::jlimit (0, n - 1, editHead.load()), n);
    auto setDefault = [this, n] (const char* name, float v)
    {
        if (auto* prm = apvts.getParameter (pid (n, name))) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    setDefault ("on", 1.0f); setDefault ("mixlevel", 0.0f); setDefault ("pan", 0.0f); setDefault ("phase", 0.0f);
    setNumHeads (n + 1);
    editHead = n;
}

void TriCircuitProcessor::removeHead (int head)
{
    const int n = numHeads();
    if (n <= 1 || ! juce::isPositiveAndBelow (head, n)) return;
    for (int j = head; j < n - 1; ++j) copyHead (j + 1, j);
    setNumHeads (n - 1);
    const int e = editHead.load();
    editHead = juce::jlimit (0, n - 2, e > head ? e - 1 : e);
}

juce::AudioProcessorParameter* TriCircuitProcessor::getBypassParameter() const
{
    return apvts.getParameter ("standby");
}

tc::Params TriCircuitProcessor::readHead (int h) const
{
    const auto& p = hp[(size_t) h];
    tc::Params r;
    r.drive    = p.drive->load() / 10.0;
    r.low      = p.low->load()   / 10.0;
    r.mid      = p.mid->load()   / 10.0;
    r.high     = p.high->load()  / 10.0;
    r.presence = p.pres->load()  / 10.0;
    r.depth    = p.depth->load() / 10.0;
    r.level    = p.level->load() / 10.0;
    r.model    = juce::jlimit (0, tc::kNumModels - 1, (int) std::lround (p.amp->load()));
    r.mod      = juce::jlimit (0, 2, (int) std::lround (p.mod->load()));
    r.mic      = juce::jlimit (0, 2, (int) std::lround (p.mic->load()));
    r.inputDb  = pInput->load();
    r.gate      = p.gate->load() >= 0.05f;
    r.gateThrDb = -80.0 + 5.0 * p.gate->load();
    r.cab      = pCab->load() > 0.5f;
    r.bypass   = false;   // standby is handled for the whole rig in processBlock
    return r;
}

void TriCircuitProcessor::prepareToPlay (double sampleRate, int)
{
    for (int h = 0; h < kMaxHeads; ++h)
    {
        current[(size_t) h] = readHead (h);
        engines[(size_t) h].setParams (current[(size_t) h]);
        engines[(size_t) h].prepare (sampleRate);
        primed[(size_t) h] = true;
        gL[(size_t) h] = gR[(size_t) h] = 0.0f;
    }
    smooth = (float) (1.0 - std::exp (-1.0 / (0.02 * sampleRate)));
}

bool TriCircuitProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in  != juce::AudioChannelSet::mono() && in  != juce::AudioChannelSet::stereo()) return false;
    return true;
}

static bool paramsDiffer (const tc::Params& a, const tc::Params& b)
{
    using juce::exactlyEqual;
    return a.model != b.model || a.mod != b.mod || a.mic != b.mic || a.gate != b.gate || a.bypass != b.bypass || a.cab != b.cab
        || ! exactlyEqual (a.drive, b.drive) || ! exactlyEqual (a.low, b.low) || ! exactlyEqual (a.high, b.high)
        || ! exactlyEqual (a.level, b.level) || ! exactlyEqual (a.inputDb, b.inputDb)
        || ! exactlyEqual (a.mid, b.mid) || ! exactlyEqual (a.presence, b.presence) || ! exactlyEqual (a.depth, b.depth) || ! exactlyEqual (a.gateThrDb, b.gateThrDb);
}

void TriCircuitProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    const int nh = numHeads();
    const bool standby = pBypass->load() > 0.5f;

    // per-head settings and mix targets (equal-power pan, level balanced by the number of heads playing)
    std::array<float, kMaxHeads> tL {}, tR {};
    int playing = 0;
    for (int h = 0; h < nh; ++h) if (hp[(size_t) h].on->load() > 0.5f) ++playing;
    const float comp = 1.0f / std::sqrt ((float) juce::jmax (1, playing));
    for (int h = 0; h < kMaxHeads; ++h)
    {
        if (h < nh)
        {
            const auto np = readHead (h);
            if (paramsDiffer (np, current[(size_t) h])) { current[(size_t) h] = np; engines[(size_t) h].setParams (np); }
            const auto& p = hp[(size_t) h];
            if (p.on->load() > 0.5f)
            {
                const float g = juce::Decibels::decibelsToGain (p.mixDb->load()) * (p.phase->load() > 0.5f ? -1.0f : 1.0f) * comp;
                const float a = (p.pan->load() + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
                tL[(size_t) h] = g * std::cos (a) * juce::MathConstants<float>::sqrt2;
                tR[(size_t) h] = g * std::sin (a) * juce::MathConstants<float>::sqrt2;
            }
        }
    }

    auto* outL = buffer.getWritePointer (0);
    auto* outR = numOut > 1 ? buffer.getWritePointer (1) : nullptr;
    double sumSq = 0.0;
    for (int i = 0; i < n; ++i)
    {
        float x = 0.0f;
        for (int c = 0; c < numIn; ++c) x += buffer.getReadPointer (c)[i];
        if (numIn > 1) x /= (float) numIn;

        float l = 0.0f, r = 0.0f;
        if (standby) { l = r = x; }
        else
        {
            for (int h = 0; h < kMaxHeads; ++h)
            {
                auto& cl = gL[(size_t) h]; auto& cr = gR[(size_t) h];
                cl += (tL[(size_t) h] - cl) * smooth;
                cr += (tR[(size_t) h] - cr) * smooth;
                if (h >= nh && std::abs (cl) < 1.0e-5f && std::abs (cr) < 1.0e-5f) continue;
                if (juce::exactlyEqual (tL[(size_t) h], 0.0f) && juce::exactlyEqual (tR[(size_t) h], 0.0f) && std::abs (cl) < 1.0e-5f && std::abs (cr) < 1.0e-5f) continue;
                const float y = engines[(size_t) h].process (x);
                l += y * cl; r += y * cr;
            }
        }
        if (outR != nullptr) { outL[i] = l; outR[i] = r; }
        else outL[i] = 0.5f * (l + r);
        sumSq += 0.5 * ((double) l * l + (double) r * r);
    }
    for (int c = 2; c < numOut; ++c) buffer.clear (c, 0, n);

    // stage lamps follow the head shown in the editor
    float pk[tc::kMaxStages] {};
    const int view = juce::jlimit (0, nh - 1, editHead.load());
    const int ns = engines[(size_t) view].takePeaks (pk);
    for (int h = 0; h < kMaxHeads; ++h) if (h != view) { float dump[tc::kMaxStages]; engines[(size_t) h].takePeaks (dump); }
    for (int i = 0; i < tc::kMaxStages; ++i)
    {
        const float v = i < ns ? pk[i] : 0.0f;
        if (v > stagePeak[(size_t) i].load()) stagePeak[(size_t) i].store (v);
    }
    const float rms = n > 0 ? (float) std::sqrt (sumSq / n) : 0.0f;
    if (rms > outLevel.load()) outLevel.store (rms);
}

void TriCircuitProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    apvts.state.setProperty ("editHead", editHead.load(), nullptr);
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void TriCircuitProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            editHead = juce::jlimit (0, kMaxHeads - 1, (int) apvts.state.getProperty ("editHead", 0));
        }
}

juce::AudioProcessorEditor* TriCircuitProcessor::createEditor() { return new TriCircuitEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TriCircuitProcessor(); }
