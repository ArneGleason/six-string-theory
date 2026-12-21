<h1 align="center"><br><img src="docs/images/tape.png" alt="" width="84" align="middle">Six String Theory</h1>

<h3 align="center">
  <a href="https://raw.githubusercontent.com/ArneGleason/six-string-theory/e559f1423357040ba9330c587c1006074ead00f8/Six-String-Theory-Full-Tour-macOS-arm64.zip">Download VST3 for Mac (Apple silicon)</a>
  &nbsp; · &nbsp;
  <a href="https://raw.githubusercontent.com/ArneGleason/six-string-theory/97a2df40e31b4d771f5b6789e3a1e9d9ee0152b3/Six-String-Theory-Full-Tour-Windows-x64-Preset-Fix.zip">Download VST3 for Windows (x64)</a>
</h3>

<p align="center">
  <a href="https://arnegleason.github.io/six-string-theory/"><strong>▶ Watch The Audition</strong> (1:10)</a> &nbsp; · &nbsp;
  <a href="https://raw.githubusercontent.com/ArneGleason/six-string-theory/main/docs/audio/full-tour.mp3">Hear Full Tour (2:19)</a> &nbsp; · &nbsp;
  <a href="#installation">Installation</a> &nbsp; · &nbsp;
  <a href="#play-in-the-browser">Browser edition</a>
</p>

Draw a chord in the piano roll. Pick a guitar, then choose who plays it. Hear the same five notes turn into a fingerpicked melody, clipped funk chords or a rolling arpeggio.

Six String Theory is a free VST3 instrument. It models six vibrating strings in real time, down to how a pick meets a string that's still ringing. There's no sample library to download.

Both **Full Tour** downloads include 7 players, 21 playing styles, 64 presets and 9 MIDI examples. **Mac** has 24 audition loops, including 6 chord progressions. **Windows** has 17 loops and includes the preset audio fix.

![The Fingerpicker playing Travis Roll on Porch Light. The fretboard shows the thumb on A2 and three higher notes ringing together.](docs/images/travis-roll.png)

## Try one chord three ways

