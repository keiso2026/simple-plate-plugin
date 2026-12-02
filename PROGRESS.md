# Simple Plate - progress notes

- 2026-12-02: v1.0.0 project created at ~/workspace/vst-simple-plate/
  - Vendor keiso, manufacturer Keis, plugin code SPlt, bundle ID com.keiso.simpleplate, JUCE 8.0.10
  - Spec confirmed by user the same day; spec kept in SPEC.md.
  - DSP: Dattorro-type plate (original implementation from J. Dattorro, "Effect Design, Part 1: Reverberator and Other Filters", JAES 45(9), 1997; citation in Source/DattorroPlate.h and README). Parameters, presets, GUI per SPEC.md.
  - CMAKE_OSX_DEPLOYMENT_TARGET 10.13 in CMakeLists (before project()) and in the workflow configure step; runner macos-15-intel; workflow .github/workflows/build-mac.yml with a strict vtool minos check (FAILS if a value is empty/unparseable; parses LC_BUILD_VERSION "minos" and LC_VERSION_MIN_MACOSX "version"; Intel limit 10.13, arm64 limit 11.0), artifact name SimplePlate-macOS.
  - README carries the EMT trademark disclaimer (original work inspired by the EMT 140; not affiliated with or endorsed by EMT) and no VST logo is used anywhere.
- 2026-12-02: LICENSE election recorded - the user chose **AGPLv3 for ALL his plugin repositories**, including Simple Plate (this resolves the earlier "pending" note).
  - The full official AGPL-3.0 text was added verbatim (unmodified) as LICENSE at the project root.
  - README's Licence section now states: the project is licensed under AGPL-3.0; it uses JUCE 8 under its AGPLv3 open-source licence; the corresponding source is this repository.
  - Note for the other plugin repos (TrialGain / TrialSynth / Simple Exciter / Simple Haas / Simple FM Synth / Simple Additive Synth): the same AGPLv3 election applies to them per the user's decision, but adding LICENSE files there is outside this task.
- 2026-12-02: Local Linux build completed and verified.
  - `cmake --build build` (Release, tests ON in cache) succeeded with no
    errors: VST3 ("Simple Plate.vst3", .so 4.9 MB), Standalone
    ("Simple Plate", 5.6 MB) and the SimplePlateTest harness all built.
    This is a code check only; it does not prove the macOS build.
  - DSP sanity test (impulse at 48 kHz, Mix 100%, Pre-Delay 0): ALL
    11 checks PASSED. Measured -60 dB tail times (from peak window RMS):
    Decay 0.5 s -> 1.10 s, Decay 2.0 s -> 2.10 s, Decay 4.0 s -> 3.85 s
    (monotonic with Decay; the 0.5 s setting measures long because the
    test measures from the peak 50 ms window RMS while the plate is
    still building density - sanity range, not a lab RT60 measurement).
    Wet peak 0.021 at all settings (bounded, no runaway feedback), all
    samples finite (no NaN/inf). Bypass: peak 1.000, tail 0.05 s
    (dry impulse at unity, no reverb tail).
  - Stereo decorrelation: the original test used an absolute diff-RMS
    threshold (0.001 over the whole 10 s render, mostly silence) and
    failed at 0.0006. A direct measurement of DattorroPlate over the
    tail region gives L/R correlation = -0.000 and diff RMS = 1.41 x
    channel RMS - exactly the value for uncorrelated equal-power
    channels, so the DSP was correct and the test threshold was
    mis-calibrated. Test/TestMain.cpp now judges decorrelation
    relatively (diff RMS > 0.5 x output RMS; measured ratio 1.41).
    No plugin DSP code was changed.
  - GUI layout verified arithmetically against PluginEditor.cpp
    (window 640x360, padding 16 -> content 608x328, y 16..344):
    title 30 + gap 6 + preset row 28 + gap 10 + row A 150 + gap 6 +
    row B 98 = 328 exactly. Row A: Decay column 200 + gap 12 +
    3 x 132 = 608 exactly. Row B: 5 x 121 = 605 <= 608. Rotary areas
    fit their text boxes (row A 130-20=110 high, row B 80-16=64 high,
    both below the column widths). Version label sits at y 344..358,
    below the content area (ends 344), so it cannot overlap a knob.
    No overflow found.
  - Workflow .github/workflows/build-mac.yml parses as YAML
    (runner macos-15-intel) and contains the strict vtool step:
    empty/unparseable minos sets fail=1, no binaries found sets
    fail=1, limits Intel 10.13 / arm64 11.0, step exits with $fail.
    Deployment target 10.13 confirmed in both CMakeLists.txt
    (before project()) and the workflow configure step.
- GitHub upload set for the new repo keiso2026/simple-plate-plugin
  (repo path = local path below; everything else, including build/,
  configure.log, build.log and build-test.log, is excluded):
  - LICENSE
  - README.md
  - SPEC.md
  - PROGRESS.md
  - CMakeLists.txt
  - .gitignore
  - Source/DattorroPlate.h
  - Source/PluginProcessor.h
  - Source/PluginProcessor.cpp
  - Source/PluginEditor.h
  - Source/PluginEditor.cpp
  - Test/TestMain.cpp
  - .github/workflows/build-mac.yml
- GitHub upload / Mac build: PENDING - ready for browser upload.
  The GitHub connector reports not_connected (checked 2026-12-02 via
  /opt/hatch/bin/github status), so the repo creation, file upload and
  Mac build must go through the signed-in browser route by the parent
  agent, as with the previous plugins. Local verification above is
  complete; do not treat the Mac build as done.
- DAW check by user: not yet.
