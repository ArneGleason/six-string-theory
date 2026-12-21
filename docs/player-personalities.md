# Six String Theory | Players

Player modes preview and listening study

Write the part once. Choose who plays it. Change players for the chorus without changing the sound, editing the clip or cutting off the ringing strings.

The test of a player is whether you can recognize them when the part changes. Someone who leaves space after a bass accent might also leave the last upstroke out before a chord change, and wait until the last half of a long melody note to add vibrato.

## Try the VST3 preview

Play [player-study.mid](audio/player-study.mid) from the host on the Steel String sound at 100 BPM. The player acts on incoming MIDI. All loops follow the selected player and mode. The Mac download and current source include the five loop banks and player-specific fingering described below. The Windows download has the earlier 17 loops. Full Tour uses its own programmed player changes. The guide keeps its authored examples.

Use the arrows or the top menu beside the portrait to choose **Player**. The lower menu sets **Player Mode**. The two stepped controls can be automated independently. Switching player keeps the mode slot. For instance, switching from The Driver to The Tapper in slot II changes Tight Chug to Fusion. On host MIDI, As written bypasses both the interpretation and the mode. Sound, A/B, Palm Mute and Contact Sounds retain their own settings.

**Groove**, just below the player portrait, scales the player's swing and the way timing shifts across a bar. Full uses the player's timing, Half halves each offset and Off follows the incoming timing. All three keep the picking pattern, strum spread, accents and articulations. Try Half on a straight eighth-note bass line or Off when the clip already has swing. The control follows host automation and stays put when you change sounds. It needs a running beat clock for live input. The loops and Full Tour supply their own clock. In the song, Groove scales the amount written for each section.

Both Full Tour downloads include Player-Modes.mid. Try it on Steel String at 100 BPM. The original audition starts with ten seconds of As written and goes through The Tapper. The Architect has four dedicated loops in Full Tour. Each mode gets ten seconds with the same four chords and the same lead line.

| Player | Host value | Start | I · 0% | II · 50% | III · 100% |
| --- | ---: | --- | --- | --- | --- |
| As written | 0% | 0:00 | Mode off | — | — |
| The Driver | 14.29% | 0:10 | Backbeat | Tight Chug | Punk Drive |
| The Minimalist | 28.57% | 0:40 | Call & Reply | Long Gaps | Walking Bass |
| The Fingerpicker | 42.86% | 1:10 | Thumb & Treble | Travis Roll | Harp Ripple |
| The Romantic | 57.14% | 1:40 | Slow Bloom | Singing Lead | Legato |
| The Funk Player | 71.43% | 2:10 | Sixteenth Pocket | Scratch | Offbeat Stabs |
| The Tapper | 85.71% | 2:40 | Wide Reach | Fusion | Metal |
| The Architect | 100% | — | Crosscut | Split Bend | Glissando |

**Older projects.** Saved player selections migrate by index. Projects without a Player selection load As written. Check existing Player automation lanes or modulators. Adding The Architect changes the spacing from six equal intervals to seven. The plug-in cannot rewrite the host’s automation.

## The Driver

Try **Iron Heel** with Player set to The Driver. Hold E2 and B2 together on the piano roll. Add E3, G♯3 and B3 to hear the difference between a full stroke and a shallow one.

- **Tight Chug** turns a low chord into a gallop when its lowest MIDI note is G2 (43) or lower. The two short returns hit only the lowest string. Higher chords keep the regular chug.
- **Punk Drive** plays downstrokes in sixteenths through 120 BPM and eighths above 120 BPM. The player chooses the subdivision when you start the chord and keeps it through tempo changes until the next chord. The accents fall on the beat even if you write the strokes separately. Groove controls the push and pull between beats. With Groove off, the hand still varies stroke depth, pick position, edge and pressure.

The pick also moves in Tight Chug and The Funk Player’s Sixteenth Pocket. These movements follow the beat and leave the preset controls unchanged.

## The Architect

Each mode works on incoming MIDI. For the demo, set Player to As written, choose a loop below and click its first suggested sound. Use Full chain to hear its complete voicing.