[Download the two-bar MIDI clip from The Audition](https://raw.githubusercontent.com/ArneGleason/six-string-theory/main/docs/audio/the-audition.mid) or draw **A2, E3, A3, C♯4 and E4** together for two bars. Loop it in 4/4 at **112 BPM**. Start your host transport, set **Groove** to **Half** and use **Full chain** when loading sounds.

Load **Electric → Porch Light** and listen with **As written**. Beside the portrait, choose the player on the top line and the mode underneath. Keep the MIDI the same for all three takes.

| In the film | Player and mode | Electric preset | Listen for |
| --- | --- | --- | --- |
| [0:14](https://arnegleason.github.io/six-string-theory/Six-String-Theory-The-Audition.mp4#t=14.2) | The Fingerpicker · **Travis Roll** | Porch Light | The thumb alternates bass notes under a higher melody. |
| [0:18](https://arnegleason.github.io/six-string-theory/Six-String-Theory-The-Audition.mp4#t=18.48) | The Funk Player · **Sixteenth Pocket** | Porch Light | Short chords leave gaps for the muted scratches. |
| [0:23](https://arnegleason.github.io/six-string-theory/Six-String-Theory-The-Audition.mp4#t=22.77) | The Architect · **Crosscut** | Angle Iron | A seven-note picking pattern slips across the bar line. Listen for it to line up again after seven bars. |

Automate **Player** and **Player Mode** to switch styles for the chorus. Use **Groove** below the player to turn the timing shifts off, halve them or bring them up to full strength while keeping the accents and picking pattern. The [seven players and their 21 modes](docs/player-personalities.md) also work on the built-in loops. Try The Minimalist for walking bass, The Romantic for legato, The Tapper for wide reaches and The Driver for tight rhythm parts.

**On Mac**, try **Chords → Night drift**. Switch from The Architect to The Fingerpicker over the same six bars of held chords. Watch the chord name beside the bar number, or hover over the loop to see the [whole progression](docs/player-personalities.md#electric-sounds-and-auditions). The other four groups are **Melodies**, **Bass lines**, **Player studies** and **Utility**.

Try **Player studies → Legato** or **Fusion** with **As written**. Watch the player cross between high E and B on the fretboard. The same fingering preferences apply to your MIDI parts.

## Two ways to explore inside the VST

- **Full Tour** plays a 64-bar song. Jump to bar 9 for funk, 17 for Travis picking, 37 for two-hand tapping or 61 for touch harmonics. Toggle **Click** for percussion. **Stop** restores your setup. **Keep sound** brings the current preset back to your own part.
- **Guide**, at the top right, opens 11 animated walkthroughs with sound. Try **Damper** to hear how touching a ringing string at its midpoint brings out the octave. Open **Side modes** to hear two nearby pitches make a single string shimmer.

<p align="center">
  <img src="docs/images/full-tour.png" width="740" alt="Full Tour opens with Dead Stop. The Driver plays Backbeat on Cut Wire, with the fretboard, string motion, partials, picking controls and output strip visible.">
</p>

## Shape the sound

| Try this | Listen for |
| --- | --- |
| **Banks** | 64 sounds in ten banks, from electric and acoustic guitars to glass and metal. Flatwound, Pick Bass, Upright and P Bass Drive play an octave below written pitch. |
| **Fretboard and Picking** | Watch the mapper find a reachable shape or click a fret yourself. Set strum spread, stroke balance, up, down, alternate or economy picking. |
| **Playing detail** | Adjust Palm Mute and Contact Sounds. Listen for hammer-ons, pull-offs and taps as the player moves up the neck. Fret Grind starts at Full. Try it with mod-wheel vibrato or MPE bends. |
| **Motion and Partials** | Watch a pluck, strike or sustained note evolve. Shape force, position, ring, feedback, harmonic decay, compression and side modes. Compare Full and Economy quality. |
| **Resonator and modulation** | Couple strings through a shared wood, plastic or metal body. Move a control with an LFO, then adjust pan and stereo width. |
| **A/B and My sounds** | Copy A to B, change one thing and compare it on the same loop. Save your own sounds and export a JSON backup. |

![Signal Flare with a bridge humbucker, gain at 7.6, Classic Four phaser, dotted eighth-note delay and Studio room.](docs/images/output-stage.png)

The output runs through **Pickup → Tone → Amp → Phaser → Delay → Room**. To get the opening lead from *The Audition*, load **Electric → Signal Flare**. Its bridge humbucker drives the combo amp. Delay follows the host, audition loop or tour tempo.

**Banks → Load** controls what changes when you browse. **Full chain** recalls everything in the strip. **Through amp** keeps your current effects. **Sound only** keeps the whole strip. Bypass effects first if you want to stay dry. Player, Groove, Fret Grind, MIDI/MPE, quality and master level stay independent.

## Installation

Quit your host and extract the ZIP. Back up any older copy outside the scan folders. Keep only one version installed. The **Sound** parameter now has 64 positions on both platforms. Check preset automation in older projects and reselect sounds by name if needed.

### Mac (Apple silicon)

Requires macOS 13 or later and a host running natively on Apple silicon. The plug-in is ad hoc signed and unnotarized. macOS may block it on first use. Leave security protections enabled.

1. Open the extracted folder and find `Six String Theory.vst3`.
2. In Finder, press **Shift–Command–G** and enter `~/Library/Audio/Plug-Ins/VST3/`. Copy the entire `Six String Theory.vst3` bundle there.
3. Reopen your host, rescan VST3 plug-ins and add **Six String Theory** to an instrument track. Press **Full Tour** to check the sound or drop the included `Travis-One-Bar.mid` on the track.

The VST3 includes the editor and all sounds. No separate browser, Node.js or sample installation is needed.

### Windows (x64)

**Windows preset fix.** If changing sounds silenced loops or incoming MIDI, download the current ZIP above. Quit your host and replace the previous bundle before reopening your project. The plug-in ID and version (0.1.0) are unchanged.

Copy the entire `Six String Theory.vst3` folder to `C:\Program Files\Common Files\VST3\`. Reopen your host, rescan and try it on an instrument track. This unsigned preview uses the [WebView2 Runtime](https://developer.microsoft.com/microsoft-edge/webview2/) and [Microsoft Visual C++ v14 x64 runtime](https://aka.ms/vs/17/release/vc_redist.x64.exe). See the [Windows build and test notes](docs/vst3.md#windows-x64).

### Playing in your host

Route MIDI to the track. For independent bends, enable MPE in the host and in **MPE / MIDI CTRL**. Match both bend ranges, normally ±48 semitones. Save the project to retain **My sounds** and export a JSON backup.

The Mac build passed 102 JavaScript tests, 5 native tests and [132 chord-loop playback checks](docs/vst3.md#mac-release-checks). Try project recall, automation, bounce and MPE in a test project before using it in a session.

[Build guide](docs/vst3.md) · [Pitch, performance and audio tests](docs/vst3-parity.md)

## Play in the browser

The standalone browser edition has its own [Switchback recording](docs/audio/switchback.mp3), sounds and guide. The player modes and Full Tour above are VST features.

1. [Download the ZIP](https://github.com/ArneGleason/six-string-theory/archive/refs/heads/main.zip), extract it and open **SixStrings.html** in desktop Chrome. Keep the `src` folder beside it. No installation required.
2. Press **▶** to hear *Across the Neck* strum the **Open voicings** loop. Choose **String Choir** under **Try with loop** to hear the same chords bloom into a slow chorus.
3. Hold **A**, **D** and **G** together on your computer keyboard. With **Damper** set to **Manual**, tap **Z** while the chord rings. Try moving the pink touch point and playing it again.

### Connect a MIDI or MPE keyboard in Chrome

With Node.js 24 installed, run this command from the project folder.

```sh
node scripts/serve.mjs
```

Open [Six String Theory on this computer](http://127.0.0.1:3188/) in Chrome. Expand **MPE / MIDI CTRL**, choose **Enable MIDI input** and select your keyboard.

Choose **MIDI** for a conventional keyboard or **MPE** for lower-zone per-note pitch bends. Match the per-note bend range to your controller. The mod wheel adds vibrato. [More about the wheels and string bends](docs/listening-guide.md#controllers).

[Browser listening guide](docs/listening-guide.md) · [Browser release notes](CHANGELOG.md)

## License

<img src="docs/images/VST_Compatible_Logo_Steinberg.png" alt="VST Compatible" width="120">

Copyright © 2026 Arne Gleason. My original code and content in Six String Theory, including my work carried over from Guitar AG, are available under the [MIT License](LICENSE). This includes the editor, sounds, musical phrases and lessons. You can use them in commercial projects, modify them, share them and sell copies. Keep the MIT copyright and permission notice with copies or substantial portions.

[License scope](LICENSE-SCOPE.md) · [Guitar AG notices](NOTICE) · [Steinberg artwork notice](docs/images/Steinberg-LICENSE.txt)

[JUCE and other third-party components](https://github.com/juce-framework/JUCE/blob/501c07674e1ad693085a7e7c398f205c2677f5da/LICENSE.md) retain their own terms. See the package’s component credits before redistributing the compiled plug-in. This software is based in part on the work of the Independent JPEG Group. VST is a registered trademark of Steinberg Media Technologies GmbH.
