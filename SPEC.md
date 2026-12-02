# Simple Plate - Specification v1.0 (Confirmed)

Status: Confirmed by user on 2026-12-02 ("recommended plan"). Not yet built.
Date: 2026-12-02

## 1. Basic Information
- Name: Simple Plate
- Type: Plate reverb effect (EMT 140 type). The product name does not use
  "EMT" (trademark); EMT 140 is the sonic model only.
- Vendor: keiso (internal metadata only. GUI shows the plugin name only)
- Manufacturer code: Keis (unchanged) / Plugin code: SPlt
- Formats: VST3 / AU / Standalone, JUCE 8.0.10, GitHub Actions
- Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or later, fixed in
  both CMakeLists.txt (before project()) and the workflow; verified with
  vtool after the build. An empty/unparseable vtool result counts as
  unverified, not passed.
- Universal binary (do not switch to Intel-only)
- Bundle ID (proposed): com.keiso.simpleplate
- Version display: small version label in the bottom-right corner of the
  GUI, taken from the project version definition (no hard-coded copy)

## 2. What is modelled from the EMT 140
- A steel plate of about 2 m x 1 m, suspended on springs, driven by an
  input transducer and picked up by two pickups.
- Reverb density is high from the very start. There is no hall-style split
  into distinct early reflections followed by a late tail.
- Decay time on the hardware is set by felt damper pads moving toward or
  away from the plate (about 0.8 to 5 seconds). This is reproduced by the
  single main Decay knob.
- Target character: bright and metallic but not harsh; sits forward on
  vocals and snare. A large-hall sense of space is NOT a goal.

## 3. DSP
- Algorithm: Dattorro-type plate reverb (input diffusion allpasses plus a
  cross-coupled feedback tank), a proven design for plate sounds.
- Tank lowpass controls high-frequency decay, linked to Decay so that
  longer decays darken naturally and shorter decays stay tighter/brighter,
  like the hardware.
- Modulation: no user knob (the hardware has none). Internally only a very
  small amount, below the threshold of audible pitch movement.
- Input mono is spread to both channels; stereo in / stereo out.
- Sample rates: 44.1 kHz to 192 kHz (coefficients recomputed per rate)
- Latency: 0 samples. Tail length reported to the host follows Decay.
- Denormal protection included.
- ON/OFF: about 40 ms crossfade, DSP keeps running while bypassed
  (common rule for all keiso plugins).

## 4. Parameters
| Parameter  | Range              | Default | Notes |
|------------|--------------------|---------|-------|
| Pre-Delay  | 0-200 ms           | 20 ms   | |
| Decay      | 0.3-6.0 s (log)    | 2.0 s   | Main control, damper-pad equivalent |
| Damping    | 2-16 kHz equiv.    | 8 kHz   | High-frequency decay amount |
| Low Cut    | 20-500 Hz          | 80 Hz   | Input side, prevents muddiness |
| High Cut   | 4-20 kHz           | 18 kHz  | |
| Bass Decay | 0.5-1.5 x          | 1.0 x   | Low-frequency decay multiplier |
| Width      | 0-100 %            | 100 %   | |
| Mix        | 0-100 %            | 30 %    | 100 % assumed for send use |
| Output     | -24 to +12 dB      | 0 dB    | |
| ON/OFF     | -                  | ON      | 40 ms crossfade |

Not in v1.0 (revisit in v1.1 or later if wanted):
Freeze, Size knob (the hardware plate size is fixed), Gate, Ducking,
additional EQ bands.

## 5. Presets (applied only on selection)
- Init: the defaults above
- Vocal Plate: Decay 2.4 s / Pre-Delay 35 ms / Damping 9 kHz
- Snare Plate: Decay 1.4 s / Pre-Delay 5 ms / Damping 12 kHz
- Long Plate: Decay 4.5 s / Pre-Delay 50 ms / Damping 6 kHz
- Dark Vintage: Decay 2.8 s / High Cut 8 kHz / Damping 4 kHz

## 6. GUI
- Title: "Simple Plate" only (no developer name in the GUI)
- Layout: large Decay knob on the upper row; Pre-Delay / Damping /
  Bass Decay / Low Cut / High Cut on the lower row; Mix / Output / Width
  and ON/OFF on the right
- Version label: small, bottom-right, from the project version definition
- Size (proposed): about 640 x 360 px. Verify before delivery that no
  knob row or label overflows the window.

## 7. Confirmed decisions (2026-12-02)
1. Name is Simple Plate.
2. Modulation has no knob; internal amount stays minimal.
3. No Freeze and no Size in v1.0.
4. Presets are the five listed above.

## 8. Verification before delivery
- Linux local build first (VST3 / Standalone) as a code check only.
- Mac build on GitHub Actions; if the arm64 runner fails to start, switch
  to macos-15-intel instead of re-queueing the same runner.
- vtool minos reported separately for Intel and Apple Silicon.
- Artifact confirmed to contain VST3 and AU before delivery.
- DAW check by the user (load, sound, Decay/Damping behaviour, ON/OFF
  click check) is still required after delivery; do not call the plugin
  finished before that confirmation.