- **Crosscut** picks one string per eighth note on a held chord. Hold at least three notes for a seven-note figure, or two for an alternating pair. Written single notes keep their timing. The figure carries across touching chords and loop wraps. It meets a 4/4 downbeat every seven bars and the start of a four-bar progression every 28 bars. Stop and restart to reset the figure.
- **Crosscut A and B** each play a single E♭ Dorian line with Angle Iron’s clean neck single coil. Each shape changes just one note per bar. A rolls across three strings on the beat. B uses four higher strings and enters one sixteenth later. To pair them, send each score to its own instance of The Architect in Crosscut mode. Align both four-bar clips at beat one and keep the leading sixteenth of silence in B.
- **Split Bend** bends one fretted note while its neighbours hold pitch. Try MIDI 64 and 70 together. The first note stays put as the second rises to 71, or to 72 at velocity 108 and above. Signal Flare adds a driven bridge humbucker and a centred dotted echo.
- **Glissando** slides between touching single notes within nine frets on the same string. Open strings, longer rests and overlapping voices break the connection. Endless Line uses a neck humbucker, Tone 2.6, Amp 8.4, long sustain and quarter-note tape echoes.

**Angle Iron.** The two slow cycles belong to the sound preset. Side modes at 168% with the Slow upper beat curve vary in spacing around 62% at 0.17 Hz. Pressure moves around 42% at 0.23 Hz. It raises the pitch a little more at higher frets and leaves open strings alone. Bypass Side modes to isolate the pressure movement. To hear just the moving upper partials, disable Pressure modulation and set Pressure to 17%. Neither the phaser nor the delay is active.

## Playing across a loop

Try The Fingerpicker in slot II (Travis Roll). Draw three notes starting together on beat one and hold them for one full bar of 4/4. Loop just that bar. You should hear 16 plucks on each pass, including the first one from a stop.

When the host supplies active loop points and a musical clock, the VST3 handles the wrap inside the audio buffer before playing the new chord. A play flag or clock that arrives one buffer late can pick up the new performance without repeating its first stroke. When a held note ends and restarts on the same sample and MIDI channel, the player releases the old note first. Notes on different samples stay separate. There is no extra chord gathering time or reported plug-in latency.

## Connected notes

For a simple test, play MIDI notes 67, 70, 79, 70, 67 as touching sixteenths at 100 BPM. On The Tapper, the first attack is picked. The following notes use a hammer-on, a tap up to the octave, and two pull-offs. The pick is free to return on the next phrase. Try The Romantic in Legato on the same line to hear a picked octave instead.

The VST uses the same fingering preferences for incoming MIDI and the audition loops. Try two touching notes, MIDI 76 then 70. The Romantic in Legato can start on high E at fret 12 and cross to B at fret 11. The Architect in Glissando slides down to fret 6 on high E. The Tapper prefers to start a fresh figure near fifth position and keeps a tapped return on its original string. The Fingerpicker favours ringing open strings, while The Funk Player favours fretted notes for damping. Explicit string assignments take priority.

The player checks the previous string and the reach from the last picked fret. A quick rise can use a hammer-on and a fall can use a pull-off. The Tapper can reach beyond the fretting hand with the picking hand. Wide Reach waits for a span of at least six frets. Fusion uses five and accepts slower phrases. Metal uses four on faster runs. Taps land at fret seven or higher, within the instrument’s 24 frets. They leave the fretting hand’s position intact. Block chords use each mode’s picking pattern, including arpeggios for The Tapper.

The incoming note must follow the previous single note on the same MIDI channel, with up to 28 ms of release. The instrument keeps overlapping notes independent. A held pedal, another held note, a repeated pitch, a conflicting string pin or a CC20 pick cue prevents the connection. Use edge-to-edge piano roll notes for the clearest results. The player uses the notes received so far, without reading ahead.

The model transfers existing string motion to the new speaking length. Hammer-ons add velocity near the fret. Pull-offs displace the string sideways.

For a two-hand tap the fingertip first strikes the length of string held by the fretting hand. On a run from fret 3 to 6 to 15, the tap therefore starts from fret 6. The model varies the landing point, pressure and contact width slightly and repeatably. It lets the disturbance travel briefly before the shorter string takes over. Only the bridge side continues to sound. This approximation changes the harmonic balance without adding a separate tone or moving the MIDI attack. These gestures leave the next pick direction intact.

