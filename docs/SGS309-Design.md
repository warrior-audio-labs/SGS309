# SGS 309 Design — Frequency Shifter and Balanced Modulator

Build-ready design based on the Model 285e specification in the workspace guidelines (`Buchla Effects and Timbre Design Spec.md`, Model 285e section) plus owner decisions locked during co-design on 2026-12-11. Items labelled **clone decision** are deliberate choices where sources are silent; implement as written.

## 1. Identity and packaging

- Module spoken name: **SGS 309**. Description field subtitle: "Frequency Shifter and Balanced Modulator — simultaneous up/down frequency shifting and ring modulation, in the Buchla 285e manner."
- Plugin slug: `SGS309`. Brand: Warrior Audio Labs. Test build file: `SGS309-mac-arm64.vcvplugin`.
- Package lives in `SGS Buchla-style Modules/SGS309/`. Monophonic audio sections by operating definition; polyphonic cables use channel 1 only. There is no polyphonic mode.

## 2. Panel

- Size: **28HP wide (420 px) × standard Rack height (380 px)**.
- Layout: two stacked sections. Top (y ≈ 0–190): Frequency Shifter. Bottom (y ≈ 190–380): Balanced Modulator.
- Grid: six columns at x = 38, 108, 178, 248, 318, 378.
  - Shifter title at y=22. Row y=64, in tab order: Signal Input, Reference Source, Reference Input (external), Reference Frequency, Reference CV Input, Reference CV Attenuverter. Row y=116: Reference FM Input, Reference FM Amount, Up Shifted Output 1, Up Shifted Output 2, Down Shifted Output 1, Down Shifted Output 2.
  - Balanced Modulator title at y=202. Row y=244, in tab order: Carrier Signal Input, Modulator Input, Reference Source, Reference Frequency, Reference CV Input, Reference CV Attenuverter. Row y=296: Modulation Amount, Modulation CV Input, Modulation CV Attenuverter, Variable Output 1, Variable Output 2, Ring Output 1. Row y=344: Ring Output 2 (first column).
- Screws: standard four corners. SVG (`res/SGS309.svg`, 420×380): section titles "Frequency Shifter" and "Balanced Modulator", module title "SGS 309", small labels by each control/output, INT/EXT marking by each source switch. All text inside panel; artwork secondary.
- Widget creation order is the §4 tab order, independent of grid coordinates.

## 3. Architecture summary

Two independent sections, either usable alone.

**Frequency shifter:** audio is split into direct and quadrature (90° shifted) forms. A quadrature carrier pair at the reference frequency multiplies and sums/subtracts with them, producing simultaneous up-shifted (every component +reference Hz) and down-shifted (−reference Hz) outputs. This is frequency shifting, **not** pitch shifting: harmonic ratios are destroyed in the documented metallic manner.

**Balanced modulator:** carrier audio multiplied by a modulator. The Variable output crossfades clean carrier → amplitude modulation → pure ring modulation by Amount; the Ring output is always the pure product.

## 4. Tab order (creation order, exact)

Frequency Shifter: Signal Input, Reference Source switch, Reference Input (external), Reference Frequency knob, Reference CV Input, Reference CV Attenuverter, Reference FM Input, Reference FM Amount, Up Shifted Output 1, Up Shifted Output 2, Down Shifted Output 1, Down Shifted Output 2.
Balanced Modulator: Carrier Signal Input, Modulator Input, Reference Source switch, Reference Frequency knob, Reference CV Input, Reference CV Attenuverter, Modulation Amount knob, Modulation CV Input, Modulation CV Attenuverter, Variable Output 1, Variable Output 2, Ring Output 1, Ring Output 2.

Totals: **9 parameters, 8 inputs, 8 outputs** (25 tab stops).

## 5. Parameters (IDs are build contract)

Tab-order parameter IDs: Shifter Reference Source 0, Shifter Reference Frequency 1, Shifter Reference CV Attenuverter 2, Shifter Reference FM Amount 3; Balanced Reference Source 4, Balanced Reference Frequency 5, Balanced Reference CV Attenuverter 6, Modulation Amount 7, Modulation CV Attenuverter 8. `PARAMS_LEN = 9`.

| Parameter | Widget | Range | Default | Randomize |
|---|---|---|---|---|
| Shifter reference source | CKSS switch | 0 Internal, 1 External | 0 Internal | **Off** |
| Shifter reference frequency | RoundBlackKnob, normalised 0–1 | 0–1000 Hz, `t = 1001^v − 1` | 0 Hz (v=0) | On |
| Shifter reference CV attenuverter | RoundBlackKnob | −1…+1 | +1 | On |
| Shifter reference FM amount | RoundBlackKnob | −1…+1 bipolar | 0 | On |
| Balanced reference source | CKSS switch | 0 Internal, 1 External | 0 Internal | **Off** |
| Balanced reference frequency | RoundBlackKnob, normalised 0–1 | 0–1000 Hz, same mapping | 110 Hz (v≈0.677) | On |
| Balanced reference CV attenuverter | RoundBlackKnob | −1…+1 | +1 | On |
| Modulation amount | RoundBlackKnob | 0…1 | 0 | On |
| Modulation CV attenuverter | RoundBlackKnob | −1…+1 | +1 | On |

