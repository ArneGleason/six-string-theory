# VST3 performance and audio comparisons

These are historical results through b7ba533. The “final” build and sample comparisons below predate the pickup and room corrections. See [current parity tests and callback timings](vst3-parity.md).

Measured on this Apple M5 Max, arm64, Darwin 25.6.0, Release, Apple Clang 21 and JUCE 8.0.12. One plug-in instance. The results describe this machine and these workloads. They cannot predict a low-powered machine's capacity.

## Audio callback

The JUCE host loaded the VST3 bundle. Each test requested 48 kHz stereo, warmed up for about a second and rendered about ten seconds as fast as possible. A six-note E major chord at velocity 100 was released and re-attacked every 24,064 frames. The strummed patch staggers attacks. Times include the host wrapper call, MIDI delivery and synthesis. Input preparation, output checking and capture writes were outside the timer.

At 128 frames each block has **2,667 µs**. Times below are µs per block. The percentage is mean wall time divided by the block duration. It is a single-stream deadline fraction, distinct from total process CPU usage.

| Sound | Mode | Baseline mean | Optimized mean | Final mean | Final p99 | Final deadline share |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Wire Bloom | Full | 26.45 | 13.97 | 14.27 | 19.25 | 0.54% |
| Wire Bloom | Economy | 15.14 | 8.51 | 8.68 | 10.92 | 0.33% |
| Six Bridges | Full | 51.14 | 24.95 | 25.07 | 32.92 | 0.94% |
| Six Bridges | Economy | 37.28 | 21.22 | 21.33 | 26.96 | 0.80% |
| Everything Moves | Full | 37.79 | 26.18 | 26.15 | 34.63 | 0.98% |
| Everything Moves | Economy | 27.11 | 20.16 | 20.16 | 24.79 | 0.76% |

[Baseline](measurements/before.csv), [matched optimization pass](measurements/after.csv) and [final bundle](measurements/final.csv) include 64, 128, 256 and 512 frames, maxima and deadline overruns. The baseline and optimized builds used the same corrected strum and glide behavior. The final run includes the editor bridge, room and score code, with editor closed, Space dry and built-in scores stopped. No measured callback exceeded its block duration. The highest final mean share was 1.24% at 64 frames on Everything Moves. These single runs include scheduling noise. They do not simulate a loaded DAW or count device underruns.

### What changed

An isolated 128-frame test on six Full strings measured roughly 5 µs preparing coefficients, 20 µs rotating oscillators and reading pickups, and another 22 µs for six bridges and plates. Independent eight-lane sums, fixed loop sizes, folding side weights into pickup coefficients, caching unchanged tuning and plate geometry, and shorter plate dot-product dependencies brought the oscillator and plate loops to roughly 11 and 13 µs in development tests. No fast-math option or lower-precision oscillator state was needed.

The processor uses six preallocated voices, a bounded fingering search, fixed pending events and buffers prepared before processing. It reads parameter values, exchanges the latest complete patch through three preallocated slots and consumes a bounded event FIFO. This keeps long edits during host suspension from displacing note-offs. The audio thread sees the latest patch at the block boundary before queued events. Project restore invalidates older events. Event overflow stops playback and silences voices defensively. Editor state, strings, JSON, drawing and WebKit calls stay off the render thread. A single requested frame holds a copy of native state until the editor consumes it. The callback never waits for a reader. Idle instruments skip modal rendering. A held note can still consume CPU after its signal becomes very quiet.

The model test counted zero ordinary C++ new/new[] calls inside the tested DSP paths after room preparation. This does not instrument malloc, aligned allocations, host code or JUCE internals. The VST wrapper's MIDI buffer can grow under unusually large bursts. No hard real-time guarantee is implied.

### Sound checks

- Comparing baseline to final at 128 frames changed **two of 5,760,000 float samples**. Both occurred on Everything Moves, one in each mode. Peak absolute difference was 1.86 × 10⁻⁹, worst per-render RMS residual −211.71 dB relative to the reference. Wire Bloom and Six Bridges were identical in these captures. The optimized and final captures also matched byte for byte. See [sample comparisons](measurements/null.txt).
- Full runs 32 main partials plus 13 partners per string. Economy runs 16 plus seven. Economy saved 15–39% of the final 128-frame mean time depending on the patch. Plate work remains. Removing upper modes can change brightness, transients and beating. Relative RMS differences between modes were −25.39 dB on Wire Bloom, −29.35 dB on Six Bridges and −21.67 dB on Everything Moves.
- The [browser comparison](measurements/parity.csv) is a separate test. At 48 kHz, 128 frames, output 75%, a one-second stereo E major chord was released at frame 36,096. All 110 renders were finite and non-silent. 100 had relative RMS error below −100 dB. The largest was −60.83 dB on Bent Antenna in Economy. Other larger residuals occurred on Tide Pool, Everything Moves, Across the Neck and String Choir. The test uses the actual JS model under Node, without browser device mixing. No controlled listening or perceptual equivalence test was performed.

## Editor cost

