<h1 align="center">Six String Theory</h1>

<h3 align="center">
  <a href="https://raw.githubusercontent.com/ArneGleason/six-string-theory/76b331b83bc50ba212d0b05694b58b4a15e77adc/Six-String-Theory-Player-Timing-Windows-x64.zip">Download VST3 for Windows (x64)</a>
  &nbsp; · &nbsp;
  <a href="https://raw.githubusercontent.com/ArneGleason/six-string-theory/3e0de613507c75ad2cfa3aedbcce22968fa9edac/Six-String-Theory-Player-Timing-macOS-arm64.zip">Download VST3 for Mac (Apple silicon)</a>
</h3>

<p align="center">
  Player timing preview for Windows and Mac &nbsp;·&nbsp; <a href="#vst3-plug-in">Installation instructions</a>
</p>

<p align="center">
  <strong>A physically modeled string synthesizer for the browser, Windows x64 and Apple Silicon Macs.</strong><br>
  6 strings &nbsp;·&nbsp; MIDI &amp; MPE &nbsp;·&nbsp; Browser &amp; VST3
</p>

<p align="center">
  <a href="https://github.com/ArneGleason/six-string-theory/raw/refs/heads/main/docs/audio/switchback.mp3"><strong>▶ Hear Switchback</strong> (MP3, 2:30)</a>
  &nbsp; · &nbsp; <a href="#play-your-first-chord-in-the-browser">Browser version</a>
  &nbsp; · &nbsp; <a href="docs/listening-guide.md">Listening guide</a>
</p>

Pluck a string twice. The second stroke meets a string that's already moving. Touch it halfway along its length and an octave rings out. Give it a little feedback and a light tap can grow into a sustained tone.

<p align="center">
  <img src="docs/images/string-choir.jpg" width="740" alt="String Choir playing a six-note chord. The fretboard shows each string and fret, with the string motion, partials and five sound controls below.">
</p>

## VST3 plug-in

<img src="docs/images/VST_Compatible_Logo_Steinberg.png" alt="VST Compatible" width="120">

**Player timing preview.** Pick one of [six players](docs/player-personalities.md) and automate their playing style with Player and Player Mode. Try **The Fingerpicker → Travis Roll** with the included `Travis-One-Bar.mid`. Loop the whole bar from beat one to hear the picking pattern repeat. This build fixes dropped strokes at loop boundaries, late playback starts and same-sample retriggers without adding latency.