**Economy picking** is in Picking → Direction in both the browser and VST3. Moving from low E toward high E picks down, moving back picks up, and repeating a string alternates. This follows the physical fingering, even if the next pitch moves in the opposite direction. A CC20 cue overrides one stroke. Try a nonzero Force balance to hear the difference clearly. The Romantic and The Minimalist use economy picking on single notes when the patch is set to Alternate. The Quality setting called Economy is unrelated.

**First-pass limits.** Chords are groups of two or more playable notes with the same MIDI timestamp. A new group replaces the previous rhythm. A held chord can change hands at the next pattern step. An in-progress stroke finishes, and changing to As written stops further pattern generation. A held single note keeps its original expression. Automation is read once per audio block. Groove displacements are delay-only and follow host tempo and beat position. With no running beat clock the player uses straight timing at the available tempo, defaulting to 120 BPM. There is no buffered lookahead or rehearsal memory in this build.

## Electric sounds and auditions

Choose **Open voicings** and try The Romantic, The Funk Player and The Fingerpicker on the same held chords. You can change the player or mode while the loop plays. A new player can join a held chord on the next pattern step. A single note keeps its expression until the next attack.

Both loop menus start with **Chords**. Each change is one block of simultaneous notes. The player supplies the strokes. Watch the current chord beside the bar number, or hover over the loop name for the full progression.

| Chords | Bars | BPM | Changes |
| --- | ---: | ---: | --- |
| Garage rock | 2 | 136 | A5 → G5 → D5 |
| Country turn | 4 | 108 | G → D/F♯ → Em → C → D7 |
| Open voicings | 4 | 88 | Em(add9) → Dadd9/F♯ → Cadd9/E → B7sus4 → B7(♭9) |
| Dorian funk | 2 | 102 | Dm9 → G13 |
| Night drift | 6 | 72 | F♯m(add9) → Dmaj9 → Amaj7/C♯ → Cmaj7(♯11) → Bm11 → C♯7(♭9) |
| Bossa nova | 8 | 122 | B♭maj7 → G7(♭9) → Cm9 → F13 → Dm7 → D♭9(♯11) → Cm9 → F7(♭9) |

**Melodies** includes String crossing, Fingerstyle and Seven against four. **Bass lines** includes Bass steps, Disco octaves and Walking fourths. Try Pick Bass on Disco octaves and Upright on Walking fourths. **Utility** holds Held single, Same pitch, Re-pick and Side modes for repeatable sound comparisons.

**As written** plays those four groups directly. In **Player studies** it restores the featured player and mode. Choose another player to take over. Every loop uses its own tempo. Stopping it returns timing to the host.

| Loop | BPM | Featured player | Try this sound | Listen for |
| --- | ---: | --- | --- | --- |
| Open voicings | 88 | As written | Across the Neck | Hear the bass rise and fall through Em(add9), Dadd9/F♯ and Cadd9/E, then B7sus4 to B7(♭9) |
| String crossing | 112 | As written | Cut Wire | A high C colours B♭m9 and then G♭maj7(♯11) |
| Tight Chug | 112 | The Driver, II | Iron Heel | The F♯ Phrygian half step between low F♯ and G power chords |
| Travis Roll | 98 | The Fingerpicker, II | Porch Light | A6, D9/F♯, A6/E and E9 over a muted thumb |
| Legato | 92 | The Romantic, III | After Hours | Touching notes in C♯ minor with a B♯ leading tone |
| Fusion | 104 | The Tapper, II | After Hours | The tapping hand reaches for the major seventh and raised fourth in F Lydian |
| Crosscut A | 120 | The Architect, I | Angle Iron | E♭, A♭ and D♭ open the seven-note figure in stacked fourths |
| Split Bend | 96 | The Architect, II | Signal Flare | A held E under a rising and falling upper voice |
| Glissando | 84 | The Architect, III | Endless Line | Continuous pitch motion through a connected lead |
| Crosscut B | 120 | The Architect, I | Angle Iron | Two notes move between B♭ and high C, a sixteenth behind A |

**Fingerstyle** retains the original E minor thumb pattern, **Bass steps** uses C minor pentatonic and **Seven against four** keeps its chromatic figure over E. **Held single**, **Same pitch**, **Side modes** and **Re-pick** keep their original notes so tone and attack comparisons stay repeatable.

