<h1 align="center">Six String Theory</h1>

<h3 align="center">
  <a href="https://raw.githubusercontent.com/ArneGleason/six-string-theory/76b331b83bc50ba212d0b05694b58b4a15e77adc/Six-String-Theory-Player-Timing-Windows-x64.zip">Download VST3 for Windows (x64)</a>
  &nbsp; · &nbsp;
  <a href="https://raw.githubusercontent.com/ArneGleason/six-string-theory/46ddf106c0f8fcaeba2e8ee05c030559a5be0a1f/Six-String-Theory-Full-Tour-macOS-arm64.zip">Download VST3 for Mac (Apple silicon)</a>
</h3>

<p align="center">
  <a href="https://raw.githubusercontent.com/ArneGleason/six-string-theory/main/docs/audio/full-tour.mp3"><strong>▶ Hear Full Tour</strong> (2:19)</a> &nbsp; · &nbsp;
  <a href="#installation">Installation</a> &nbsp; · &nbsp;
  <a href="#play-in-the-browser">Browser edition</a>
</p>

Draw a chord in your piano roll and choose who plays it. One held chord can become an alternating bass and melody, clipped funk sixteenths or a run of downstrokes. Six String Theory models six vibrating strings in real time, so each new attack meets a string that may still be ringing. No sample library to install.

**Mac** has the new Full Tour preview shown below. **Windows** still has the Player Timing preview with six players, 59 sounds, 13 loops and the *One More Turn* demo. Both ZIPs include nine MIDI examples.

<p align="center">
  <img src="docs/images/full-tour.png" width="740" alt="Full Tour at bar 17. The Fingerpicker plays Travis Roll on Steel String. Four strings are ringing above the picking, body and output controls.">
</p>

## Try one chord three ways

1. Load **Electric → Porch Light**. Draw A2, E3, A3, C♯4 and E4 together for one bar. Loop it in 4/4 at 112 BPM, with your host transport running.
2. Start **As written**. Switch to **The Fingerpicker → Travis Roll** and listen for the thumb underneath the treble notes. Try **The Funk Player → Sixteenth Pocket** for the gaps between accents.
3. Pick **The Driver → Punk Drive** and load **Iron Heel**. Leave the MIDI alone. Automate **Player** and **Player Mode** to bring the other players back for the verse.

![Porch Light playing incoming MIDI through The Fingerpicker, with the live fretboard showing how the notes fall across the strings.](docs/images/travis-roll.png)

The seven [players and their 21 modes](docs/player-personalities.md) also work on all 17 audition loops. Try The Minimalist for walking bass, The Romantic for legato, The Tapper for wide reaches and The Architect for split bends. **Groove** scales the timing shifts from Off to Half to Full while keeping the accents and playing pattern.

## Two ways to explore inside the VST

- **Full Tour** plays a 64-bar song. Jump to bar 9 for funk, 17 for Travis picking, 37 for two-hand tapping or 61 for the touch harmonics. Toggle **Click** for a percussion part. **Stop** restores your setup. **Keep sound** brings a favourite sound back to your own part.
- **Guide**, at the top right, opens 11 animated chapters with sound. Start with **Damper** to see why a touch halfway along a ringing string leaves the octave. Try **Side modes** to hear how two nearby pitches make a single string shimmer.

## Shape the sound

| Try this | Listen for |
| --- | --- |
| **Banks** | 64 sounds in ten banks, from electric and acoustic guitars to glass and metal. Flatwound, Pick Bass, Upright and P Bass Drive play an octave below written pitch. |
| **Fretboard and Picking** | Watch the mapper find a reachable shape or click a fret yourself. Set strum spread, stroke balance, up, down, alternate or economy picking. |
| **Playing detail** | Change palm pressure, finger and fret contact, hammer-ons, pull-offs and tapping through the controls and player choices. Try Fret Grind with mod-wheel vibrato. |
| **Motion and Partials** | Watch a pluck, strike or sustained note evolve. Shape force, position, ring, feedback, harmonic decay, compression and side modes. Compare Full and Economy quality. |
| **Resonator and modulation** | Couple strings through a shared wood, plastic or metal body. Move a control with an LFO, then adjust pan and stereo width. |
| **A/B and My sounds** | Copy A to B, change one thing and compare it on the same loop. Save your own sounds and export a JSON backup. |

![The Output strip with a middle single coil, the combo amp, Funk Sweep phaser, delay bypassed and Booth room.](docs/images/output-stage.png)

The output runs through **Pickup → Tone → Amp → Phaser → Delay → Room**. Try a neck single coil for a soft attack or push a bridge humbucker into the combo. Delay follows the host, audition loop or tour tempo.

**Load** controls what changes when you browse. **Full chain** recalls everything in the strip. **Through amp** keeps your current effects. **Sound only** keeps the whole strip. Bypass effects first if you want to stay dry. Player, Groove, MIDI/MPE, quality and master level stay independent.

## Installation

<img src="docs/images/VST_Compatible_Logo_Steinberg.png" alt="VST Compatible" width="120">

Close your host and extract the ZIP. Back up an older version outside the scan folders and keep only one copy installed. The new Mac **Sound** automation has 64 positions, so check older projects for preset changes.

- **Windows x64.** Extract the Windows ZIP. With your host closed, copy the entire `Six String Theory.vst3` folder to `C:\Program Files\Common Files\VST3\`. Rescan and try it on an instrument track in a new project. This unsigned preview uses the [WebView2 Runtime](https://developer.microsoft.com/microsoft-edge/webview2/) and [Microsoft Visual C++ v14 x64 runtime](https://aka.ms/vs/17/release/vc_redist.x64.exe). See the [Windows build and test notes](docs/vst3.md#windows-x64).
- **Apple Silicon Mac.** Requires a native arm64 host on macOS 13 or later. This preview is ad hoc signed and unnotarized. macOS may block a downloaded copy. Leave security protections enabled.
- **Mac setup.** Quit your hosts, put the entire bundle in `~/Library/Audio/Plug-Ins/VST3/`, then rescan and add it to an instrument track in a disposable project. Keep only one scanned copy. No separate samples, browser or Node installation is needed.
- **Playing.** Route MIDI through your host. For independent pitch bends, enable MPE in the host and in **MPE / MIDI CTRL**. Match both ranges, normally ±48 semitones. Save the project to retain **My sounds** and export a JSON backup.
- **Testing.** Both previews passed isolated VST3 audio and timing tests. Try project recall, automation, bounce and MPE in a test project before using it in a session.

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

Copyright © 2026 Arne Gleason. My original code and content in Six String Theory, including my work carried over from Guitar AG, are available under the [MIT License](LICENSE). This includes the editor, sounds, musical phrases and lessons. You can use them in commercial projects, modify them, share them and sell copies. Keep the MIT copyright and permission notice with copies or substantial portions.

[License scope](LICENSE-SCOPE.md) · [Guitar AG notices](NOTICE) · [Steinberg artwork notice](docs/images/Steinberg-LICENSE.txt)

[JUCE and other third-party components](https://github.com/juce-framework/JUCE/blob/501c07674e1ad693085a7e7c398f205c2677f5da/LICENSE.md) retain their own terms. See the package’s component credits before redistributing the compiled plug-in. This software is based in part on the work of the Independent JPEG Group. VST is a registered trademark of Steinberg Media Technologies GmbH.