The macOS editor preserves the original HTML/CSS layout, SVG dial markings, five animated 2D dial canvases, motion and partials views, fretboard and plate mounts. It loads an embedded page through JUCE's local resource provider. The 200 × 200 dial buffers add a fine bright core to the existing colored traces. A visual frame is driven by measured string and plate state, with local redraws on edits. The lesson worker renders its own illustrations. Playback uses the native processor. The editor requires no Web Audio device.

EditorProbe loaded the actual VST3 in separate runs [before](measurements/editor-before.txt) and [after](measurements/editor.txt) the rendering changes. This pair preceded a final fix for global controls during tours and local preview repainting on edits. Neither path was part of the measured workload. The audio table above uses the final bundle. The 926 × 972 editor was visible at 2× scale. Each phase settled for 1.5 seconds before a five-second CPU sample. Only the playback phases processed audio. They used Wire Bloom, six notes retriggered every 188 blocks at 48 kHz and 128 frames, paced for seven seconds on a thread without special audio priority. The callback timings cover the entire playback interval.

| Phase | Helper CPU before → after | Host CPU before → after | Host footprint after | Callback mean / p99 after |
| --- | ---: | ---: | ---: | ---: |
| Closed | 0.00% → 0.00% | 0.61% → 0.54% | 9.9 MiB | — |
| Open idle | 0.20% → 0.40% | 5.14% → 4.44% | 57.7 MiB | — |
| Output moving | 29.30% → 5.57% | 6.69% → 7.85% | 57.5 MiB | — |
| Playing Full | 30.65% → 25.31% | 8.24% → 8.47% | 57.5 MiB | 33.78 / 81.67 µs |
| Playing Economy | 16.55% → 15.35% | 8.07% → 7.88% | 57.5 MiB | 29.82 / 68.17 µs |
| Closed again | — → — | 1.26% → 1.23% | 57.3 MiB | — |

Full helper CPU fell by 5.34 percentage points and Economy by 1.20. Output automation fell by 23.73 points while host CPU increased by 1.16. The Output tests sent 149 and 148 changes respectively. No memory savings were established. During Full the GPU process RSS went from 88.7 to 92.4 MiB and WebContent from 71.0 to 72.2 MiB.

WebKit's GPU process accounted for most of the extra CPU. In exploratory Full runs, suppressing fretboard and text updates left about 24% helper CPU. Also skipping the dial visuals brought it to about 8%. Removing strokes or glows alone helped little. The review build separates dial backgrounds, rims and reflections from changing traces, clips the circular image inside the canvas and finishes drawing one dial before starting another. CSS containment bounds invalidation on the canvases and Output slider. The latter was costly even with no animation callbacks. Redundant host control writes were also reduced. No visualizer or glow was removed. The slider reserves 18 pixels vertically for its native thumb.

Full delivered 179 → 178 animation calls and 178 → 178 dial updates. Economy delivered 94 → 94 animation calls and 47 → 47 dial updates. These seven-second JavaScript counts do not measure screen presentation. The 30/15 Hz telemetry targets and 32/80 ms dial gates were unchanged.

CPU is a percentage of one core. Host numbers include the event loop. Helper numbers use ps CPU time deltas for newly appearing WebKit processes, attributed by launch time. A dash means unavailable, including when helpers exited during sampling. RSS includes shared pages and cannot be added to host physical footprint. Nothing here measures GPU utilization. This was a single matched pair, subject to scheduling and helper process noise. Small differences may be noise. The paced and offline runs cannot isolate the effect of the editor on audio timing.

The [interim generic JUCE editor](measurements/editor-generic.txt) measured 4.32% idle host CPU and 40.1 MiB footprint. During two moving-control windows it reached 231 and 215 MiB and then settled at 41.3 MiB. That editor lacked the visual feedback. A hand-drawn JUCE port could avoid WebKit helpers while retaining the design, but would require recreating canvas graphics, layout, focus, accessibility and pointer handling. Its cost has not been measured. The current WebKit route trades memory and drawing CPU for reuse of the actual interaction code. Economy halves the snapshot target. Closing unused windows stops recurring display work.

## Repeat locally

From the project root after the [build](vst3.md), use the following commands. Keep the app visible for the optional window test. The probe opens a temporary host window without installing the plug-in.

```sh
bundle="$PWD/build/SixStringTheory_artefacts/Release/VST3/Six String Theory.vst3"
host=build/Smoke_artefacts/Release/Smoke
"$host" "$bundle" --bench build/current.raw > build/current.csv
node native/parity.mjs "$host" "$bundle" > build/current-parity.csv
# Compare two separately captured runs, each in the same preset order.
node native/compare.mjs build/ref.raw build/current.raw

cmake -S . -B build -DSST_UI_PROBE=ON
cmake --build build --target EditorProbe --parallel 8
probe=build/EditorProbe_artefacts/Release/EditorProbe
"$probe" "$bundle" --check
node native/editor-metrics.mjs "$probe" "$bundle"
```

The reference file must come from an earlier benchmark invocation. This Mac's original unoptimized capture is in ignored build/ref.raw. The historical CSVs and comparison results are retained for review. The probe's check mode saves build/live.png and logs live string count, changed dial images, state recall and audition output.