**Pickup** offers Original and three positions for each coil family. Original reads the string at 21% of its sounding length. The new models keep the sensing area fixed relative to the bridge. As a note moves up the neck, each partial crosses a different part of the field. The humbuckers average the signed motion under two rows. A resonant low-pass magnitude shapes each partial. These are voiced approximations with an 8 ms crossfade when switching on a held note.

**Tone** rolls off treble and gently lifts the low mids around 330 Hz below 5. Above 5 it lifts treble and thins the low mids. The centre is transparent. Drag vertically or horizontally, hold Shift for finer motion or double-click to reset. Tone follows the pickup and body before the room.

## What a sound remembers

The **Load** menu in **Banks** controls the next sound change. The host parameter **Preset Load** remembers the same choice per instance. Set it before changing Sound.

| Load | Replaces | Keeps |
| --- | --- | --- |
| Full chain (default) | Instrument and entire Output strip | Global controls |
| Through amp | Instrument, Pickup, Tone and Amp | Phaser, Delay and Room |
| Sound only | Instrument, including Palm Mute and Contact Sounds | Entire Output strip |

For external effects, switch Phaser and Delay off, set Room to Dry and choose Through amp. If you use your own amp as well, turn Amp off and choose Sound only. Saving a sound always captures the complete current setup. A/B, Return, Keep sound and project restore recall complete snapshots. Full Tour uses temporary settings.

With Full chain, switch from Iron Heel to Nylon Parlor while the same loop is playing. The bridge humbucker, gain of 7.2 and 14% palm pressure give way to an acoustic string, a bypassed amp and an open hand. The loop and player keep going.

All 64 sounds store Pickup, Tone, Amp, Palm Mute, Contact Sounds and the presets and amounts for Phaser, Delay and Room alongside the string, body, picking and modulation settings. A/B, Return and My sounds recall these values too. The Workshop and Side modes comparisons share a dry signal path.

Player, Player Mode, MIDI/MPE, per-note range, Full/Economy quality, Output, the preview loop and host offsets stay independent. Economy picking is a stroke direction and does follow the sound.

The host Sound lane follows the order in Banks. All seven Electric sounds and all four Bass sounds have their own positions. New instances start on Porch Light. The most recently edited sound can override its slot. You can automate the three effects and their amounts independently.

Sound automation from older 55-position builds can select different presets. When loading an older bank entry, missing controls default to Original pickup, Tone 5, Amp off, Palm Mute 0%, Full contact, Phaser off, Delay off and Dry.

## Amp and Full Tour

**Amp** is a single small combo with a fixed speaker and cabinet sound. The existing Tone knob shapes the signal before the amp. Phaser, Delay and Room follow the cabinet in that order. Use Output for the final volume. No external model or recording is required.

Start with Bare Wire, the bridge humbucker and Tone at 5. Play the same low E softly, then hard, followed by an open chord. At **1** you hear the clean cabinet sound. At **3.5** listen for grit on the stronger attacks. Try **6** for crunch or **9** for stronger compression and drive. The pickup, note velocity and number of strings affect where breakup starts. Double-click Amp or automate **Amp Gain** to **0** to bypass the whole combo. Saving your own sound includes its Amp setting, even when bypassed.

**Full Tour** passes a syncopated riff between seven players. Use the section menu to jump to Travis picking at bar 17, a palm-muted gallop at 33, tapping at 37, Split Bend at 49 or the higher reprise at 57. The last four bars slow down. The musical **Click** starts on. Toggle it in the section strip. It follows the score and leaves the last bar silent underneath three natural harmonics over low E. **Groove** starts at Half for the demo. The two audition settings stay with the open editor as you skip between sections and do not change the host’s Groove parameter. The portrait and controls show each section’s temporary settings. Stop restores your previous setup. **Keep sound** copies the patch, electronics, contact, mute and effects to the active slot. The featured player stays with the song.

Hover over the section menu to see the genre and a listening cue. The demo score gives each string in a grip its own velocity where needed. The player then applies its normal stroke pattern. At bar 17, listen for the tune above the softer inner strings. At bar 21, As written lets the two notes of each double stop sound together. At bar 25, a longer strum rings under the octave answer. At bar 33, a low E gallop sets up the B♭–A answer. At bar 37, the fretting hand hammers the middle note and the other hand taps the high reach. The last bar of Two Hands doubles the subdivision for three beats, then lands on F♯. At bar 42, listen for six notes in the final beat of the fusion run. At bar 45, a high B rings over changing bass notes and a shared wooden body colours the glassy strings. At bar 53, All Down varies the pick position, edge and fret pressure. Punk Drive plays 62 downstrokes from twelve held chords. Try Keep sound and select The Driver in slot III to play that tone and style from MIDI.

