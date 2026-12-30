# Simple303

<div align="center">

**A straightforward virtual TB-303 bassline synthesizer powered by [Open-303](https://github.com/RobinSchmidt/Open303) with an analogue-style 64-step sequencer.**

[![Build & Release](https://github.com/Fadedlimes/Simple303/actions/workflows/build.yml/badge.svg)](https://github.com/Fadedlimes/Simple303/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/Fadedlimes/Simple303?include_prereleases&color=orange)](https://github.com/Fadedlimes/Simple303/releases)
[![License](https://img.shields.io/badge/license-GPLv3-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20macOS%20%7C%20Windows-lightgrey.svg)](https://github.com/Fadedlimes/Simple303/releases)

<img width="2672" height="1980" alt="contact_sheet" src="https://github.com/user-attachments/assets/43ffdba8-ddef-4d57-81c7-3d75bcd9a9fa" />

</div>

---

## About

**Simple303** is part of the "Simple" series of virtual instruments alongside [Simple606](https://github.com/Fadedlimes/Simple606).

It is designed as an accessible alternative to complex DAWs and software synthesizers, focusing on direct hands-on controls for building and sequencing acid basslines.

---

## Features

### Synthesizer Engine & Devil Fish Mods
* **Waveform Morphing:** Continuous morph between **Sawtooth (0%)** and **Square (100%)**.
* **Filter Section:** Controls for *Tuning*, *Cutoff*, *Resonance*, *Envelope Modulation*, *Decay*, and *Accent*.
* **Analogue Drive:** Built-in diode-clipping saturation.
* **Devil Fish Modifications:**
  * **`TRACKING`:** Filter key tracking (0% to 100%).
  * **`FILTER FM`:** Audio-rate filter cutoff modulation driven by the oscillator.
  * **`ACC DECAY`:** Independent accent envelope decay time (20 ms to 500 ms).
  * **`SLIDE TIME`:** Variable portamento glide rate (10 ms to 400 ms).

### 256-Step Multi-Bank Sequencer
* **4 Pattern Banks (`A`, `B`, `C`, `D`):** 64 steps per bank (4 pages × 16 steps) for 256 steps total.
* **Pattern Chaining (`CHAIN`):** Queues bank switches to change on the downbeat.
* **Background Editing:** Edit inactive banks while the current bank continues playing.
* **Auto-Follow (`FOLLOW`):** Automatically advances the active page view (`1 → 2 → 3 → 4`) during playback.
* **Page Auditioning:** Pressing `RUN` starts playback from the currently viewed page (e.g., Page 3 begins on step 33).
* **Cross-Bank Copy & Paste:** Copy and paste 16-step pages between any banks.

### Scale-Aware Randomizer
* **Root Key Selector:** Quantizes generated patterns to any key (`C` through `B`).
* **8 Scales & Modes:**
  * *Minor Pentatonic*
  * *Natural Minor (Aeolian)*
  * *Dorian*
  * *Phrygian*
  * *Acid Blues* (with ♭5 blue note)
  * *Major Pentatonic* & *Major (Ionian)*
  * *Chromatic*
* **Musical Weighting:** Weighted toward root notes (45%), fifths (25%), octave jumps, and syncopated rhythm templates.
* **Slide Validation:** Places slides only between active notes, preventing slides into rests.
* **Page-Aware:** Randomizing on Page 1 generates the full sequence; randomizing on Pages 2, 3, or 4 affects only that 16-step page.

### Arpeggiator & Chord Hold
* **5 Playback Modes:** `ARP OFF`, `UP`, `DOWN`, `UP-DOWN`, `RANDOM`.
* **`HOLD` Mode:** Latches incoming MIDI chords to cycle in tempo.

### Effects Rack
* **Distortion 1:** Hard-clipping distortion with input gain, makeup level, dry/wet mix, and a passive tilt tone filter.
* **Stereo Synced Delay:** Tempo-synced subdivisions (`1/16`, `1/16D`, `1/16T`, `1/8`, `1/8D`, `1/8T`, `1/4`, `1/4D`, `1/4T`, `1/2`) with damping and **Ping-Pong** mode.
* **Plate Reverb:** Plate algorithm with pre-delay, `HPF`, `LPF` damping, and size/decay controls.

### Themes & Presets
* **6 LED Themes:** *Classic Red (TB-303)*, *Acid Green*, *Cyber Cyan*, *Electric Violet*, *Solar Amber*, and *Trans Pride* (pastel blue/white/pink button illumination).
* **XML Presets (`.s303` / `.xml`):** Human-readable preset format storing all 256 sequence steps, synth parameters, Devil Fish mods, effects settings, and active theme.

---

## Downloads & Installation

Pre-built binaries for **Linux**, **macOS** (Universal: Apple Silicon & Intel), and **Windows** are available on the **[Releases](https://github.com/Fadedlimes/Simple303/releases)** page.

### Available Formats
* **VST3:** 64-bit plugin
* **AU (Audio Unit):** macOS
* **Standalone Application:** Runs directly via ALSA/JACK/DirectSound/CoreAudio

---

## Building from Source

### Prerequisites
* **CMake** 3.22 or higher
* **C++17** compatible compiler (`gcc`, `clang`, or `MSVC`)
* **Git**

### Linux

Install dependencies for your distribution:
```bash
# Debian / Ubuntu
sudo apt-get install build-essential cmake libasound2-dev libjack-jackd2-dev \
    libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev \
    libxcursor-dev libfreetype6-dev libxcomposite-dev

# Fedora
sudo dnf install gcc-c++ cmake alsa-lib-devel pipewire-jack-audio-connection-kit-devel \
    mesa-libGL-devel libX11-devel libXrandr-devel libXinerama-devel \
    libXcursor-devel freetype-devel libXcomposite-dev
```

Clone and build:
```bash
git clone https://github.com/Fadedlimes/Simple303.git
cd Simple303
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j$(nproc)
```

### macOS
```bash
git clone https://github.com/Fadedlimes/Simple303.git
cd Simple303
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j$(sysctl -n hw.ncpu)
```

### Windows (Visual Studio Developer Command Prompt)
```cmd
git clone https://github.com/Fadedlimes/Simple303.git
cd Simple303
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```

---

## License

This project is licensed under the **GNU General Public License v3.0 (GPLv3)**.
