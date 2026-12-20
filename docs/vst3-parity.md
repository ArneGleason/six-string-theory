# macOS parity checks after b7ba533

The user reported that Bitwig Studio 6 found b7ba533, opened the original editor, ran a loop with live visuals and played a note from the on-screen keyboard. That was a smoke test. The user also heard a temporary +12-semitone ramp with both MPE switches enabled and restored the original curve. This establishes audible pitch motion only. Simultaneous-note isolation and the actual Bitwig routing remain unverified. The work below used a separate build on the Apple M5 Max and did not open Bitwig, modify the scanned bundle, request keyboard focus or use an audio device.

## Reproduce in isolation

Use the existing tools in the [build guide](vst3.md). These commands include the optional windowless editor test. No plug-in installation or DAW scan is required.

```sh
cmake -S . -B build/isolated -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH="$HOME/code/JUCE" -DSST_UI_PROBE=ON
cmake --build build/isolated --parallel 2
ctest --test-dir build/isolated --output-on-failure
node --test --test-concurrency=1 "test/*.mjs"
bundle="$PWD/build/isolated/SixStringTheory_artefacts/Release/VST3/Six String Theory.vst3"
codesign --verify --deep --strict "$bundle"
node native/performance.mjs build/isolated/PerformanceTests
build/isolated/Smoke_artefacts/Release/Smoke "$bundle" --bench build/isolated/audio.raw
```

The editor test requires a macOS GUI session and WebKit. It attaches the real VST3 editor to a detached NSView and checks that the WKWebView has no window. The separate interactive probe and its `--check` option do open a window.

## Numerical comparisons

[All 18 results](measurements/extended-parity.csv) compare the C++ engine directly to the browser model under Node. Each runs 3,000 stereo blocks of 128 samples in each initial quality mode. Relative RMS error is 10 log10 of summed squared error divided by browser signal energy. More negative values indicate closer agreement. The baseline used the same fixtures before the corrections. The last CSV column sums squared output from zero-based block 875 onward, including held sound in the longer performances.

| Fixture | Before, Full / Economy | Current, Full / Economy |
| --- | ---: | ---: |
| Wire Bloom | −137.68 / −137.69 dB | −137.68 / −137.69 dB |
| Six Bridges | −101.92 / −101.92 dB | −101.92 / −101.92 dB |
| Everything Moves | −62.54 / −62.55 dB | −62.54 / −62.55 dB |
| Re-picks with quality switch | −11.94 / −12.00 dB | −131.61 / −131.61 dB |
| Four fixed rooms | −26.03 to −25.41 dB | −129.79 to −126.29 dB |
| Room transitions | −25.46 / −25.44 dB | −144.34 / −144.32 dB |

- The 48 kHz sustain cases hold six E-major notes for six seconds and allow two seconds for release. The re-pick case repeats at 0.64, 1.28 and 1.92 seconds, switching quality at 1.28 seconds. Common modes now survive the switch. A bounded forward render of the outgoing pickup replaces the previous ramp from a constant sample.
- The four wet renders start at 65% with two seconds of input and six seconds for release. Silent setup now starts at the selected mix. A separate 44.1 kHz render switches Studio → Large Hall → Booth → Dry during the chord. New rooms start on the next slice after the old room fades out.
- The test requires error below −90 dB except for Everything Moves, which has a −55 dB guard. The modulation residual on that preset remains unresolved. The [one-second factory sweep](measurements/parity.csv) through the actual VST3 still passes all 110 cases with identical reported metrics. These finite tests cannot establish perceptual equivalence, stability for indefinite feedback or parity for arbitrary scores.

## Host and editor regressions

- The JUCE host loads the VST3 and changes between 44.1, 48 and 96 kHz. It checks sustain, pedal release and panic with block lengths from 1 to 512, alongside the existing note-offset and fresh-instance state tests.
- A separate latest-edit buffer carries temporary tour patches and room settings. Section and run identifiers reject late changes. Tests cover a start and edit in one block, section advance, stale runs, the 40% Space ceiling and restoring the original sound and room. The first attack uses same-block edits. A project saved during a tour retains the global per-note range, original player patch, bank and room. The windowless editor confirms that a Force edit reaches a pinned note and expires on stop. Manual damper timing edits follow a ringing string while modulated timings latch at contact.
- Banks uses native asynchronous file pickers on macOS. The test intercepts export before the picker, writes the real encoded bank to a temporary JSON file, reads it back and imports it through the page. It checks UTF-8 names, duplicate merging, conflict renaming, malformed input, state restore and playback. It also checks editor close and reopen with host MIDI sounding. File I/O and JSON stay outside the processing callback. The bank file limit is 4 MiB. The editor also checks the size of the merged, formatted bank before saving.
- The model allocation check covered ordinary C++ allocations after preparation. AddressSanitizer and UndefinedBehaviorSanitizer were also run on the model and extended render tests. These checks do not instrument the entire host or guarantee real-time behavior.

