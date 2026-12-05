# Hottie Fruttie by U2U

A small experimental VST3 synthesizer (Windows x64, built for Ableton Live) with one main idea:
press **GENERATE** and get a new, musically constrained experimental sound
(airy, liquid, metallic, plastic, bubbly, strange basses, short FX...).
No AI model, no cloud, no samples shipped - plain DSP + constrained randomisation.

## Honest status

| Item | Status |
|---|---|
| Synth engine, generator, macros, FX, sample-mutation DSP | Written in plain C++17 and **compiled and tested here on Linux** (`Tests/engine_test.cpp`, output in `docs/engine_test_output.txt`) |
| JUCE plugin shell (processor, editor, presets, state) | **Written but NOT compiled yet** - the authoring sandbox had no internet, so JUCE could not be downloaded. Expect a few compile errors on the first CI run |
| Windows VST3 binary | **Not built yet.** Use the included GitHub Actions workflow |
| Windows installer / uninstaller | Inno Setup script written, **not built or run yet** |
| Loading in Ableton, MIDI, project reopen, installer test, Windows CPU/RAM | **Not tested.** Checklist in `docs/TESTING.md` |
| Sound quality | Never listened to by the author (no audio output). Only numerically checked: finite, no clipping above 1.0, no stuck voices |
| MIDI pattern generator | **Not implemented** (optional in the brief) |

Nothing in this repository claims a measurement that was not made.

## Get the plugin (no programming needed)

1. Create a free GitHub account, create a new repository, upload the *contents* of this folder (the ZIP, unpacked).
2. Open the **Actions** tab -> *build-windows* -> *Run workflow*.
3. When it turns green, open the run and download the artifact **HottieFruttie-Windows**: it contains `HottieFruttie-0.1.0-Setup.exe` and the raw `.vst3`.
4. If it turns red, copy the error log and send it back - the usual first-build fixes are small.

Or build locally: Visual Studio 2022 (Desktop C++), CMake >= 3.22, then
```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target HottieFruttie_VST3
ISCC installer\HottieFruttie.iss
```
Russian step-by-step user guide: **INSTALLATION_GUIDE_RU.md**.

## Using it

* **Category** (SYNTH PLUCK BASS PAD LEAD TEXTURE FX PERC) changes the parameter ranges used by the generator.
* **GENERATE** new sound in the selected category. **REGENERATE** keeps the oscillator core (wave, octave, FM ratio, sub, vowel) and re-rolls envelopes/filter/mod/FX. **MUTATE** nudges every parameter by up to +-0.1 and commits it. **RANDOMIZE** re-rolls only the groups lit up beside it (OSC FLT ENV MOD FX). **UNDO** steps back (64 levels). **SAVE** writes a preset.
* **Macros** (LIQUID METALLIC AIR TEXTURE DIGITAL MOVEMENT DISTORTION MUTATION) are live, non-destructive offsets on top of the generated sound and are host-automatable. MUTATION adds a deterministic per-patch variation (different from the MUTATE button, which commits a change).
* **+** (top right) opens sample mutation: load a WAV, then SIMILAR / MUTATE / EXTREME / LIQUID / METALLIC. The file is only read. Max 10 s are used, mixed to mono.
* Presets: `%AppData%\U2U\HottieFruttie\Presets\<CATEGORY>\*.hfpreset` (JSON). Rename/Delete beside the preset box.

## Synthesis engine (all in `Source/Engine`, no JUCE)

Per voice: 8-frame x 6-mip band-limited wavetable oscillator (+ detuned second oscillator) with phase distortion, sine FM (inharmonic ratio table, decaying index, optional pitch drop), sub, noise, ring mod, wavefolder, sample/granular source, ZDF state-variable low-pass, parallel two-band formant filter (a-e-i-o-u morph), ADSR, filter envelope, two LFOs. Master: Hilbert frequency shifter, bit/rate crusher, tanh drive, stereo chorus, small reverb, soft limiter. Effects skip themselves when their amount is ~0. Voices: 1-16, stealing prefers releasing voices. No allocation in the audio callback; wavetables (~400 KB) are built once at load.

## Measured so far (engine only, Linux sandbox, -O2, 48 kHz, NOT Windows, NOT inside Ableton)

| Test | Result |
|---|---|
| PAD, 8 voices held, chorus+reverb | 20 s audio rendered in 0.64 s = 3.2 % of one core |
| PLUCK, 8-note chords repeating | 3.5 % of one core |
| TEXTURE, 16 voices, FX | 7.4 % of one core |
| 640 generated renders (8 categories x 40 seeds x macros 0/1) | no NaN/Inf, peak <= 1.0, no stuck voices |

These are sandbox numbers for the DSP core alone. Real plugin CPU/RAM/disk on Windows must be measured by you (see `docs/TESTING.md`).

## Known limitations

* Not compiled/tested as a plugin yet (see table above).
* No oversampling: FM, phase distortion, ring mod, folding, crush can alias. This is part of the "digital" character, but extreme settings are harsh. 2x oversampling on the waveshaper is the first thing to add if you want it cleaner.
* No sustain pedal, pitch bend, mod wheel, MPE. No MIDI pattern generator, no MIDI output/export.
* Preset "folders" = the 8 sound categories only.
* Imported sample is stored by *path* in the project; if the file moves, the sample is silently missing on reopen (the synth part still plays).
* Unsigned installer/plugin: Windows SmartScreen will warn.

## Licensing

Built on JUCE (AGPLv3 or commercial). If you publish binaries under AGPLv3 you must publish the source too; closed-source release needs a JUCE commercial licence. See `THIRD_PARTY_LICENSES.txt`. Choose a licence for your own code accordingly (AGPL-3.0-or-later is compatible).
