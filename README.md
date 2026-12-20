# PROPHET-5

Circuit-informed 5-voice polyphonic analog-modeling synthesizer modeled after the Sequential Circuits Prophet-5 (Rev 3.3), built as a VST3 instrument with JUCE.

Designed and developed by **Seater Saturn**.

![UI](assets/p5_ui.png)

## Features

- 5-voice polyphony with 2 CEM3340-style oscillators per voice (PolyBLEP saw / variable-width pulse, triangle on Osc B, hard sync, 2x oversampled DSP)
- OSC A / OSC B controls as on the Rev 3.3 panel: Frequency, Fine, Shape, Pulse Width, Sync, Lo Freq, Keyboard
- Poly-Mod matrix: Filter Env and Osc B as sources, routed to Freq A, PW A and Filter
- LFO (saw / triangle / square, 0.05-30 Hz) and Wheel-Mod: LFO-to-Noise source mix routed to Freq A / Freq B / PW A / PW B / Filter with the performance mod wheel
- 4-pole tanh OTA ladder VCF (CEM3320 style, 24 dB/oct) with Cutoff, Resonance, Envelope Amount and Keyboard tracking, plus an independent filter ADSR
- Amplifier ADSR, Release switch, Master Tune (+/-50 cents), A-440 concert-pitch lock, Volume, Glide and Unison (all 5 voices stacked)
- 5 banks x 8 programs = 40 original Prophet-5 style factory patches (brass, strings, pads, sync, basses, keys, leads, bells, percussion, unison, init), with a working cassette-style SAVE / LOAD buffer and writeable user programs
- Two-digit red 7-segment program display, 1-8 program keys with LEDs, PRESET / RECORD / BANK SELECT buttons, Manual panel-edit mode
- Hardware-style Prophet-5 Rev 3.3 editor (1960 x 860): walnut cheek-to-cheek rail with the silver `prophet-5` badge, dark gunmetal panel with rounded white silkscreen group frames and small labels next to every control, knurled silver-cap knobs with 0-10 dial scales, black paddle switches with orange tips, illuminated buttons, rubberised pitch / mod wheels and a 61-key C2-C7 ivory keybed
- Panel layout follows the Rev 3.3 signal flow: POLY-MOD, LFO, WHEEL-MOD on the left; OSCILLATOR A, OSCILLATOR B, GLIDE, UNISON in the centre-left; MIXER, FILTER (with filter ADSR) and AMPLIFIER (with amp ADSR) across the centre-right; MASTER TUNE, A-440, CASSETTE, RELEASE, VOLUME, TUNE on the right; PROGRAMMER strip across the bottom centre
- On-screen keyboard and performance wheels are playable with the mouse; keys light warm amber from MIDI input / on-screen play and follow envelope level
- PITCH and MOD wheels track incoming MIDI in real time: pitch bend (springs back to centre on release) and CC1 mod wheel drive both the sound and the wheel positions on screen
- Full parameter state and patch persistence through VST3 state

![Sync Lead](assets/p5_ui_sync.png)

![Keys](assets/p5_ui_keys.png)

## Build (Windows)

Requirements: CMake >= 3.22, MSVC 2022, Ninja, JUCE 8 source tree.

```bat
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release ^
      -DJUCE_DIR=D:/path/to/JUCE ^
      -DCMAKE_MAKE_PROGRAM=ninja
cmake --build build --target Prophet5Plugin_VST3
```

The built plugin is at `build/Prophet5Plugin_artefacts/Release/VST3/Prophet5Plugin.vst3`.

Additional targets:

| Target | Purpose |
| --- | --- |
| `Prophet5Plugin_VST3` | VST3 instrument |
| `p5_tests` | Offline DSP tests and demo renders |
| `P5Shot` | Offscreen UI snapshot tool (`P5Shot.exe <outdir>`) |
| `P5HostTest` | Loads a built VST3 through JUCE's VST3 host and renders test notes / smoke-tests all 40 programs |
| `P5MiniHost` | Minimal GUI host: opens the real editor in a window and can save a window capture (`P5MiniHost.exe <plugin.vst3> --out shot.png --seconds 5`) |

## Project layout

```
Source/Dsp/     Engine, parameters, factory presets
Source/Plugin/  VST3 processor and custom editor
Tools/          Tests, UI snapshot tool, VST3 host tests and minimal GUI host
assets/         UI screenshots
docs/           Hardware reference photographs
```

## DSP notes

The engine follows the Prophet-5 Rev 3 voice architecture (2 x CEM3340 VCO -> mixer -> CEM3320 4-pole VCF -> VCA, with Poly-Mod, two ADSR envelopes, LFO and wheel modulation). It is a topology-level analog model, not a transistor-level netlist simulation.

| Block | Model |
| --- | --- |
| VCO A / B | PolyBLEP saw and pulse oscillators; Osc B adds triangle. Osc A sync resets its phase from Osc B. Pulse width runs 4-96 %. Osc B LO FREQ drops 3 octaves; Keyboard switch enables 1 V/oct tracking. |
| Voice spread | Each voice carries deterministic analog offset calibration for VCO A/B detune, filter cutoff and amp gain, plus very slow pitch drift; the front-panel TUNE switch re-calibrates the spread (`autoTune()` zeroes detune and drift). |
| Poly-Mod / Wheel-Mod | Filter Env and Osc B (previous sample) feed Freq A / PW A / Filter; wheel modulation blends LFO and noise into Freq A / Freq B / PW A / PW B / Filter, scaled by the mod wheel. |
| VCF | Four cascaded one-pole OTA-C ladder stages with tanh saturation and resonance feedback from the 4th stage; cutoff 16 Hz to ~19 kHz, with Keyboard tracking and bipolar envelope amount. |
| Envelopes | Exponential RC stages: attack 0.5 ms-5 s, decay and release 1.5 ms-10 s; filter and amplifier envelopes are independent. The Release switch forces the amplifier release to a short fixed time when off. |
| LFO | Saw / triangle / square, 0.05-30 Hz. |
| Voice allocation | 5 voices with oldest-note stealing. Unison stacks all 5 voices on one note with spread detune; Glide applies portamento to the voice stack. |
| Oversampling | 2x internal sample rate with a 2-tap averaging decimator back to the host rate. |

Tuning, level and self-oscillation checks, voice-steal and unison/glide behaviour, a realtime benchmark (5 voices at 2x oversampling) and all 40 factory patches are covered by `p5_tests`.

## Usage notes

- Install the built bundle at `C:\Program Files\Common Files\VST3\Prophet5Plugin.vst3` (or rescan your VST3 folders).
- PRESET returns from a panel edit to the stored patch; RECORD writes the current panel into the selected program (or the cassette buffer for SAVE TO TAPE / LOAD FROM TAPE); BANK SELECT steps through banks 1-5, and program keys 1-8 load the program in the selected bank.
- The two performance wheels are live: PITCH springs back to centre, MOD stays where you leave it and scales Wheel-Mod.

## License

No license is provided; all rights reserved by the author unless stated otherwise.