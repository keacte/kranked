# Tri-Circuit GT (KRANKED head) — VST3 for REAPER on Windows

A guitar amp simulator plugin with seven preamp circuits. It started from the Tech 21 SansAmp GT2's layout and now has full amp-head controls: Drive, Low, Mid, High, Presence, Depth and Level, plus a 7-way Amp selector and Mod and Mic selectors.

| Amp | Circuit | Sound |
|---|---|---|
| **Marshall** | Three 12AX7 stages (four on Hot-Wired) driving a cathode follower into a passive FMV tone stack | Mid-forward crunch, touch-sensitive, bright bite |
| **Mesa** | Four or five 12AX7 stages, including a cold-biased clipper (39 kΩ cathode) for asymmetric clipping | Thick, saturated, heavy low end, compressed sustain |
| **Randall** | J201-style JFET stages into an active EQ with a mid scoop and a solid-state power amp | Tight, percussive, scooped, no sag |
| **Vox** | Two 12AX7 stages (three on Hot-Wired) into a cathode follower and a bright Top Boost-style tone stack, class A EL84s with no feedback | Chimey, glassy, compressed class A breakup |
| **Orange** | Three 12AX7 stages (four on Hot-Wired) into a cathode follower and a mid-heavy tone stack, EL34s | Thick, fuzzy, mid-heavy grind with a dark top |
| **Peavey** | Five cascaded 12AX7 stages (six on Hot-Wired) including a cold-biased stage, post-gain EQ, 6L6s | Tight, aggressive, saturated high gain |
| **Fender** | Two 12AX7 stages (three on Hot-Wired), bright-capped volume, Fender tone stack, 6L6s with negative feedback | Clean, sparkly, scooped, big headroom |

All nonlinear stages run at 4× oversampling. A browser version of the same amp is in `web/index.html`: open it in Chrome, Edge or Firefox and click to start the audio. You also get a **standalone app** (`Tri-Circuit GT.exe`) for playing through your audio interface without a DAW.

## Easiest: download a ready-built copy

GitHub builds the plugin automatically every time the project changes. Open the repository's **Releases** page (right-hand side of the main page), download **Kranked-Windows.zip** from the **latest** release, extract it and follow `INSTALL.txt` inside. You don't need Visual Studio or Git.

The steps below are only for building it yourself.

---

## 1. Install the tools (once)

1. **Visual Studio Community** (free): https://visualstudio.microsoft.com/vs/community/
   In the installer, tick the **"Desktop development with C++"** workload. CMake comes with it.
2. **Git for Windows**: https://git-scm.com/download/win (the default options are fine).

## 2. Build the plugin

1. Unzip this folder somewhere simple, for example `C:\Code\TriCircuitGT`. Avoid OneDrive folders.
2. From the Start menu, open **"x64 Native Tools Command Prompt for VS"**.
3. Go to the folder and run the build:
   ```
   cd C:\Code\TriCircuitGT
   build.bat
   ```
   The first run downloads the JUCE framework and compiles everything, which takes 5–15 minutes. Later builds are much faster.

When it finishes, the plugin is in `C:\Users\<you>\VST3\Tri-Circuit GT.vst3`.

## 3. Load it in REAPER

1. **Options → Preferences → Plug-ins → VST**.
2. Next to **VST plug-in paths**, click **Add** and choose `C:\Users\<you>\VST3`.
3. Click **Re-scan** (or **Clear cache/re-scan**), then **OK**.
4. On your guitar track:
   - Set the track input to the audio-interface input your guitar is plugged into (mono).
   - Arm the track for recording and switch **record monitoring** on (the speaker icon).
   - Click the track's **FX** button and add **"VST3: Tri-Circuit GT (Tri-Circuit)"**.
5. For low latency, use your interface's **ASIO** driver with a 64–256 sample buffer: **Options → Preferences → Audio → Device**.

To put the plugin in REAPER's default folder instead, copy `Tri-Circuit GT.vst3` to `C:\Program Files\Common Files\VST3` (this needs admin rights).

## 3b. Or play it standalone (no DAW)

1. Run `build\TriCircuitGT_artefacts\Release\Standalone\Tri-Circuit GT.exe` (build.bat prints the full path). You can copy the .exe anywhere; it needs no other files.
2. Click **Options → Audio/MIDI Settings**:
   - **Audio device type:** **Windows Audio (Low Latency Mode)** gives the lowest latency. Plain **Windows Audio** works with any interface.
   - Pick your interface for **Output** and **Input**, and tick the input your guitar is plugged into.
   - **Audio buffer size:** start at 128 or 256 samples, and lower it if your computer copes.
3. The input is switched on the first time the app runs, so you'll hear the amp straight away. If you're playing through speakers with a microphone input selected, you can mute it again here to stop feedback.
4. The app remembers your audio settings, rig and window size the next time you open it.

The standalone app doesn't use ASIO drivers, because those need Steinberg's separate ASIO SDK. In REAPER the plugin uses REAPER's own ASIO driver, so this doesn't affect the VST3.

## 4. Using it

- **Knobs:** drag up and down, or use the mouse wheel. Hold **Shift** for fine control, and double-click to reset.
  - **Drive** is the gain pot between the preamp stages.
  - **Low, Mid and High** turn the bass, middle and treble pots inside each amp's own tone stack, or the bands of the Randall's active EQ. Mid at 5 gives each amp its stock voicing.
  - **Presence** lifts or cuts the upper treble, and **Depth** adds or removes low-end thump, both in the power section.
  - **Level** sets the output.
  - **Gate** is the noise gate for the head you're editing. Turn it fully down for OFF; turning it up raises the threshold from -80 dB to -30 dB, so more hiss is cut. Around 4–5 suits most high-gain sounds.