Names (exact): "Frequency shifter reference source", "Frequency shifter reference frequency", "Frequency shifter reference CV attenuverter", "Frequency shifter reference FM amount", "Balanced modulator reference source", "Balanced modulator reference frequency", "Balanced modulator reference CV attenuverter", "Modulation amount", "Modulation CV attenuverter".

## 6. Ports (IDs are build contract)

Inputs in tab order: Shifter Signal 0, Shifter Reference (external) 1, Shifter Reference CV 2, Shifter Reference FM 3, Balanced Carrier 4, Balanced Modulator 5, Balanced Reference CV 6, Modulation CV 7. `INPUTS_LEN = 8`.
Outputs: Up Shifted 1 = 0, Up Shifted 2 = 1, Down Shifted 1 = 2, Down Shifted 2 = 3, Variable 1 = 4, Variable 2 = 5, Ring 1 = 6, Ring 2 = 7. `OUTPUTS_LEN = 8`.

Names (exact): "Frequency shifter signal input", "Frequency shifter reference input", "Frequency shifter reference CV input", "Frequency shifter reference FM input", "Balanced modulator carrier input", "Balanced modulator modulator input", "Balanced modulator reference CV input", "Modulation CV input", "Up shifted output 1", "Up shifted output 2", "Down shifted output 1", "Down shifted output 2", "Variable output 1", "Variable output 2", "Ring output 1", "Ring output 2".

## 7. Reference oscillators and effective frequency displays

- Each section has its **own** internal reference oscillator (locked). Knob mapping is `t = exp(v·ln(1001)) − 1` Hz over normalised v (0 Hz at v=0, logarithmic-style fine control at low frequencies — clone mapping locked with the CV model below). Inverse: `v = ln(t+1)/ln(1001)`.
- **Shifter effective frequency:** `clamp(baseHz + refCvAtten×clamp(refCv/10,−1,1)×1000 + fmAmount×clamp(fmAudio/10,−1,1)×1000, 0, 1000)`. CV/FM inputs affect the internal oscillator only; with Reference Source = External they have no effect.
- **Balanced effective frequency:** same formula without the FM term, for its internal oscillator only.
- Custom quantity for both frequency knobs: display speaks effective Hz (snapshot updated per sample) while the relevant CV (or FM, shifter) input is connected, else base Hz; format `%.3g Hz` with 0 shown as "0 Hz". `setDisplayValue(hz)` sets the base knob via the inverse mapping, clamped 0–1000.
- **External reference paths:** with Source = External, the shifter derives its quadrature pair from the external signal: `cosRef = clamp(ext/5, −1.5, 1.5)`, `sinRef` = the same Hilbert approximation (§8) applied to `ext/5`. For a sine external reference this is an exact quadrature pair. The balanced modulator with Source = External uses `modNorm = clamp(modulatorAudio/5, −2, 2)` directly (§10).
- Amount quantity display (§10): percent plus zone name from the effective snapshot.

## 8. Frequency shifter DSP (locked approach)

- Sanitise all audio inputs (non-finite → 0) and clamp the shifter signal input to ±10 V before processing.
- **Side-path guard (locked):** the quadrature side path first passes through a one-pole highpass at 15 Hz. The direct path is untouched.
- **Hilbert approximation:** a six-stage allpass chain (Orfanidis-style coefficients computed for the runtime sample rate in code, or fixed coefficients designed at 48 kHz with the design documented in code — choose one at build time and record it; accuracy target is a 90° shift within a few degrees from 20 Hz to 20 kHz). Implement in `src/FrequencyShifter.hpp`, Rack-free and standalone-testable.
- **Carrier:** internal phase advances at the effective reference frequency; `cosC = cos(2π·phase)`, `sinC = sin(2π·phase)`.
- **Combine:** with `x` = direct signal and `h` = Hilbert-shifted side-path signal, the two products are summed for one direction and subtracted for the other. Sign assignment is fixed by the acceptance test (§12): the output labelled Up must measure at input-frequency + reference, Down at input-frequency − reference. At reference 0 Hz with the internal carrier at phase 0, both outputs reproduce the direct signal (above the guard frequency).
- Doubled outputs carry identical samples; no extra DSP per duplicate.

## 9. Defaults, reset, randomize

