# Chooner

An accessible, screen-reader-friendly guitar tuner plugin (AU/VST3), built with [JUCE](https://juce.com).

Chooner passes your input signal through unaltered (no added latency) while:

- Detecting pitch via a YIN estimator running on a background analysis thread.
- Announcing the nearest note through the platform screen reader (VoiceOver on macOS).
- Playing a constant-level reference tone at the nearest note's frequency, so you can tune by ear without needing to see a display.
- Blending in two upper-octave layers as you get closer to being in tune — a wide capture range for the first, and the tight in-tune threshold for the second — giving continuous "getting warmer" feedback rather than a simple in-tune/out-of-tune switch.

## Requirements

- macOS with Xcode command line tools (`xcode-select --install`)
- [CMake](https://cmake.org) 3.22+
- Git (JUCE is fetched automatically via CMake `FetchContent`, pinned to a specific commit)

## Building

```sh
cmake -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 8
```

The first configure will clone JUCE (pinned to a fixed commit) into `build/_deps`. Built plugins are copied to:

- `~/Library/Audio/Plug-Ins/Components/Chooner.component` (AU)
- `~/Library/Audio/Plug-Ins/VST3/Chooner.vst3` (VST3)

Validate the AU with:

```sh
auval -v aufx Chn1 Chnr
```

## Parameters

| Parameter | Range | Default | Description |
|---|---|---|---|
| Hysteresis | 50–500 ms | 100 ms | How long a new note must stay stable before it's locked in (debounces jitter in both the announcement and the audio cue). |
| In-Tune Threshold | 1–25 cents | 6 cents | How close to the target you need to be for the "in tune" cue and second octave layer. |
| Reference Pitch | 400–480 Hz | 440 Hz | The frequency of A4. |
| Wave Type | Square / Sawtooth / Sine / Triangle | Sawtooth | Oscillator waveform used for all three tone layers. |
| Tone Volume | -60 to +6 dB | 0 dB | Master level for the whole generated tone. |
| Base Volume | -60 to 0 dB | -12 dB | Level of the fundamental (nearest-note) tone. |
| Octave 1 Volume | -60 to 0 dB | -8 dB | Level of the one-octave-up layer. |
| Octave 2 Volume | -60 to 0 dB | -6 dB | Level of the two-octaves-up layer. |

## License

Chooner's own source code (everything in this repository) is released under the [MIT License](LICENSE).

Chooner is built on [JUCE](https://juce.com), which is **not** covered by the MIT License. JUCE is fetched at build time and is licensed separately, under the AGPLv3 or one of the JUCE commercial licences. If you build and distribute Chooner, or reuse this code in your own JUCE plugin, you must also comply with JUCE's licence terms: see [juce.com/legal](https://juce.com/legal).