For a quick effects comparison, choose **Open voicings** and **The Fingerpicker · Travis Roll**. Start with Room set to Dry. Try Classic Four on a ringing chord, then turn Phaser off. Switch Delay between Dotted 1/8 Mono and Dotted 1/8 Stereo at the same amount to hear the echoes move from the centre to alternating sides. Digital Slap adds a short sixteenth-note triplet. Tape 1/4 repeats on the beat and loses brightness with each pass.

In **Full Tour**, listen for Funk Sweep at bar 9, Digital Slap at 21, stereo dotted eighths at 29, Slow Drift phasing at 41 and the three touch harmonics in the last bar.

## Palm Mute and Contact Sounds

These two VST3 controls live under **Picking**. Each preset sets their starting values. You can automate both controls. Double-click Palm Mute to reset it. Choose one of three buttons for Contact Sounds.

**Palm Mute** controls pressure near the bridge during a pick. With **As written**, try 0% for an open attack, 35% for light pressure and 100% for a tight, percussive note. For the fourth take of the picking study, hold 100% on the repeated low E and drop to 0% on the accents. Changes also damp ringing notes. Lifting the hand lets the remaining vibration ring.

At 0% each player keeps their own palm movement. The Driver leans into repeated bass notes. The Minimalist damps the bass more lightly. The Fingerpicker mutes the thumb and leaves the melody open. The Romantic stays open. The Funk Player puts the most pressure on quiet strokes. The Tapper controls low notes most firmly in Metal. Increasing the control adds pressure up to the same firm 100% limit for every player.

**Contact Sounds** adjusts the edge of the pick, hammer-on, pull-off and tap attacks, plus the fret buzz at release. The initial string excitation still drives the note at all three settings. Changing Player leaves this setting alone.

| Contact Sounds | Host value | Attack | Fret contact on release |
| --- | ---: | --- | --- |
| Off | 0% | Softened | None |
| Half | 50% | Half the difference between Off and Full | 25% of the original experiment |
| Full (default) | 100% | Original | 50% of the original experiment |

Attack and release read the switch separately. The attack control reduces the upper partials at the pickup during the first 14 ms, leaving the underlying vibration intact. The release model only produces contact when a fretted string has enough movement to hit the receding fret. A held pedal delays release until the pedal lifts.

Contact Sounds keeps the former Fret Lift parameter ID and position. Earlier continuous values and automation resolve to the nearest step. Projects predating Fret Lift load with Contact Sounds off. Palm Mute keeps its independent pressure control.

## Finger vibrato

In the VST, straight notes use **Push Up**. The finger adds tension and returns to the fretted pitch. On a raised note, **Relax & Return** releases some of the bend and comes back up to the target. The available bend limits how far the finger can relax. A slide changes fret position and leaves no bend to release.

The player or mod wheel starts a separate gesture on each string. Rate sets the usual speed and Depth sets the maximum excursion at full wheel. Timing, width and the point of greatest pressure vary with each movement. Try holding two fretted notes on separate MPE channels, raising one pitch and adding CC1 on channel 1. The two notes move in opposite directions.

In **Dead Stop**, listen for the wide D♯ to E in bar 2 and the gentler A♯ to B in bar 4. Both bend a half step and use Full Fret Grind just for those notes. The double stops stay straight.

## Fret Grind

Under **Picking**, set **Fret Grind** to **Half** and hold a fretted note with **The Romantic → Singing Lead**. Compare the end of the note at Off, Half and Full. Or choose **As written** and raise the mod wheel. A wider or faster vibrato produces more fret texture. The pitch curve stays the same.

As a finger moves sideways, the model slows some of the decay in the first three harmonics and feeds irregular impulses into higher harmonics. The amount follows movement, pressure and remaining string energy. Split Bend and MPE member bends affect only the moving string. The contact dies away when a bend stops moving. Open strings, longitudinal slides and the global whammy bar add no grind.

