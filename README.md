# Warmline — warm analog-style poly synth (VST3 / AU / Standalone)

Warmline is a warm, analog-flavoured 8-voice synth built for hip-hop and MPC-style beats:
fat basses, dusty pads, soulful leads and lo-fi keys.

![Warmline](docs/screenshot.png)

* 2 oscillators (saw, square with pulse width, triangle, sine) with semitone, fine and detune
* Sub oscillator (−1 octave, sine or square) and noise, with a mixer
* Resonant low-pass filter: 12 dB state-variable or 24 dB ladder, with envelope amount and keytrack
* Filter ADSR and amp ADSR (analog-style curves)
* LFO (sine, triangle, saw, square, sample & hold) to pitch, cutoff and amp
* Poly / Mono / Legato modes, glide, velocity sensitivity, analog drift, pitch bend, mod wheel vibrato, sustain pedal
* Drive (saturation), stereo chorus, master volume
* Every control is automatable; the full sound is saved with your project
* 6 factory presets: Init, Warm Bass, Dusty Pad, Soul Lead, Lo-Fi Keys, Sub Boom; plus Save/Load of your own `.wlpreset` files

See [DESIGN.md](DESIGN.md) for the signal flow and the full parameter list.

---

## Important: where it runs with your MPC One

The MPC One in **standalone** mode can't load third-party plugins. Use Warmline in
**MPC 3 desktop software** on your Mac or PC, with the MPC One connected in **Controller Mode**
(or in any DAW).

| Software | Format to use |
|---|---|
| MPC 3 (Mac) | VST3 or AU |
| MPC 3 (Windows) | VST3 |
| MPC 2 / MPC Beats (Mac) | AU (MPC 2 does not load VST3) |
| MPC 2 / MPC Beats (Windows) | Not supported. MPC 2 on Windows only loads VST2, and Steinberg no longer licenses the VST2 SDK. Upgrade to MPC 3. |

---

## Easiest way to get a build: GitHub Actions (no compiler needed)

1. Create a free GitHub account, make a new repository, and upload this folder's contents
   (or `git push` it). Keep the `.github/workflows/build.yml` file.
2. Open the repository's **Actions** tab. The **Build Warmline** workflow runs on every push.
   You can also start it by hand with **Run workflow**.
3. When the run finishes (about 10–15 minutes), download the **Warmline-macOS** and/or
   **Warmline-Windows** artifacts from the bottom of the run page and unzip them.
4. Install them as described in "Installing the plugin" below.

---

## Building it yourself

The first configure step downloads JUCE 8 automatically (CMake FetchContent), so you need an
internet connection the first time. You don't need Projucer.

### macOS

1. Install **Xcode** from the App Store, then open it once to accept the license.
2. Install **CMake**, either `brew install cmake` or the installer from https://cmake.org/download/.
3. In Terminal:
   ```bash
   cd path/to/mpc-synth
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release -j 8
   ```
4. Results:
   * `build/Warmline_artefacts/Release/VST3/Warmline.vst3`
   * `build/Warmline_artefacts/Release/AU/Warmline.component`
   * `build/Warmline_artefacts/Release/Standalone/Warmline.app`

The build is universal (Apple Silicon + Intel).

### Windows

1. Install **Visual Studio 2022 Community** with the **Desktop development with C++** workload.
2. Install **CMake** from https://cmake.org/download/ and tick "Add CMake to PATH".
   Git is also needed: https://git-scm.com/download/win.
3. In a **Developer PowerShell for VS 2022**:
   ```powershell
   cd path\to\mpc-synth
   cmake -S . -B build -G "Visual Studio 17 2022" -A x64
   cmake --build build --config Release --parallel
   ```
4. Results:
   * `build\Warmline_artefacts\Release\VST3\Warmline.vst3`
   * `build\Warmline_artefacts\Release\Standalone\Warmline.exe`

### Linux (optional)
```bash
sudo apt install build-essential cmake ninja-build libasound2-dev libjack-jackd2-dev libfreetype-dev \
  libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev \
  libxrandr-dev libxrender-dev libglu1-mesa-dev mesa-common-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DWARMLINE_BUILD_TESTS=ON
cmake --build build
./build/WarmlineRenderTest_artefacts/Release/WarmlineRenderTest   # offline smoke test
```

---

## Installing the plugin

Quit the MPC software first.

**macOS**
* VST3: copy `Warmline.vst3` to `/Library/Audio/Plug-Ins/VST3/`
* AU: copy `Warmline.component` to `/Library/Audio/Plug-Ins/Components/`

These builds aren't notarized. If macOS blocks the plugin, or MPC lists it as "bad", run this
once in Terminal and rescan:
```bash
sudo xattr -dr com.apple.quarantine /Library/Audio/Plug-Ins/VST3/Warmline.vst3 /Library/Audio/Plug-Ins/Components/Warmline.component
```

**Windows**
* VST3: copy the whole `Warmline.vst3` folder to `C:\Program Files\Common Files\VST3\`

## Loading it in the MPC software (MPC 3)

1. Open the Preferences:
   * **Windows:** menu icon (≡), then **Edit > Preferences**
   * **macOS:** **MPC > Preferences**
2. Open the **Plugins** tab.
3. Click **…** next to an empty VST folder field and pick the plugin folder:
   * Mac: `/Library/Audio/Plug-Ins/VST3` (add `/Library/Audio/Plug-Ins/Components` in a second field to use the AU)
   * Windows: `C:\Program Files\Common Files\VST3`
4. Tick the checkbox next to that folder.
5. Click **Scan New** (or **Rescan All**), wait for **Done**, then click **OK**.
6. Create a **Plugin** track (or program), pick **Meskill Audio > Warmline** as the instrument,
   and play it from the MPC One's pads in Controller Mode, or from a MIDI keyboard.
7. If it doesn't show up, open **Tools > Plugin Manager**. Make sure Warmline's **Use** box is
   ticked and that it isn't listed as "Bad".

Presets: choose them from the drop-down at the top of the plugin window, or with the `<` `>`
buttons. Use **Save** and **Load** for your own sounds. The current sound is saved in your
MPC project automatically.

---

## Project layout
```
CMakeLists.txt               build script (JUCE via FetchContent)
Source/Parameters.*          parameter IDs, ranges, defaults
Source/DSP.h                 oscillators, envelopes, filters, LFO, drive, chorus
Source/Voice.h               one synth voice
Source/PluginProcessor.*     voice allocation, MIDI, FX chain, state and presets
Source/Presets.*             factory presets
Source/PluginEditor.*        GUI
Source/WarmLookAndFeel.h     knob and colour styling
Tests/RenderTest.cpp         offline render smoke test (optional target)
.github/workflows/build.yml  CI builds for macOS, Windows and Linux
```

JUCE is licensed under AGPLv3 or a commercial license. This project is fine for personal use.
If you ever sell or distribute Warmline closed-source, you'll need a JUCE license.