Both downloads include the complete `Six String Theory.vst3` bundle and nine MIDI examples. Explore 59 sounds, 13 loops, pickup selection and a combo amp, or play **One More Turn** to hear the six players take turns. If you are upgrading from [RC1](https://github.com/ArneGleason/six-string-theory/releases/tag/v0.1.0-rc.1), back up your old bundle outside the plug-in scan folders and keep only one copy in your host. See [License](#license) for component terms.

- **Windows x64.** Extract the Windows ZIP. With your host closed, copy the entire `Six String Theory.vst3` folder to `C:\Program Files\Common Files\VST3\`. Rescan and try it on an instrument track in a new project. This unsigned preview uses the [WebView2 Runtime](https://developer.microsoft.com/microsoft-edge/webview2/) and [Microsoft Visual C++ v14 x64 runtime](https://aka.ms/vs/17/release/vc_redist.x64.exe). See the [Windows build and test notes](docs/vst3.md#windows-x64).
- **Apple Silicon Mac.** Requires a native arm64 host on macOS 13 or later. This preview is ad hoc signed and unnotarized. macOS may block a downloaded copy. Leave security protections enabled.
- **Mac setup.** Quit your hosts, put the entire bundle in `~/Library/Audio/Plug-Ins/VST3/`, then rescan and add it to an instrument track in a disposable project. Keep only one scanned copy. No separate samples, browser or Node installation is needed.
- **Playing.** Route MIDI through your host. For independent pitch bends, enable MPE in the host and in **MPE / MIDI CTRL**. Match both ranges, normally ±48 semitones. Save the project to retain **My sounds** and export a JSON backup.
- **Testing.** Both previews passed isolated VST3 audio and timing tests. Try project recall, automation, bounce and MPE in a test project before using it in a session.

[Build guide](docs/vst3.md) · [Pitch, performance and audio tests](docs/vst3-parity.md)

## Play your first chord in the browser

1. [Download the ZIP](https://github.com/ArneGleason/six-string-theory/archive/refs/heads/main.zip), extract it and open **SixStrings.html** in desktop Chrome. Keep the `src` folder beside it. No installation required.
2. Press **▶** to hear *Across the Neck* strum the **Open voicings** loop. Choose **String Choir** under **Try with loop** to hear the same chords bloom into a slow chorus.
3. Hold **A**, **D** and **G** together on your computer keyboard. With **Damper** set to **Manual**, tap **Z** while the chord rings. Try moving the pink touch point and playing it again.

## Switchback · a 64-bar tour

[Listen to the stereo recording](docs/audio/switchback.mp3) or press **▶ Preset tour** in the instrument. One three-note idea travels through 16 sections. The tempo picks up through the bass groove, eases back for the choir and slows into the final chord.

![Switchback at bar 5. The thumb has just played B2 in amber while A3 and E4 continue ringing in mint.](docs/images/switchback.jpg)

At bar 5, follow the thumb. It moves between the low strings while two higher voices keep ringing. The fretboard shows each new attack in amber and each held note in mint.

| Time | Jump to | What to listen for |
| --- | --- | --- |
| 0:10 | **05 · Fingerstyle** | On Nylon Parlor, the bass keeps time while the tune slips between the beats. |
| 0:19 | **09 · Low road** | Pick Bass takes the riff down an octave. The room goes dry. |
| 1:03 | **29 · Wide open** | String Choir stretches the chords out in a small hall. |
| 1:13 | **33 · Afterimage** | A moving fingertip changes which harmonics ring after each pluck. |
| 2:10 | **57 · Last refrain** | The choir returns in a large hall, just before the closing strum brings you back up close. |

Use the section menu to jump around. **Keep sound** takes the current patch into your active slot. Stop the tour to return to your original sound, phrase and room.

## What happens after the pick leaves?

### Touch a harmonic

A fingertip damps the parts of the string that move under it. At the midpoint, the second harmonic already has a stationary point, so it keeps ringing. Move your finger to one third and the third harmonic comes through instead.

![The Damper chapter shows the root, octave and third harmonic. The contact marker lines up with a stationary point on the third harmonic.](docs/images/harmonics.jpg)

Open **Guide → 03 Damper** and compare **Free**, **Halfway** and **One third**. The guide plays the synth as it draws each example. To try it yourself, load **Harmonic Touch** with the **Held single** loop and switch between **½** and **⅓**.

### Change the body while it rings

In **Banks → In motion → Tide Pool**, six fibre strings share a wooden plate. As the mount points drift apart, the plate changes size and thickness. The strings drive the plate, and its motion feeds back into the strings.

![Tide Pool shows the motion of a plucked string, its partials and six mounts on a shared wooden resonator. A sine oscillator moves the mounts at 0.16 Hz.](docs/images/tide-pool.jpg)

Try **Same pitch** and watch the six amber dots. Switch the resonator from **Shared** to **Separate** to give each string its own plate. Listen to the decay as more notes join.

### Turn a tap into a swell

Choose **Feather Tap** with **Held single**. Keep **Feed** at 100% and try **Force** at 1%, then 80%. Listen for how long each attack takes to reach the same **Swell level**.

### Give each string its own pulse

Load **Six Currents** with **Open voicings**. Under **Side modes → Fine tune**, click the six bars beside **Spacing**. Click **On** to bypass the spread, then bring it back while the chord rings. The spacing between paired vibrations changes from string to string, so the notes pulse at different rates.

For a different kind of movement, click the bars beside **On** to switch to a sine oscillator. **Amount** sets how far the control moves and **Speed** sets how fast. [Explore side modes and modulation](docs/listening-guide.md#upper-beats).

## Play and save

| Control | What it does |
| --- | --- |
| **A S D F G H J K** | Play C3 through C4. **W E T Y U** play the black keys. |
| **Fretboard** | Click a fret to pick a specific string. For keyboard chords, the mapper looks for a reachable shape across the six strings. |
| **Picking → Strum** | Gather notes played close together and sweep across the strings. Set the direction, stroke balance and time between strings. |
| **A / B** | Compare two sounds against the same loop. **A → B** copies the current sound so you can change one detail at a time. |
| **Banks → My sounds** | Save your edits. Export a JSON backup before switching computers, browsers or addresses. Import merges it into the current bank. |

### Connect a MIDI or MPE keyboard in Chrome

With Node.js 24 installed, run this command from the project folder.

```sh
node scripts/serve.mjs
```

Open [Six String Theory on this computer](http://127.0.0.1:3188/) in Chrome. Expand **MPE / MIDI CTRL**, choose **Enable MIDI input** and select your keyboard.

Choose **MIDI** for a conventional keyboard or **MPE** for lower-zone per-note pitch bends. Match the per-note bend range to your controller. The mod wheel adds vibrato. [More about the wheels and string bends](docs/listening-guide.md#controllers).

## Browser edition · 0163

The browser edition runs from the checkout. [Browser release notes](CHANGELOG.md) · [Full listening guide](docs/listening-guide.md)

<details>
<summary><strong>Build a portable copy, run tests and explore the source</strong></summary>

Run these commands from the project root with Node.js 24. No package installation is required.

```sh
node --test "test/*.mjs"
node scripts/render.mjs
```

The renderer bundles the editor, styles and audio engine into **dist/SixStrings.html**. Package it with **dist/LICENSE**, **dist/LICENSE-SCOPE.md** and **dist/NOTICE**. The *One Pluck* study and its WAV comparison are separate outputs.

| Location | Contents |
| --- | --- |
| [src/engine.js](src/engine.js) | String model, fretboard mapping, resonator and stereo room |
| [src/perform.js](src/perform.js) | AudioWorklet bridge, preset banks, loops and Switchback score |
| [src/editor.js](src/editor.js) | Live controls, MIDI handling and visualization |
| [src/lessons.js](src/lessons.js) and [src/theory.js](src/theory.js) | Animated guide and sound examples |
| [test](test) and [scripts](scripts) | Regression tests, local server, portable build and performance comparisons |

Run `node scripts/benchmark.mjs` to compare Full and Economy. Add `--verify` to check fresh attacks and sustain against the bundled 0143 reference.

</details>

## License

Copyright © 2026 Arne Gleason. My original code and content in Six String Theory, including my work carried over from Guitar AG, are available under the [MIT License](LICENSE). This includes the editor, sounds, musical phrases and lessons. You can use them in commercial projects, modify them, share them and sell copies. Keep the MIT copyright and permission notice with copies or substantial portions.

[License scope](LICENSE-SCOPE.md) · [Guitar AG notices](NOTICE) · [Steinberg artwork notice](docs/images/Steinberg-LICENSE.txt)

[JUCE and other third-party components](https://github.com/juce-framework/JUCE/blob/501c07674e1ad693085a7e7c398f205c2677f5da/LICENSE.md) retain their own terms. See the package’s component credits before redistributing the compiled plug-in. This software is based in part on the work of the Independent JPEG Group. VST is a registered trademark of Steinberg Media Technologies GmbH.