Fret Grind has its own automatable parameter, with Off, Half and Full at 0%, 50% and 100%. New instances start at Full. Each project remembers its setting across player and sound changes. **Contact Sounds** still sets attack and release texture independently.

## Original listening study

[player-study.mp3](audio/player-study.mp3) · [player-study.mid](audio/player-study.mid)

The MIDI is four bars in 4/4 at 100 BPM, all at velocity 88. Two bars of half-note chords (Em7, Cadd9, G, Dsus4) lead into a low eighth-note riff and a rising melody that settles on B. Each ten-second clip uses the browser model's Steel String sound with the built-in strum and stroke bias disabled. The gestures were scripted for this comparison and the takes matched for average signal level. These scripted examples predate the real-time VST preview. Its players choose their own strings and gestures.

| Start | Take | Listen for |
| --- | --- | --- |
| 0:00 | As written | Simultaneous chords and even attacks. |
| 0:10 | The Driver, straight | Short downstrokes, lighter treble returns and a clipped bass line. |
| 0:20 | The Driver, in the pocket | Same gestures, pitches, velocities and gates in beats. Only the timing map changes. Compare the low riff at 0:15 and 0:25. |
| 0:30 | The Minimalist | Low notes ring beneath a sparse answer on the high strings. The lead connects more closely and leans into the last note. |
| 0:40 | The Fingerpicker | Thumb and top line start together, then the inner voices fill the gaps. A little vibrato arrives very late. |

The low riff stays in guitar register so the sound is constant. Repeat it with Pick Bass for the bass listening test. The MIDI contains the written notes alone. The study pins the string choices, so automatic mapping and the patch's own strum can change what you hear when you import it.

## Keeping the controls simple

Player and Player Mode choose timing, touch and activity together. Palm Mute and Contact Sounds remain available for directing a particular passage.

## The player's clock

Imagine stretching a beat like a piece of tape while holding its ends still. A point that started a little after a sixteenth moves with the tape. It never has to be classified as a sixteenth. An eighth delayed by 36 ms is only one point on that curve.

At 100 BPM a quarter note lasts 600 ms. The Driver comparison uses the following illustrative map, where x runs from 0 to 1 across one quarter note.

    performed time in ms = 600 x + 36 sin²(π x)

| Written position | Straight | Played |
| --- | ---: | ---: |
| Downbeat | 0 ms | 0 ms |
| Sixteenth | 150 ms | 168 ms |
| A little later | 168 ms | 189.4 ms |
| Eighth | 300 ms | 336 ms |
| Last sixteenth | 450 ms | 468 ms |
| Next beat | 600 ms | 600 ms |

The first half takes 336 ms, the second takes 264 ms. The local tempo returns to 100 BPM at both ends. Inverting the offset makes the player push the eighth instead. The Minimalist adds a slower movement over the whole bar, so even the interior beats can move. A two-bar shape could carry a phrase across a bar line.

For the actual instrument, store the curve in fractions of a beat. Start with a few presets. Later, let the musician draw tempo points as in Bitwig. Matching the start and end BPM alone does not guarantee the right total duration. Integrate the time per beat and balance the speed-up and slowdown so the cycle ends on time with a smooth join. Check the combined curve always moves forward. The host owns project tempo, including its ramps. Apply the player's curve locally in musical time and convert to samples as the host advances.

Map the intended attack and release, then apply the player's gate and physical string spacing once. A 7 ms pick sweep should still feel like the same hand at a slower tempo. In live playing, a newly received note cannot sound earlier than its arrival. Use a delay-only curve for incoming notes, or limit early moves to gestures we already know about.

## Development roadmap

