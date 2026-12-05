# Architecture

```
Source/Engine/            plain C++17, no JUCE, unit-testable
  Patch.h                 34 normalised parameters, categories, macro ids
  Dsp.h / WaveTables.*    RNG, SVF, ADSR; band-limited wavetable bank
  Voice.*                 one voice (osc, FM, PD, fold, ring, sample/granular, filters, envs, LFOs)
  Effects.*               Hilbert freq-shifter, crush, drive, chorus, reverb
  Synth.*                 voice allocation, parameter smoothing, master gain + soft limit
  Generator.*             category ranges, generate/regenerate/mutate/randomize, macros, sample modes
  SampleData.*            sample container + cheap analysis (brightness, decay)
Source/PluginProcessor.*  JUCE shell: APVTS (8 macros, level, voices), atomics bridge, MIDI, state
Source/PluginEditor.*     black/white UI
Source/PresetManager.*    JSON presets in %AppData%
installer/                Inno Setup script
Tests/engine_test.cpp     self-test + CPU timing + preset dump
```

Thread model: the editor (message thread) writes the 34 patch values into `std::atomic<float>` slots;
the audio thread reads them once per block, applies macros, and the synth smooths them every 32 samples.
Samples are loaded on the message thread and handed over as a raw pointer (kept alive by a 4-deep list).
No locks, no allocation in `processBlock`.