- New module: both sources Internal; shifter reference 0 Hz (dry pass-through); shifter CV attenuverter +100%, FM amount 0; balanced reference 110 Hz, its CV attenuverter +100%; Modulation Amount 0 (clean), its CV attenuverter +100%.
- `onReset`: Rack restores parameter defaults; module clears all Hilbert/allpass states, side-path highpass state, and both carrier phases to 0. Outputs read from cleared state next sample; no bursts are intentionally emitted.
- Randomize: continuous knobs (frequencies, attenuverters, FM amount, Modulation Amount) randomize; both source switches do not (`randomizeEnabled=false`).

## 10. Balanced modulator DSP (locked sweep)

- Carrier sanitised and clamped ±10 V. Modulator normalised: internal source → `sin(2π·balancedPhase)` ∈ [−1,1]; external source → `clamp(modIn/5, −2, 2)`.
- Effective amount `a = clamp(amountKnob + amountAtten × clamp(amountCv/10,−1,1), 0, 1)`, snapshot for display: zone "Clean signal" at a ≤ 0.001, "Ring modulation" at a ≥ 0.999, else "Amplitude modulation", display string includes the rounded percent.
- Variable output: `(1 − a) × carrier + a × (carrier × modNorm)`. Ring output: `carrier × modNorm`. Both clamped to ±10 V at the outputs; duplicates identical.

## 11. Factory presets (four, locked set)

Files in `presets/SGS309/*.vcvpreset`. Common: both sources Internal, all attenuverters +100%, FM amount 0, unless stated.

| Preset | Shifter | Balanced modulator |
|---|---|---|
| Gentle Shift | Reference 5 Hz | Amount 0% (clean) |
| Metallic Shift | Reference 350 Hz | Amount 0% (clean) |
| Classic Ring | Reference 0 Hz | Amount 100%, Reference 110 Hz |
| Combined | Reference 250 Hz | Amount 70%, Reference 110 Hz |

## 12. Package file structure and verification (build contract)

```
SGS309/
  Makefile
  plugin.json               (slug SGS309, name "SGS 309", brand Warrior Audio Labs, version 2.0.0, GPL-3.0-or-later)
  src/plugin.cpp
  src/SGS309.cpp            (module + widget per §§2–10)
  src/FrequencyShifter.hpp  (Rack-free Hilbert shifter + guarded side path)
  res/SGS309.svg            (420×380 panel per §2)
  presets/SGS309/*.vcvpreset (four files per §11)
```

Per `docs/Build-Checklist.md`, plus SGS 309-specific tests (standalone harness at 44.1 kHz and 48 kHz):

1. Sine test (acceptance): 440 Hz sine in, internal reference 100 Hz → Up outputs peak at 540 Hz, Down at 340 Hz (Goertzel/FFT dominant-bin check), carrier-frequency leakage at 440 Hz at least 20 dB below the shifted component in the 100 Hz–10 kHz input range.
2. Harmonic test: a harmonic complex input produces inharmonic shifted partials (components at n·f0 ± 100 Hz), confirming frequency shifting rather than pitch shifting.
3. Reference 0 Hz: both shifted outputs reproduce the input above the 15 Hz guard (440 Hz test within ±0.5 dB).
4. External reference: a 100 Hz sine into Reference Input with Source = External produces the same 540/340 Hz results.
5. Balanced modulator: Amount 0 → output equals carrier; Amount 100% → carrier fundamental suppressed with a sine modulator (ring product spectrum at sum/difference frequencies); Amount 50% → AM sidebands at carrier ± modulator.
6. Effective frequency: base 100 Hz + 5 V CV at +100% attenuator displays and measures 600 Hz; negative FM amount inverts deviation direction; clamp at 0 and 1000 Hz holds.
7. Static: 9 params / 8 inputs / 8 outputs once each in §4 order; no duplicate names; widgets inside 420×380.
8. Compile clean + `-Wall -Wextra` syntax clean. Owner VoiceOver/ear test at build-cycle end.

## 13. Clone decisions and deviations summary

- Hilbert allpass approximation and 15 Hz side-path guard (§8); exact coefficient strategy chosen at build time and documented in code.
- Doubled outputs on all three results are labelled clone additions following the Eurorack 285t practice; the 200e original provides single outputs.
- Reference knob mapping `1001^v − 1` and effective-frequency displays (§7) are clone choices realising the documented 0–1000 Hz range.
- Balanced modulator reference default of 110 Hz (§9) is a clone choice; the documented shifter default of 0 Hz is retained.
- No polyphony mode; no MIDI or preset-bus behaviour. Pitch-related ports: none (this is an audio processor; no V/oct inputs exist on this module).

## 14. Acceptance criteria

Complete when implemented exactly as above, Build Checklist Gates 1–8 pass (including the §12 sine acceptance test), the four presets load and fully determine the documented sounds, packaging/installation is hash-verified on go-ahead, and the plain-English completion report is delivered with owner runtime testing pending at build-cycle end.