1. **Follow Bitwig.** Read the playhead in [Plugin.cpp](../native/Plugin.cpp) at each audio block. Capture beat position, BPM, meter, bar start, loop bounds and transport state when available. Preserve sample offsets. Test ramps, loop wraps, mid-song starts, transport stops and offline bounce. Fall back to direct playing if timing is unavailable. Leave the internal demo clock alone.
2. **Give one player a recognizable touch.** Add a small performance layer before [Engine.h](../native/Engine.h). Compare the Driver and the Minimalist on the same single-note riff. Use beat strength, recent intervals, note overlap, elapsed hold time and rests. Respect written accents. Play repeated notes with alternating weight, leave fast passing notes clean and let a settled melody note grow into vibrato. Keep automatic expression per string so the bass does not wobble with the melody. Manual pitch, CC1, stroke cues and MPE take precedence.
3. **Give the player a pocket.** Compare straight and curved versions of the exact same gestures. Begin with one beat and one bar. Verify the off-grid example above and check against a click after 100 bars. Add a modest fixed playback buffer only when early attacks or advance knowledge of a transition are needed. Report its latency to the host. Keep the live path available.
4. **Interpret held chords.** Recognize a group, choose one grip using [Mapper.h](../native/Mapper.h) and let a virtual picking hand continue through silent subdivisions. A downstroke can miss the strings and still set up a light upstroke. Start on the written attack, schedule each follow-up only while its source notes remain held, and cancel stale strokes on release or harmony change. On a one-beat hold, try a low accent and a light treble answer on the “and.” On a two-beat hold, add a short stroke on beat two and sometimes leave the last eighth empty. Respect already written rhythmic detail and rests.
5. **Carry the personality across parts.** Add the Fingerpicker, then compare all three players on bass, chords and lead. Infer the role from register, polyphony, density and continuity, with an optional role override for ambiguous passages. Avoid switching roles for each stray single note. Explore same-string slides alongside the current hammer-ons and pull-offs. Let a player favor one string for connected notes or change strings for a cleaner attack.
6. **Rehearse and remember.** Capture one pass, plan phrases away from the audio thread and offer a repeatable take. Give the musician a way to keep a good take, clear it or request a different variation. Test that a saved take survives reopening, seeking and bouncing.

## What the player can know

| Mode | Information available | Example |
| --- | --- | --- |
| Live | Current input, recent history, held notes and elapsed time | Start clean. Add vibrato only if the note lasts. |
| Buffered playback | A short, fixed amount of upcoming input, paid for in latency | See a neighboring attack, soften a re-pick or anticipate a beat within the buffer. |
| Rehearsed | A previous pass over the passage, matched to host beat positions | Choose a grip that sets up the next chord, leave room before a pickup or shape a run toward its peak. |
| Imported MIDI | Complete notes, lengths and rests before playback | Make a full first-pass plan without waiting for a loop. Use a dedicated score source to avoid doubling incoming MIDI. |

**A useful first rehearsal.** On pass one, a two-beat chord gets a light final upstroke. The player hears that the next phrase actually starts with a pickup just before beat three. On pass two, the player leaves out the upstroke, releases the low strings sooner and keeps a common finger in position. The pickup now has room. That is the kind of improvement worth remembering.

Store the source in beats, separate from the interpretation. Match note groups, offsets, durations and relevant controls as playback proceeds. Treat the cache as a prediction. A new clip can occupy the same timeline position. On divergence, cancel pending generated events, return to live interpretation and refresh the affected phrase. Never play a new pitch purely from an unconfirmed prediction in follow mode. A truly early attack on an unseen note requires buffered input or an explicitly selected score.

Keep the take deterministic by player, phrase position and variation seed. Preserve the chosen plan or its reproducible inputs in project state. Avoid silent changes on every loop. Use bounded event queues with source-note ownership. Test release, sustain, panic, same-key repeats, player switching, missing timing, seek and buffer-size changes. Never gather or strum a planned stroke a second time.

## Host references

- [VST3 ProcessData](https://steinbergmedia.github.io/vst3_doc/vstinterfaces/structSteinberg_1_1Vst_1_1ProcessData.html) supplies the current block's input events. [ProcessContext](https://steinbergmedia.github.io/vst3_doc/vstinterfaces/structSteinberg_1_1Vst_1_1ProcessContext.html) describes host timing.
- [JUCE PositionInfo](https://docs.juce.com/master/classjuce_1_1AudioPlayHead_1_1PositionInfo.html) exposes optional timing fields. [AudioProcessor](https://docs.juce.com/master/classjuce_1_1AudioProcessor.html) reports latency.
- [Bitwig's 6.2 beta notes](https://downloads.bitwig.com/6.2%20Beta%201/Release-Notes-6.2-Beta-1.html) describe ARA for Arranger audio clips. The plan makes no assumption of direct access to a MIDI track's future notes.
