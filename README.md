# Yano Log

**A one-knob amapiano log drum synth.**

Play a note, get a log drum: a fast, percussive pitch-drop into the note,
FM-modulated for that metallic/percussive click, with a short decay --
the signature bass/percussion hybrid at the heart of amapiano. Built with
[JUCE](https://juce.com/), ships as VST3 / AU / Standalone on macOS and
Windows.

<p align="center">
  <img src="assets/screenshot.png" alt="Yano Log plugin UI">
</p>

<p align="center">
  <strong><a href="https://github.com/nabsei/yano-log/releases/latest">⬇ Download the latest beta</a></strong> — macOS and Windows, free during the beta period.
  · <a href="CHANGELOG.md">Changelog</a>
</p>

<p align="center">
  Also listed on <a href="https://www.kvraudio.com/product/yano-log-by-bumpin-audio">KVR Audio</a>.
</p>

## Why one knob

Same philosophy as the Montagem chain (a separate product family, same
author): one macro parameter, no configuration. `Amount` drives the
pitch-drop depth, FM modulation intensity, decay length and drive
together, so there's no oscillator/envelope/filter matrix to fight with --
just one knob that goes from a tight, clean click to a deep, driven hit.

## Status

Early-stage / actively developed public beta.

This repository shows the plugin's **architecture**: JUCE plugin wrapper,
MIDI/voice handling, custom UI, parameter handling, state save/load. The
exact synthesis calibration used in the shipped/tested build (pitch-drop
curve, decay envelope, drive/filter curves) is simplified in
`Source/YanoProcessor.cpp` here -- the tuned values only live in the
shipped build, since that calibration is the actual product right now.

The synthesis design was researched against production references (genre
sound-design tutorials, forum threads) rather than guessed -- see the
comments in `Source/YanoProcessor.cpp` for the reasoning behind each
parameter.

## Features

- Single macro parameter (`Amount`) driving pitch-drop, FM depth, decay
  and drive together
- Monophonic log-drum voice: fast (millisecond-scale) pitch-drop transient
  into the played note, FM-modulated carrier for a metallic/percussive
  attack, short decay
- **Built-in on-screen keyboard** -- JUCE's standalone wrapper doesn't
  provide one, so this ships its own, playable by mouse click with no MIDI
  controller required
- Live note-name display reacting to whatever note is currently sounding
- Explicit stereo-only bus layout, denormal-safe processing
- Builds as **VST3**, **AU** (passes `auval` validation), and a
  **Standalone** app

## Tech stack

- C++17, [JUCE](https://github.com/juce-framework/JUCE) (audio processing + UI)
- CMake + Ninja

## Building

```bash
git clone --depth 1 https://github.com/juce-framework/JUCE.git libs/JUCE
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

On macOS, add `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` to the configure step
to build a universal binary (Apple Silicon + Intel) instead of the host-only
default. The official beta releases are built this way.

This produces a VST3, an AU component, and a standalone app under
`build/Yano_artefacts/Release/`, and installs the plugin formats into your
system's plugin folders automatically (`COPY_PLUGIN_AFTER_BUILD`).

## Project structure

```
Source/
  PluginEntry.cpp       JUCE plugin entry point
  YanoProcessor.*         AudioProcessor: MIDI/voice handling, DSP, state save/load
  PluginEditor.*           Custom UI (rotary knob, on-screen keyboard, layout)
  YanoLookAndFeel.h        Custom LookAndFeel for the rotary control
CMakeLists.txt
```

## Open items

- [ ] Code signing / notarization for both macOS and Windows (current
      beta requires a one-time manual step on first install)
- [ ] Polyphony (currently monophonic, matching how log drums are
      typically programmed -- one note at a time)
- [ ] Automated test suite (headless DSP + UI snapshot tools, private repo)
- [ ] Real-world testing in a DAW and on an actual Windows machine --
      so far only Standalone-on-macOS and CI compile checks

## License

**This repository's source code:** MIT — see [LICENSE](LICENSE). Covers
the architecture shown here (JUCE plugin wrapper, UI, build setup). As
above, the synthesis calibration in the shipped plugin isn't included
here.

**The compiled plugin (downloads / releases):** free to use during the
beta period, not free to redistribute or resell. See the `TERMS.txt`
included in each release download for the full terms. A paid license will
replace this beta terms after the beta period ends.

## Also from Bumpin Audio

Yano Log is its own product line, separate from the Montagem chain -- same
publisher, different genre focus:

- [Yano Finish](https://github.com/nabsei/yano-finish) — one-knob finisher for amapiano production
- [Yano Space](https://github.com/nabsei/yano-space) — one-knob space/width processor for amapiano production
- [Yano Swing](https://github.com/nabsei/yano-swing) — one-knob MIDI groove processor for amapiano production
- [Montagem 808](https://github.com/nabsei/montagem-808)
- [Montagem Finisher](https://github.com/nabsei/montagem-finisher)
- [Montagem Widener](https://github.com/nabsei/montagem-widener)
- [Montagem Punch](https://github.com/nabsei/montagem-punch)
- [Delta Zero](https://github.com/nabsei/delta-zero) — phase-cancellation null-test / difference-checker for audio engineers
- [Delta Blind](https://github.com/nabsei/delta-blind) — loudness-matched A/B compare tool for audio engineers
