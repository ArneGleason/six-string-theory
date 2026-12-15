<h1 align="center">Six String Theory</h1>

<p align="center">
  <strong>A physically modeled string synthesizer you can play in a browser.</strong><br>
  6 strings &nbsp;·&nbsp; 55 sounds &nbsp;·&nbsp; 8 banks &nbsp;·&nbsp; 9 loops &nbsp;·&nbsp; MIDI &amp; MPE
</p>

<p align="center">
  <a href="https://github.com/ArneGleason/six-string-theory/raw/refs/heads/main/docs/audio/switchback.mp3"><strong>▶ Hear Switchback</strong> (MP3, 2:30)</a>
  &nbsp; · &nbsp; <a href="https://github.com/ArneGleason/six-string-theory/archive/refs/heads/main.zip">Download ZIP</a>
  &nbsp; · &nbsp; <a href="docs/listening-guide.md">Listening guide</a>
</p>

Pluck a string twice. The second stroke meets a string that's already moving. Touch it halfway along its length and an octave rings out. Give it a little feedback and a light tap can grow into a sustained tone.

<p align="center">
  <img src="docs/images/string-choir.jpg" width="740" alt="String Choir playing a six-note chord. The fretboard shows each string and fret, with the string motion, partials and five sound controls below.">
</p>

## Play your first chord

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

### Connect a MIDI or MPE keyboard

With Node.js 24 installed, run this command from the project folder.

```sh
node scripts/serve.mjs
```

Open [Six String Theory on this computer](http://127.0.0.1:3188/) in Chrome. Expand **MPE / MIDI CTRL**, choose **Enable MIDI input** and select your keyboard.

Choose **MIDI** for a conventional keyboard or **MPE** for lower-zone per-note pitch bends. Match the per-note bend range to your controller. The mod wheel adds vibrato. [More about the wheels and string bends](docs/listening-guide.md#controllers).

## Browser edition · 0163

The browser edition runs from the checkout. A [macOS VST3 review build](docs/vst3.md) is also available from source. See [performance and audio comparisons](docs/vst3-performance.md). [Release notes](CHANGELOG.md) · [Full listening guide](docs/listening-guide.md)

<details>
<summary><strong>Build a portable copy, run tests and explore the source</strong></summary>

Run these commands from the project root with Node.js 24. No package installation is required.

```sh
node --test "test/*.mjs"
node scripts/render.mjs
```

The renderer bundles the editor, styles and audio engine into **dist/SixStrings.html**. Package it with **dist/LICENSE** and **dist/NOTICE**. The *One Pluck* study and its WAV comparison are separate outputs.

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

Copyright © 2026 Arne Gleason. [PolyForm Noncommercial License 1.0.0](LICENSE) · [Required notices](NOTICE). Contact the repository owner for commercial permissions.
