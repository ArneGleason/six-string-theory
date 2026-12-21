# Six String Theory · VST3 build notes

<img src="../docs/images/VST_Compatible_Logo_Steinberg.png" alt="VST Compatible" width="120">

VST is a registered trademark of Steinberg Media Technologies GmbH. This software is based in part on the work of the Independent JPEG Group.

This is a stereo instrument with MIDI input. For the PC build, skip to [Windows x64](#windows-x64). The following instructions cover Apple Silicon. The browser edition remains independently playable. See the [feature audit](#browser-to-vst-audit) and [current parity results](vst3-parity.md) before comparing versions.

## Full Tour preview for Apple silicon and Windows x64

The VST3 adds sixteen automatable parameters in order, **Player**, **Palm Mute**, **Contact Sounds**, **Player Mode**, **Tone**, **Pickup**, **Amp Gain**, **Room Type**, **Room Amount**, **Phaser**, **Phaser Amount**, **Delay**, **Delay Amount**, **Preset Load**, **Fret Grind** and **Groove**. It also adds **Economy** picking. The editor and host Sound control share 64 presets in ten banks. New instances start on **Electric / Porch Light**. The new order changes the meaning of Sound values saved with the 55-position development builds. Reselect the sound by name if you reopen an experiment.

**Bass** follows Electric. Choose **Bass steps** with **As written** and **Full chain**. Switch from Flatwound to Pick Bass to compare finger and pick attacks. Upright uses an unamplified pluck through a shared wooden resonator. P Bass Drive pushes a middle humbucker through the combo at 8.2 for a P-style growl. All four sound one octave below the written notes. Dry Pulse, Clipped Funk, Woodblock and Octave Engine live in Rhythm. Originals closes the factory list.

Projects saved before the pickup and tone controls open with Original pickup and Tone at 5. Projects saved before the combo open with Amp off. Projects from the combo preview recover the room from the editor snapshot. Choose **Banks → Load** to set Preset Load. It defaults to Full chain. In this mode both the editor and the host Sound control recall pickup, tone, gain, palm mute, contact level and all three effect presets and amounts. Player, Player Mode, Groove, Fret Grind, controller settings, Quality, Output, audition loop and automation offsets remain independent. Fret Grind defaults to Full. Projects that saved a setting recall it. The browser edition keeps its previous bank and scores.

All 24 audition loops on Mac and Windows follow Player and Player Mode during playback. As written restores each loop’s original performance. See [Players](player-personalities.md) for the listening test and control ranges. The browser parity check uses Full for attacks, Off for releases and zero Palm Mute to match the browser model. The build and audit below describe the earlier RC1 baseline.

## Mac release checks

The Apple silicon build passed 102 JavaScript tests and five native checks covering the VST3 host, MPE pitch, sound parity, the string model and performance parity. The separate background editor probe requires a GUI session and was excluded from this run.

An additional playback check rendered each of the six chord progressions through a loop boundary with As written and all 21 player modes. All 132 runs produced finite, audible output with no dropped notes. The extracted ZIP passed signature verification and the host and pitch checks.

## Output stage

**Banks → Load** sets what to recall when browsing or changing the host Sound parameter. Through amp preserves Phaser, Delay and Room. Sound only preserves the entire Output strip. Both choices keep existing bypass settings. See [What a sound remembers](player-personalities.md#what-a-sound-remembers).

Below the main dials, the signal follows **Pickup → Tone → Amp → Phaser → Delay → Room**. The master volume stays at the top right. Choose a preset from each effect menu and set its amount with the slider underneath. Off bypasses Phaser or Delay, and Dry bypasses Room. Older sounds start with Phaser and Delay off. Room keeps the former Space settings and host IDs.

Delay follows the host tempo for incoming notes, the selected loop’s BPM during auditions and the tempo changes in Full Tour. With no tempo it uses 120 BPM. Below 20 BPM it doubles the tempo as needed to fit the three-second buffer.

## Build locally

RC1 used [JUCE 8.0.12 plus four commits](https://github.com/juce-framework/JUCE/tree/501c07674e1ad693085a7e7c398f205c2677f5da) at `501c07674e1ad693085a7e7c398f205c2677f5da`, CMake 4.3.2, Apple Clang 21 from Command Line Tools and Node 25.8.1. Use an existing local JUCE checkout at that revision. JUCE is a separate build dependency and is omitted from the project source ZIP. Run from the project root in a fresh build directory outside host scan paths.

```sh
cmake -S . -B build-rc1 -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH="$HOME/code/JUCE" \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
  -DBUILD_TESTING=ON -DSST_UI_PROBE=ON
cmake --build build-rc1 --parallel 2
ctest --test-dir build-rc1 --output-on-failure
node --test "test/*.mjs"
bundle="$PWD/build-rc1/SixStringTheory_artefacts/Release/VST3/Six String Theory.vst3"
codesign --verify --deep --strict "$bundle"
```

The VST3 build signs the finished bundle locally after generating its module metadata. This signature is ad hoc. No Developer ID signing, notarization, installer or distribution was attempted. Keep the bundle intact. The build never copies it to a system or user plug-in directory. See the [license scope](../LICENSE-SCOPE.md) and [required notices](../NOTICE). Review the terms in the local JUCE checkout before distribution.

For a plug-in-only build use `--target SixStringTheory_VST3` on the build command. Omit JUCE_PATH for an existing JUCE CMake package. Use a fresh build directory when switching toolchains. CMake regenerates the patch and score tables and embedded page from the checked-in browser source. Node is only a build and test tool.

## Play and review

1. Add the **VST3** output folder to a host's plug-in search locations and rescan. In Bitwig Studio use Settings → Locations → Plug-in Locations. Alternatively, for hosts with fixed scan paths, copy the complete bundle to `~/Library/Audio/Plug-Ins/VST3/` when ready. Avoid duplicate copies. The user smoke-tested the earlier b7ba533 bundle in Bitwig Studio 6. The current changes have only been tested in isolation. Use a separate build directory when a host may have the original bundle loaded.
2. Add **Six String Theory** by **Arne Gleason** on an instrument track. Enable monitoring. Send MIDI 28–88 or click a fret. Try E major with 40, 47, 52, 56, 59 and 64. The plug-in opens on **Electric / Porch Light**, output 75%, Full. The browser opens on Across the Neck at 55%. Normalize these before comparing.
3. The five dial centers show contact impulses, pick positions, decaying energy, feedback drive and relative motion of paired partials. Drag a knob vertically, use Fine tune, and select a string in Motion. Try **Harmonic Touch**, **Six Currents** and **Tide Pool**. **Economy** changes mode counts on the next attack and reduces telemetry to 15 Hz. Full requests up to 30 Hz.
4. Press Play to audition a phrase or open Guide. Audio passes through the instrument's stereo buses. Hosts must keep calling the processor for on-screen notes, scores and lessons to sound. The DAW may intercept computer keyboard shortcuts. Use the host for MIDI device selection. CC1 adds vibrato, CC20 cues a stroke, CC64 sustains, CC120/123 silence and CC121 resets wheels. For per-note pitch, enable MPE in both the host and **MPE / MIDI CTRL → MPE** in the plug-in. Match **Per note** to the host PB range (default ±48). See the [measured pitch tests](vst3-parity.md#per-note-pitch).
5. Save the host project to retain instance settings. My sounds belongs to that instance. Close the editor to stop editor auditions and reduce rendering work. MIDI performance continues without the editor.

## Browser to VST audit

| Area | Implemented and checked | Limits or outstanding checks |
| --- | --- | --- |
| String model | Six physical strings, pitch and fret costs, open-string retuning, 24 frets, pluck and strike, paired modes, feedback, dampers, shared and separate plates, equal-power stereo. Tested E-major mapping, note offsets, release, low tuning, pedal, strums and member bend. | Simultaneous MIDI is grouped for the grip search. More than six inputs can be dropped. Overlapping note IDs on one channel and key are ambiguous. Re-picks continue the old pickup for one millisecond, capped at 192 frames. Faster rates and dense repeated hits require more testing. |
| Sounds | All 64 names, bank labels and order checked through the built VST. Ten banks are compiled from the JS factory. Material is represented by stiffness and loss. Patch modulation, spread, octave and upper-beat settings are included. | A factory change clears active voices. Live edits, modulation phases, body changes, automation, pinned gestures and releases need wider listening and regression coverage. Per-string spread edits and time-varying parameters can differ. |
| Audio | 128 dry chord comparisons against the JS instrument in Full and Economy. The [earlier measurements](measurements/parity.csv) cover the original 55 sounds. Stereo room code uses eight prepared delay lines. Unit checks cover stereo return, tail sleep and Dry. | The preset sweep is dry and one second long. [Longer renders](vst3-parity.md) cover selected sustains, rooms, transitions and re-picks. Complete scores, lessons and arbitrary performances have no null test. |
| Editor | Local WebKit view uses the original HTML, CSS, SVG, canvas code, fretboard, controls and bank dialogs. The macOS probe checked live chord feedback, five changing dial canvases, switching sounds, A/B copy, Force recall, a pinned note, Play and Guide. | Retina tested at one display scale. Short windows scroll. Other displays, accessibility, keyboard focus across hosts, drag gestures and file dialogs need manual checks. Bank transfer uses asynchronous native pickers for UTF-8 JSON files up to 4 MiB. A windowless test covers merge, file round trip, restore and playback. Picker presentation, cancellation and file permissions still need manual checks. No automatic migration of browser storage. |
| State | Eleven host parameters including sound, quality, output, six offsets, touch and MPE. Project state also stores editor JSON for both slots, previous sounds, edits, My sounds, phrase, room, member range and detail selection. A fresh test instance recalled all eleven parameters. Bridge tests cover 1,000 edits without a render, queue overflow, Sound automation away and back and restoring over queued notes. The editor test restored an edited A/B pair and audible force and checked that an edit preserved fractional host Output. | Host offsets are additive and independent of the on-screen base values. Parameter changes are sampled at block boundaries. The editor rounds Output for display. Most fine edits are saved as state, without individual automation lanes or host gesture recording. Active notes, wheels, transport, tails and modulation phase are transient. Only the latest edited patch overrides its host Sound index. Additional edits can replace that override. Cross-host reopening and migration from future reordered banks are unverified. |
| Transport | Native score scheduling for nine loops, 16 Full Tour sections and 11 lesson chapters. Tested loop starts, section seeks, chapter starts and guide output. | Uses internal score tempo. No DAW sync or MIDI output. Starting an audition can silence held input. The native tour uses compiled scene patches. Global Output and Quality stay live. Temporary patch and Space edits apply to the active run and section and expire at the next section. A late edit may be discarded at a boundary. Global settings are separate. Guide visuals use the browser lesson renderer and wall clock. Seeking can re-trigger a held note. Host suspension or offline playback can desynchronize the illustration. |
| MIDI and formats | Stereo float VST3, MIDI notes, pitch wheel, CCs and lower-zone bends. Full and Economy tested with irregular blocks at 44.1, 48 and 96 kHz in the model. | The JUCE host checks sustain, release, panic, sample-rate changes and irregular blocks. Bitwig testing to date is limited to the earlier smoke test and user-reported audible pitch motion. No external MPE hardware, standalone validator, Intel, Windows, other formats, multi-instance stress or low-power machine tested. Channel pressure and timbre are outside the browser's bend-based MPE support. |

## Windows x64

The Windows x64 Full Tour preview uses the same plug-in IDs and version (0.1.0) as the Apple silicon build. It embeds the editor page as UTF-8 bytes to avoid the MSVC string literal limit. JUCE serves it to the Microsoft Edge WebView2 Runtime. The loader is statically linked. The editor requests a writable profile under the user's application data folder, outside the host installation. If JUCE reports WebView2 unavailable, the host gets a generic parameter panel.

Use Visual Studio 2022 with Desktop development with C++ and the Windows SDK, CMake, Node and the same JUCE checkout as above. The build used Node 24.14.0, CMake 4.3.2 and the Microsoft.Web.WebView2 1.0.3485.44 SDK. The SDK is for building. End users need the Evergreen runtime and the Microsoft Visual C++ v14 x64 redistributable.

```powershell
$version = "1.0.3485.44"
$deps = "$PWD/build-win/deps"
New-Item -ItemType Directory -Force $deps
Invoke-WebRequest "https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/$version/microsoft.web.webview2.$version.nupkg" -OutFile "$deps/WebView2.zip"
Expand-Archive "$deps/WebView2.zip" "$deps/Microsoft.Web.WebView2.$version" -Force
cmake -S . -B build-win -G "Visual Studio 17 2022" -A x64 -DJUCE_PATH=C:/code/JUCE "-DJUCE_WEBVIEW2_PACKAGE_LOCATION=$deps" -DBUILD_TESTING=ON -DSST_UI_PROBE=ON
cmake --build build-win --config Release -- /m:1 /nr:false
ctest --test-dir build-win -C Release --output-on-failure
node --test "test/*.mjs"
$bundle = "build-win/SixStringTheory_artefacts/Release/VST3/Six String Theory.vst3"
& build-win/EditorProbe_artefacts/Release/EditorProbe.exe $bundle 30
```

Adjust the JUCE path for your checkout. The optional editor probe silently renders MIDI for about 30 seconds. Select **Next sound** and check that the console reports the new patch. Press **Play** to see the fretboard respond. Keep the complete bundle, including `Contents/Resources/moduleinfo.json` and the `Contents/x86_64-win` directory. Distribute the project notices, third-party notices and WebView2 SDK license and notice files with it.

The [Windows x64 Full Tour build](https://github.com/ArneGleason/six-string-theory/tree/bd96573678527a5e7b8b45e728dfe45e21feefef) passed all five CTest checks and 102 JavaScript tests. Each of the six chord progressions played through a loop boundary in As written and all 21 player modes. All 132 runs produced finite, audible output with no dropped notes. The editor displayed all five loop groups and updated the chord name during Night drift. The extracted bundle passed the JUCE host checks for loop starts, retriggers and state recall. All nine MIDI examples and the two-bar clip from The Audition produced audio in As written and each of the 21 player modes. The Windows editor test switched from Porch Light to Cut Wire and back during playback, then verified MIDI output before and after Full Tour. Two saved test states that reproduced the silence in the original Windows build played after being restored in the corrected build. Test in a new DAW project before relying on session recall, automation, offline rendering, native file pickers, scaling or MPE routing. The Windows binary is unsigned.