- **Multi-head rig (up to 4 heads in parallel):** the guitar splits into every head and their outputs are blended in stereo, like running several real amps at once.
  - Click **+ Add head** in the rig strip; a new head starts as a copy of the one you're editing, so just change its Amp, Mod or knobs.
  - Click a head's name to edit it on the faceplate (the grille shows "EDITING HEAD n").
  - Each head has its own colour: Head 1 red, Head 2 blue, Head 3 purple, Head 4 dark red. The amp's valve glow switches to the colour of the head you're editing.
  - Each head has **Level** (−30 to +10 dB), **Pan**, **On/Off**, **Ø** (phase flip, handy for keeping blended low end tight) and **Remove**.
  - The overall level is balanced automatically as heads are added, so the rig doesn't jump in volume.
  - Input trim, cab sim and Standby apply to the whole rig. Each head has its own noise gate on its GATE knob. Example settings load into the head you're editing.
  - Every head's controls are separate parameters in REAPER (Head 2 Drive, Head 3 Pan…), so you can automate them.
  - Try: Mesa panned hard left + Vox panned hard right for a wide rhythm sound, or Marshall + Peavey in the centre for a thick lead.
- **Selector dials (Amp / Mod / Mic):** click a name to jump to it, click the dial to step through, or use the mouse wheel. The red light next to a name shows which one is selected.
- **Standby toggle:** bypasses the amp so you hear your dry guitar. It's linked to REAPER's bypass. The red pilot light is on while the amp is active.
- **Window size:** drag the bottom-right corner to resize; the amp keeps its proportions. REAPER remembers the size with your project.
- **Valves:** they flicker gently and glow brighter as the output gets louder. The stage lamps under the amp show how hard each gain stage is being driven.
- **Cab sim:** turn this off if you use your own impulse-response loader after the plugin.
- **Example settings:** pick one from the drop-down in the plugin, or from REAPER's preset menu in the FX window. Knob values are Drive / Low / Mid / High / Presence / Depth / Level:

| Preset | Amp · Mod · Mic | Knobs |
|---|---|---|
| Plexi crunch | Marshall · Normal · Classic | 5.5 / 4.5 / 5 / 6.5 / 5 / 5 / 5.5 |
| Edge of breakup | Marshall · Normal · Off-axis | 3 / 5 / 5 / 5 / 5 / 5 / 6.2 |
| 80s hair metal lead | Marshall · Hi-Gain · Center | 7.5 / 5 / 6.5 / 6.5 / 6 / 5 / 5 |
| Hot-rodded Brit | Marshall · Hot-Wired · Classic | 6.5 / 5.5 / 5 / 6 / 5 / 5 / 5 |
| Modern chug | Mesa · Hi-Gain · Classic | 7 / 6 / 5 / 5.5 / 5 / 5 / 5 |
| Wall of doom | Mesa · Hot-Wired · Off-axis | 8.5 / 7 / 5 / 4 / 4 / 7 / 4.8 |
| Thrash scoop | Randall · Hot-Wired · Center | 8 / 7 / 3.5 / 7 / 5 / 6.5 / 5 |
| Tight modern metal | Randall · Hi-Gain · Center (+3 dB input) | 6.5 / 4.5 / 5 / 6.5 / 5 / 5 / 5 |
| Vox chime | Vox · Normal · Center | 4.5 / 4.5 / 5 / 6 / 5 / 5 / 5.8 |
| Orange stoner fuzz | Orange · Hi-Gain · Classic | 7 / 6.5 / 6.5 / 4.5 / 5 / 6 / 5 |
| Fender clean sparkle | Fender · Normal · Center | 3 / 5.5 / 4 / 6.2 / 5 / 5 / 6.2 |
| Blackface edge | Fender · Hi-Gain · Classic | 6.5 / 5 / 5 / 5.5 / 5 / 5 / 5.2 |
| Peavey metal rhythm | Peavey · Hi-Gain · Classic | 6 / 5.5 / 4.5 / 6 / 6 / 6 / 4.8 |

## If the build fails

- **"cmake is not recognized":** you're in an ordinary Command Prompt. Use **x64 Native Tools Command Prompt for VS**.
- **"No CMAKE_CXX_COMPILER could be found":** re-run the Visual Studio Installer and add **Desktop development with C++**.
- **The JUCE download fails:** check your internet connection, or download JUCE 8.0.12 from GitHub yourself and run
  `cmake -S . -B build -A x64 -DJUCE_DIR=C:/path/to/JUCE`, then run `build.bat` again.
- **The plugin doesn't appear in REAPER:** check the VST3 path you added, then use **Clear cache/re-scan**.

## Project layout

```
CMakeLists.txt            build definition (downloads JUCE 8.0.12)
build.bat                 one-click Windows build and install
Source/AmpEngine.h        the DSP for all seven amps: gain stages, cold clippers, JFETs, tone stacks, sag, cabinet
Source/PluginProcessor.*  parameters, presets, audio processing
Source/PluginEditor.*     the amp-head interface
Source/FaceplateLayout.h  control positions on the faceplate artwork
art/                      faceplate and valve-glow artwork
fonts/                    Archivo Narrow (SIL Open Font License, see OFL-ArchivoNarrow.txt)
```

## Licences

JUCE is dual-licensed under AGPLv3 and a commercial licence, and its free personal licence covers using it yourself. If you ever distribute or sell the built plugin, check JUCE's licence terms first. Archivo Narrow is under the SIL Open Font License. "Marshall", "Mesa/Boogie", "Randall", "Vox", "Orange", "Peavey", "5150", "Fender" and "SansAmp" are trademarks of their owners and are used here only to describe the circuits being modelled.