## Runtime cost

[24 callback cases](measurements/extended-callback.csv) use the [original offline workload](vst3-performance.md) on one Mac. Separate low-priority runs used the same host with b7ba533, the corrected engine, then cached loss and feedback coefficients. For 128 frames the current Full means were 13.99–25.30 µs and Economy means were 9.07–21.26 µs. Wire Bloom Economy was slightly higher than its baseline of 8.89 µs. No observed callback missed its deadline. These are individual runs under normal system load, with scheduling noise. The tests cannot predict DAW capacity or performance on other machines.

The final review removed an Engine temporary by reconstructing the object in its existing storage. Apple Clang arm64 Release disassembly showed the local stack frame of `Bridge::consume` drop from 40,048 to 192 bytes including saved registers. This excludes callees. In a separate review run after this change the 128-frame means were 14.51–25.49 µs Full and 7.83–21.39 µs Economy with no deadline misses in 24 cases. All six captured renders matched the cached corrections byte for byte. Timing variation prevents attributing a speedup to this change.

The cache produced byte-identical output to the uncached corrections for the six 128-frame captures. Compared with b7ba533 the changed re-pick transitions produced residuals from −36.33 to −27.59 dB with a maximum absolute sample change of 0.2221 or less. This is a deliberate sound correction. No controlled listening test was performed. The history in the earlier performance report describes a different comparison.

## Per-note pitch

The host and instrument have independent switches. [Bitwig’s plug-in inspector](https://www.bitwig.com/userguide/latest/the_unified_modulation_system/) offers Use MPE and PB range. Six String Theory opens in MIDI mode. In **MPE / MIDI CTRL**, choose **MPE** and set **Per note** to the same range as the host, from ±1 through ±48 semitones. Channel 1 remains global. Use a distinct member channel from 2–16 for each note. The total pitch shift is clamped at ±48. The global wheel's Up, Down, Spread and Whammy settings do not select the member range.

Run `ctest --test-dir build/isolated -V -R 'mpe_pitch|background_editor'` after building as above. The [render results](measurements/mpe-pitch.csv) come from the VST3 loaded in the JUCE host, with Wire Bloom, 48 kHz and 128-frame blocks. Both the previous b7ba533 bundle and the corrected isolated bundle gave the same results at the default range. The probe sends channel pitch wheels via the VST3 MIDI controller mapping. It measures the two audio fundamentals using Hann-windowed spectral peaks. It does not read the processor's internal pitch, capture the user's Melody instance or exercise native VST3 Note Expression tuning events. The JUCE 8.0.12 conversion in juce_VST3Common.h ignores those distinct event types.

- A +0.49 semitone target gives 84 positive wheel steps at ±48 (8192 → 8276, +49.225 cents after quantization). Over a 224 ms ramp the moving spectrum peaked near +23.47 cents. After 128 ms settling, a 400 ms window measured +49.24 cents on E4 and +0.01 cent on the held B3. Pitch glide is about 8 ms. The moving-window peak summarizes the ramp and is not an instantaneous pitch.
- Channel 16 subsequently fell an octave while channel 2 stayed bent. Both ±48 endpoints, return to center, channel 1 and MIDI mode are regression tested in Full and Economy. Settled tolerance is 0.5 cent. In MIDI mode this patch uses global Up of six semitones with 35% spread, so the same small bend moves both strings by about six cents.
- The detached editor test sets ±1 and ±12, changes Sound from the host and reloads state. Previously a Sound change reset the engine to ±48 while the UI still showed ±12. The 84-step test jumped from 12.31 to 49.22 cents. It now stays at 12.31 cents through both operations. The controller range travels with the instance. The MPE toggle retains its parameter ID.

The Bitwig project and its MIDI stream have not been inspected. A useful later check in a disposable project is a sustained two-note chord with one +12 semitone curve and one flat curve. Check the individual fretboard cents readouts as well as audio. The global wheel can remain centered during independent bends.

## Remaining manual checks

When a separate Bitwig test session is available, use a disposable project and one build at a time. Check JSON picker cancel, overwrite and permission errors, saving and reopening a project with multiple distinct banks, host automation during a tour, keyboard focus, audio-device changes and offline bounce against live playback. Check physical MPE, long feedback and continuous edits by ear. The windowless tests do not exercise visible rendering, native panels, DAW sandboxing or Bitwig project persistence. See the [Windows x64 notes](vst3.md#windows-x64) for the separate PC test results.
