# Six String Theory · Listening guide

Open **SixStrings.html** in the checkout using Chrome. After editing,
refresh the same page. To make a portable copy, run
`node scripts/render.mjs` and open **dist/SixStrings.html**.
That command also makes the single-note study and a 24-second Wire
comparison in Pluck, Hold, Climb order. The generated files stay local.

For a consistent MIDI permission in desktop Chrome, run
`node scripts/serve.mjs` from the project root and open
[Six String Theory](http://127.0.0.1:3188/). This serves the current editor
and engine from the checkout. Stop the server with Ctrl+C.

## Space

Select **Space** in the footer between the playing status and keyboard
hint. New tabs start **Dry**. Pick **Booth** for short, close reflections,
**Studio** for a little distance, **Small Hall** for a longer decay or
**Large Hall** to let the sound linger across rests. Try **Fingerstyle**
on **Nylon Parlor** with **Studio** at 22%. Double-click the amount to
return to 22%. The amount is disabled in Dry.

Dry and 0% both bypass the room. The setting stays in this tab across
refreshes, A/B and preset changes. It stays out of
saved sound banks. Stop lets the tail decay. **Mute all** clears it.
Output controls the combined level. Guide examples stay dry.

## Re-pick

Choose **Re-pick** and **Bare Wire**. The first bar repeats low E
without gaps, the second changes frets and the last two repeat chords.
Listen to the soft notes between accents. Try **Copper Key** for a
hammer strike or **String Choir** for more sustain.

## Controllers

Play **Open voicings** with **Across the Neck** and open **MPE / MIDI CTRL**
in the footer. The highlight shows the active input mode, even when the
panel is closed. Choose **MPE** or **MIDI** in the panel. To connect a
keyboard, click **Enable MIDI input** and select the device. Select
**MIDI off** to disconnect. Press Escape or click outside to close the
panel. All controller settings remain active while hidden.

Drag the pitch wheel left and release. Set **Spread** to 0%
for a parallel bend, then 100% to hear the high strings dive further.
The board shows the shift in cents. Down and Up start at 12 and 6
semitones. Set both to 2 for a conventional two-semitone wheel.

Raise **Mod wheel** (CC1) to hear vibrato. **Rate** starts at 5.5 Hz
and **Depth** at ±40 cents with the wheel fully up. Double-click the
mod wheel to clear it. Whammy only switches the shared pitch wheel.

Use **MIDI** for a conventional keyboard or **MPE** for a lower-zone
controller. Set **Per note** to match its bend range (default ±48).
Channel 1 controls the global wheels. Play notes on separate channels
2–16 to bend one while holding the others steady. Changing sounds keeps
the input settings. **Mute all** also resets the wheels.

## Octave

Below the fretboard, choose **0** for written pitch, **−1** for bass
or **−2** for sub-bass. Play **Bass steps** and switch while it loops.
The same strings and frets play at each setting. The labels show the
sounding notes. Presets save this setting. Pick Bass and Flatwound
start at **−1**.

In Switchback, jump to **09 · Low road** at 0:19 to hear Pick Bass
reach E1. The next section returns to written pitch at bar 13.

## Switchback

Select **▶ Preset tour** beside the loop suggestions. This original
64-bar performance runs once in about 2:30. Each four-bar section
loads a factory sound on the audio clock. Use the arrows or the menu to
jump between sections. The number beside each title is its first bar.

Watch the live BPM as the opening moves from 94 into the bass groove.
The dulcimer pushes up to 115. The sustained middle slows down, then
Seven steps accelerates into Glass run. The final chord settles at 76.
Standalone loops keep their fixed tempos, including Fingerstyle at 104.

First light and Home use Across the Neck at 42% width so both ears
hear the first string. Keep sound retains this narrower setting.
Selecting the factory preset still gives 100% width.

Watch **Space** in the footer. First light and Low road are dry.
Most of the tour uses Booth or Studio. Compare String Choir at bar 29
(Small Hall, 28%) with its return at bar 57 (Large Hall, 38%). Home
brings the strings close again in Booth at 12%. You can adjust Space
up to 40% until the next section. Stopping, finishing or choosing
**Keep sound** restores your previous room and amount.

| Bars | What to listen for |
| --- | --- |
| 1–4 | The B–D–E hook answers open Em(add9), Cmaj7, G and Dsus2 shapes. |
| 5–8 | Fingerstyle on Nylon Parlor. Follow the alternating bass underneath the syncopated high strings. |
| 9–16 | The thumb gives way to the octave-down bass riff, then clipped funk. |
| 17–32 | Low gear starts with the short fibre plucks of Dry Pulse. A dulcimer run leads into Six Currents and String Choir. |
| 33–48 | Delayed harmonic touches lead into feedback. Seven-note figures shift across the beat. |
| 49–64 | The hook returns an octave higher on harp. A wide strum and choir lead back to a final E major add9. |

The square Stop button and the natural ending restore the original
sound and phrase. Use **Keep sound** before a section ends to take its
current settings into your active slot. **Return** brings your previous
sound back. Selecting a regular phrase never changes presets.

Choose **Fingerstyle** in the phrase menu and try **Nylon Parlor** to
repeat bars 5–8. The thumb plays quarter notes on the three bass
strings. The index plays the quieter G string answers. The middle
and ring fingers carry the tune on B and high E. The thumb and a
finger can pluck together even with strumming enabled.

| Bar | Left hand, low E to high E | Thumb notes |
| --- | --- | --- |
| 5 | Em 022000, adding D and F♯ on top | E, E, B, E |
| 6 | Cmaj7 x32000, moving the bass to G | C, E, G, E |
| 7 | G 320033, releasing the top notes in turn | G, D, B, D |
| 8 | Am7 x02010 to B7 x21202, then a D♯ pickup | A, E, B, D♯ |

The live mapper prefers nearby frets across a whole chord, including
notes still held and notes waiting in a strum. Open strings are free.
It can still play wider shapes when needed to preserve incoming pitches.
Switchback also specifies strings for passages that need to leave a
particular string free for the next note.

## Animated guide

Select **▶ Guide** for a 20-second overview. Ten further chapters each
compare three to seven sounds, five seconds each. Select an example to play it again,
pause to study a diagram, or scrub to a particular moment. **Control
reference** opens the written instructions. Close the guide to hear
the live instrument again. If a phrase was running, its clock has
continued in the background.

Each chapter renders locally from the same synth as the live instrument.
The illustrations use its measured string assignments, partial levels
and plate response, with motion slowed and magnified for visibility.
Examples use their own settings and follow the main Output slider.

## Knob displays

Play **Open voicings** with **Across the Neck**. Each attack lights one
amber filament in **Force**. **Position** shows the contact on each of
six strings, with bass at the bottom. **Ring** follows the energy left
in the strings. Hold Z to damp them and watch the ripples fade.

Try **Quick Swell** to see the blue **Feed** spiral build and **Six
Currents** for violet **Side modes**. The strongest partner sets the
drift speed, slowed twentyfold. The orange pointers show base settings.
The displays stay still at rest and with reduced motion enabled.

## Upper beats

Select the **Side modes** phrase, then choose **Wire · Original** under
**Try with loop**. Switch between the three Wire sounds while the first
high E rings. Only the upper beat curve changes. Listen again as the
single note becomes a pair, an arpeggio and a chord.

In **Banks → Side modes**, all eight sounds use 200% depth. Compare
**Close Unison** at 14% spacing with **Wide Brush** at 185%. **Glass Tide**
sweeps spacing once every 6.25 seconds. **Spinning Wire** sweeps 1.4 times
per second. Change the phrase next to Play to hear any sound on another
loop. The guide's **Side modes** chapter also compares all three curves.

Try **Bare Wire** on **Same pitch** with **Side modes** at 200% and
**Spacing** at 100%. Open **Fine tune** under **Side modes**. Switch
from **Original** to **Smooth** during the first sustained high E. The
fastest active pair slows from about 40 Hz to 12.5 Hz. **Slow** takes
it to about 7.4 Hz. Listen again as the lower notes join. Keep the
setting you like when saving your patch. The readout follows the string
in Motion, and hovering a partial shows its individual gap.

## String spread

For a gentler spread, try **Long tones → String Choir** on **Open voicings**.
Mix alternates close and wider pairs. A separate 0.27 Hz LFO takes Side modes
from 116% to 180%. Open **Side modes → Fine tune** and bypass the pairs
while a chord rings to hear what they contribute.

In **Guide → 10 Modulation**, select **LFO chord**. All six bars rise
and fall together as the chord rings. Compare **Straight**, **Invert**
and **Mix** over the same downstroke and upstroke. The bars show spacing
on each string. The ripples below them show the string motion.

Play **Open voicings** with **Side modes → Six Currents**. Open **Fine tune**
under **Side modes** and click the bars beside **Spacing**. Toggle **On**
to hear the chord with and without the spread. Try each pattern as it rings.

The icon beside **On** switches between a sine LFO and six bars for Spread.
The same icon stays beside the control when you close the panel. Violet
means active. **Amount** sets the depth around the control's centre.
**Straight** rises from low E to high E, **Invert** falls, and **Mix**
alternates wider and narrower offsets starting below centre. The six
readouts follow the strings even when you reverse the strum.

Each per-string control can use one source at a time. Changes to attack
settings take effect on the next stroke. Shared controls keep their LFO.

## Quality

Choose **Full** or **Economy** below **Partials**. **Full** is the default. **Economy**
reduces the upper partials and display updates. It keeps all six strings,
all plate modes, the same note timing and all modulation. Switch during
a loop and listen to the next attacks. Bright strikes and deep side modes
make the difference easiest to hear. The browser remembers your choice
across sounds. The listening guide always plays in Full.

Run `node scripts/benchmark.mjs` for a comparison or add
`--verify` for a fresh attack and sustain comparison at written pitch
with Upper beats set to Original and string spread disabled. Separate
waveform tests in test-engine.mjs cover re-picks, which intentionally
changed in 0157. The 0143 engine is included as a frozen test fixture.

## Preset banks

Open **Banks** beside the sound name. Choose a bank or search across
the 55 browser sounds or 64 VST sounds and your own. Select a row to load it in the
active A/B slot. Use Play in the browser to compare while the current
phrase loops. **Done** keeps your choice. The arrows beside the sound
selector step through that bank. **Return** restores the starting sound,
including edits, until you save or start comparing from another edit.

Each loop has three suggestions under **Try with loop**. Choosing a
loop only changes the notes. A sound takes effect when you select it.
Try **String crossing** with Nylon Parlor, Touch Carousel and Tin Roof.
In **Workshop**, compare Bare Wire with Side Pairs, or One Bridge with
Six Bridges. In **In motion**, Everything Moves uses all 29 destinations.

Choose **Save** and enter a new name. To update a personal sound, keep
its name and choose **Update existing**. To delete it, select the saved
sound in **Banks** and confirm **Delete**. The working settings remain
in the editor. Factory presets are read-only. An asterisk marks edits.

**My sounds** stays in the current browser profile at the current address.
Use **Export** for a JSON backup before clearing site data or changing
machines. **Import** merges a backup. Identical presets are skipped and
conflicting names receive a numbered suffix. A bank contains sound and
playing settings, including oscillator assignments. Output level, loop
and MIDI device remain independent.

## Try it yourself

1. A fresh tab opens on **Workshop → Across the Neck** with **Open voicings**.
   Press Play to hear a downstroke travel from low to high. Compare
   **Concert Harp** and **String Choir** for longer tails. Try **Nylon
   Parlor** in Traditional for a gentle alternating strum. The six dots show the
   selected frets. Amber marks fresh contact. Mint marks a held string.
   Set Motion to a specific string to follow it through every chord.
2. Try **Held single**. Change Feed and Ring while it sounds. Compare
   Hold and Climb. Move the contact marker for the next attack. Select
   Fibre, Wire or Glass, then open Fine tune under Position to adjust
   stiffness or under Ring to change the loss of upper partials.
3. Stop the phrase. Play A S D F G H J K for C3 to C4, with W E T Y U
   as the accidentals. Hold a chord or click a particular fret. Compare
   the same E4 at open high E, B fret 5 and G fret 9.
4. Use the top menu for sounds and the Play menu for phrases. Copy A to
   B, edit one side and compare. The editor keeps both edits, the selected
   phrase and detail panel on refresh in the same tab when session storage
   is available. Playback and MIDI connections start off. MIDI input
   requests browser permission only when enabled. Choose a keyboard for
   note on, note off and velocity in the current range E1 to E6.
5. Play **Copper Key** and hold an A below middle C. Sweep **Side modes**
   from 10% to 50%, past the violet tick at 100% and up to 200% for deeper
   beating. Open **Fine tune** below that dial and lower
   **Spacing** to 50% for half-speed beating. **Bypass** preserves your
   amount and spacing. The violet bars show the side resonances.
6. In **Motion**, toggle **Sides ×64** to compare the violet overlay with
   the combined mint trace. Hover over a bar in **Partials** to isolate its
   partner visually. The Hz readout follows the strongest partner when
   the pointer leaves. Dragging the string still sets the contact point.
7. Choose **Feather Tap** and **Held single**, or hold a key for two seconds.
   Under **Feed → Fine tune**, try **Swell level** at 40% and 80%. Keep
   Feed at 100% and compare Force at 1% and 80%. A softer attack takes
   longer to reach the same target. Zero force on a resting string is silent.
   Switch Sustainer to **Hold** to hear the touch-dependent version.
8. **Held only** damps released notes quickly while allowing a held key
   mapped to an open string. **Fretted only** also removes open strings.
   Try E4 on open high E and on B fret 5. The mapper looks for fretted
   alternatives for unpinned notes. Unplayable notes are counted as unassigned.
9. Try **Harmonic Touch** on **Held single**. The finger touches the midpoint shortly after the pluck.
   The timing varies around a 29 ms delay. Try ⅓ and ¼. In Manual, hold
   **Z** or **Touch**. Drag the pink handle or Shift-drag across Motion.
   Hold applies sustained contact after the delay. Full stop silences the
   entire string after the delay regardless of contact pressure or point.
10. **Quick Swell** triples feedback growth speed. Swell level now sits
    below Sustainer as well as in Feed detail. Moving it selects Feedback.
11. In **Stereo**, play **String crossing**. Start with **Pan** centred
    and move **Width** from 0% to 100%. The six dots at the right of the
    fretboard show the positions. Low E moves left, high E moves right.
    Pan moves the group, narrowing the spread near the edges. Double-click
    both sliders for centred mono. Width is saved with the sound.
12. Above Damper, change **Picking** from **Manual** to **Strum**.
    Choose **Long · 30 ms** and **First key**. Hold
    a chord on the MIDI keyboard and check the key count and spread.
    Try **Short · 5 ms** for tighter groups. First key attacks immediately
    and reserves its string. Whole chord waits for the entire group, then
    sweep in physical string order. Per string sets the gap between
    attacks. Try **Open voicings** to hear a written chord strummed on
    the beat. Manual restores direct playing and hides the timing row.
    Switching back to Strum recalls the previous window, start and gap.
13. In **Manual**, choose **Alternate** under Direction and try
    **String crossing**. Move **Force balance** left to favour downstrokes
    or right to favour upstrokes. At either end one direction gets 150%
    of the original force and the other gets 50%. Double-click for even.
    Try **Open voicings** with Strum on. Each chord counts as one stroke.
    Use **Whole chord** for a strict sweep on live keyboard chords.
14. Under **Next**, click **Down** or **Up** to cue one stroke. The button
    stays orange until you play it or click again to cancel. Alternate resumes
    with the opposite direction. Fixed Down or Up returns to that setting.
    Each built-in loop starts down in Alternate unless a cue is waiting.
    For Bitwig, route both notes and stepped MIDI CC 20 pulses to a MIDI
    port selected in Chrome. Send 32 for down (1–63) or 96 for up (64–127)
    just before the note or chord. Return to zero between pulses. Zero
    leaves the cue armed. Mute all clears it.
15. Choose **Moving Touch** and **String crossing**. Watch the hollow
    orange marker travel to the next contact while the pink damper moves
    independently. Hold one note to isolate the moving damper, then play
    repeated notes to hear the changing pluck. In Manual, hold Z to make
    contact. Halfway up Pressure gives 20% pressure.
16. Click the wave or bars beside a slider or dial to open modulation.
    A new assignment starts with a gentle sine sweep. Violet means active.
    Adjust **Amount** and **Speed** (0.02–10 Hz). At 100%, the peak
    offset is half the control range, clipped at the ends. The control
    itself sets the centre. Close the row to keep the oscillator running.
    Click **On** to bypass it without losing its settings.
17. In **Timed touch**, Delay and Duration give short times more travel.
    Their midpoints are 190 ms and 141 ms. Focus either slider and use
    the arrow keys for 1 ms adjustments. Double-click for the preset value.

18. Try **Cedar Table**, **Poly Keys** and **Silver Sheet** with
    **Open voicings**. Hold the material fixed and compare **Shared**
    and **Separate**. Drag the mount diagram or move **Mount spread**
    from 0% to 100%. The dots show local vibration and the Hz label
    shows the lowest resonance of the unloaded plate.
19. **Material** blends wood at 0%, plastic at 50% and metal at 100%.
    Larger Size lowers the resonances. Greater Thickness raises them.
    **Coupling** sets how much energy passes between strings and plate.
    **Body mix** at 100% isolates the plate. At 0% the strings still
    feel its load. Select **Off** for the original disconnected sound.
