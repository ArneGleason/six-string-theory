# Six String Theory

A physically modeled synthesizer with six strings, a fretboard and a body you can change while you play.

A soft tap can grow into feedback. A fingertip can catch a harmonic just after a pluck. Six strings can ring through one wooden soundboard or each drive a separate metal plate. The instrument calculates these interactions as you play, so a second pick meets a string that's already moving.

**Browser edition · 0163** &nbsp; | &nbsp; 55 sounds in 8 banks &nbsp; | &nbsp; 9 loops &nbsp; | &nbsp; [Listening guide](docs/listening-guide.md)

## Hear it in a minute

1. Download the repository with **Code → Download ZIP** and extract it. Open **SixStrings.html** in desktop Chrome. Keep the `src` folder beside it.
2. Press **▶** for *Open voicings* on *Across the Neck*. Watch the fretboard as each chord lands. The amber dots mark new attacks and the mint dots show held notes.
3. Choose **▶ Preset tour** for *Switchback*, a 64-bar piece lasting about two and a half minutes. Use the section menu to jump around. **Keep sound** takes the current patch into your active slot. Stopping restores your original sound and room.

For a guided listen, open **▶ Guide**. Each chapter uses the instrument itself to demonstrate what you're hearing.

## Four places to start

| Choose this loop | Try this sound | Listen for |
| --- | --- | --- |
| Fingerstyle | Nylon Parlor | Follow the alternating bass while the melody moves independently above it. Try Studio at 22% in **Space**. |
| Held single | Harmonic Touch | Move the touch point from ½ to ⅓. Listen to which partials keep ringing after the finger lifts. |
| Held single | Feather Tap | Hold a quiet note. Raise **Feed** and adjust **Swell level** to make the feedback outgrow the attack. |
| Open voicings | Six Currents | Open **Side modes → Fine tune** and look at **Spacing**. Spread gives the strings different rates of beating. |

Try the same loop with different sounds in **A** and **B**. The loop menu changes only the notes. **Try with loop** offers three sounds to audition.

## Play it

Use the white keys **A S D F G H J K** for C3 through C4 and **W E T Y U** for the black keys. Click a fret to choose a particular string. With the damper in Manual, hold **Z** to touch the strings.

For a MIDI keyboard, run the local server from the project folder with Node.js 24.

```sh
node scripts/serve.mjs
```

Open [the instrument on this computer](http://127.0.0.1:3188/) in Chrome. Expand **MPE / MIDI CTRL**, enable MIDI input and select your device. Choose **MIDI** for a conventional keyboard, or **MPE** for lower-zone per-note pitch bends. Match the per-note bend range to your controller. The mod wheel adds vibrato.

**My sounds** lives in the browser profile at the address you used. Choose **Banks → Export** before changing browsers, moving computers or switching between a local file and the server. Use **Import** to merge the backup. The server keeps the same address as the original prototype.

## How the instrument works

- **Fretboard and picking.** The mapper assigns each note to one of six strings and looks for reachable chord shapes. Strum can collect a chord and spread its attacks in string order. A new note on an occupied string changes what was already ringing.
- **Excitation and damping.** Pluck or strike Fibre, Wire or Glass. Shape the release with a timed touch, sustained contact or a full stop. Watch the contact point in **Motion** and the result in **Partials**.
- **Resonance and movement.** Set the body material, dimensions and string mount positions. Give a control its own sine oscillator or spread its value across the strings. The [listening guide](docs/listening-guide.md) has hands-on comparisons for each section.

## Build a portable copy

The browser edition runs directly from the checkout. No package installation is required. With Node.js 24, run the following from the project root.

```sh
node --test "test/*.mjs"
node scripts/render.mjs
```

The renderer inlines the editor, styles and audio engine into **dist/SixStrings.html**. Package that file with **dist/LICENSE** and **dist/NOTICE** for a portable copy. The optional *One Pluck* study and its WAV comparison are separate outputs. This project has its own release cycle. The current distribution is a browser instrument. Native VST3 builds are still planned.

| Location | Contents |
| --- | --- |
| [src/engine.js](src/engine.js) | String model, fretboard mapping, resonator and stereo room |
| [src/perform.js](src/perform.js) | AudioWorklet bridge, preset banks, loops and Switchback score |
| [src/editor.js](src/editor.js) | Live controls, MIDI handling and visualization |
| [src/lessons.js](src/lessons.js) and [src/theory.js](src/theory.js) | Animated guide and sound examples |
| [test](test) and [scripts](scripts) | Regression tests, local server, portable build and performance comparisons |

Run `node scripts/benchmark.mjs` to compare Full and Economy on your machine. Add `--verify` to check fresh attacks and sustain against the bundled 0143 reference. See [release notes](CHANGELOG.md) for the standalone starting point.

## License

Copyright © 2026 Arne Gleason. [PolyForm Noncommercial License 1.0.0](LICENSE) · [Required notices](NOTICE). Contact the repository owner for commercial permissions.
