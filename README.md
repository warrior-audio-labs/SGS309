# SGS 309

About SGS [Special Synthesis Group]

This is something very special for VCV rack. SGS, [special synthesis group] SGS is a collection of modules inspired by the Buchla synthesis paradigm. These modules cover synthesis itself, effects, and sequencing. They are completely 100% compatible with rack access and they should be 100% usable by those blind users with screen readers. These plugins are vibe-coded with AI, specifically open code. I am not a software developer and I do not claim to be. For a list of the plugins and what they do, please see that in the section below this one. If you are a user, feel free to enjoy these plugins and if you are a developer and feel that you can make a meaningful contribution to these plugins, then please feel free to submit that contribution for review.

Plug-in list with Descriptions.

- **SGS 300**Channel … — Wavetable complex oscillator.
- **SGS 301**Channel … — Analog complex oscillator.
- **SGS 302**Channel … — Quad function generator.
- **SGS 303**Channel … — Dual arbitrary function generator and sequencer.
- **SGS 304**Channel … — Quad sequential voltage source.
- **SGS 305**Channel … — Source of uncertainty.
- **SGS 306**Channel … — Uncertainty source and dual filter.
- **SGS 307**Channel … — Quad control voltage processor.
- **SGS 308**Channel … — Triple envelope tracker and preamplifier.
- **SGS 309**Channel … — Frequency shifter and balanced modulator.
- **SGS 310**Channel … — Quad dynamics manager (lowpass gates).
- **SGS 311**Channel … — Triple morphing filter.
- **SGS 312**Channel … — Spectral processor.
- **SGS 313**Channel … — Combined Music Easel voice.
- **SGS 314**Channel … — Standalone spring reverb.

## About this module

Frequency Shifter and Balanced Modulator — simultaneous up/down frequency shifting and ring modulation, in the Buchla 285e manner, accessible for RackAccess.

## Controls

| Control | Range | Default |
|---|---|---|
| Frequency shifter reference source | 0. to 1. | 0. |
| Frequency shifter reference frequency | 0. to 1. | 0. |
| Frequency shifter reference CV attenuverter | -1. to 1. | 1. |
| Frequency shifter reference FM amount | -1. to 1. | 0. |
| Balanced modulator reference source | 0. to 1. | 0. |
| Balanced modulator reference frequency | 0. to 1. | 0.677 |
| Balanced modulator reference CV attenuverter | -1. to 1. | 1. |
| Modulation amount | 0. to 1. | 0. |
| Modulation CV attenuverter | -1. to 1. | 1. | Channel … ## Ports

Inputs: **Frequency shifter signal input**, **Frequency shifter reference input**, **Frequency shifter reference CV input**, **Frequency shifter reference FM input**, **Balanced modulator carrier input**, **Balanced modulator modulator input**, **Balanced modulator reference CV input**, **Modulation CV input**.

Outputs: **Up shifted output 1**, **Up shifted output 2**, **Down shifted output 1**, **Down shifted output 2**, **Variable output 1**, **Variable output 2**, **Ring output 1**, **Ring output 2**.

## Building from source

Requirements: [VCV Rack](https://vcvrack.com/) 2.x and the
[Rack SDK](https://vcvrack.com/downloads/) for your platform, plus GNU Make and a
C++11 compiler. This plugin has no extra dependencies.

```
export RACK_DIR=/path/to/Rack-SDK
make            # build plugin.dylib / plugin.dll / plugin.so
make dist       # create dist/SGS309-<version>-<os>-<cpu>.vcvplugin
make install    # build and install into your Rack user plugins folder
```

On Windows, build inside MSYS2 (mingw64 shell) with the Windows Rack SDK.
GitHub Actions builds all four packages (macOS x64 and ARM64, Windows x64,
Linux x64) on every push; pushing a tag such as `vv2.0.0` publishes them as a
GitHub Release (the tag must match the version in `plugin.json`).

## Installation

Manual install: unzip the `.vcvplugin` package into Rack’s user plugins folder
(`Documents/Rack2/plugins-mac-arm64/` on macOS ARM64, `plugins-win-x64/` on
Windows, `plugins-lin-x64/` on Linux), then restart Rack. Or use `make install`
when building from source.

## Licence and origins

SGS309 is free software under the **GNU General Public License v3.0 or later**Channel … (see the `LICENSE` file). It is an accessible, RackAccess-first module in the
Buchla manner, designed for keyboard and VoiceOver operation with standard
Rack widgets only. Voltage standards align completely with VCV Rack
(1 volt per octave pitch throughout). Design documentation: `docs/` in this
repository.
