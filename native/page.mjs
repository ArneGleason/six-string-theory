import {readFileSync,writeFileSync} from 'node:fs'
const read=file=>readFileSync(new URL('../'+file,import.meta.url),'utf8')
// The host only serves the embedded page. Keep the typeface and its notice
// in those same bytes, independent of installed fonts and network access.
const font=readFileSync(new URL('fonts/chakra-petch/ChakraPetch-SemiBold.ttf',import.meta.url),'base64')
const fontStyle=`<style>
/* ${read('native/fonts/chakra-petch/OFL.txt')} */
@font-face{font-family:"Chakra Petch";font-style:normal;font-weight:600;src:url(data:font/ttf;base64,${font}) format("truetype")}
</style>`
// Keep the desktop control arrangement in the plug-in at every scale.
// Dialogs and the standalone browser still respond to viewport changes.
const panelStyle=css=>css.replaceAll('@media(', '@container instrument (')
const source=read('SixStrings.html')
const room=source.match(/<div id="ambience"[\s\S]*?<\/div>/)[0]
const output=read('native/output.html').replace('<!-- room -->',room
  .replace('class="row"','class="row pedal"').replace('>Space<','>Room<').replace('Space amount','Room amount'))
const scopeMenu=`<label class="scopeMenu">Load<select id="libraryScope" aria-label="Preset load">
  <option>Full chain</option><option>Through amp</option><option>Sound only</option>
</select></label>`
const html=source.replace(room,'')
  .replace('</head>',fontStyle+'</head>')
  .replace(/<link rel="stylesheet" href="([^"]+)">/g,(_,file)=>{
    const css=read(file)
    return '<style>'+(file==='src/editor.css'?panelStyle(css):css)+'</style>'
  })
  .replace('<main>',`<div id="instrument">
    <div id="panelScroll" tabindex="-1"><div id="panelBounds"><main>`)
  .replace('</main>','</div><style>'+read('native/panel.css')+'</style>'+
    ['backlight','performance'].map(name=>'<style id="'+name+'Style">'+read('native/'+name+'.css')+'</style>').join(''))
  .replace('<footer>',output+`</main></div></div>
    <div id="scrollCues" aria-hidden="true"></div>
    <div id="panelRail" role="scrollbar" aria-label="Instrument controls" aria-controls="panelScroll"
      aria-orientation="vertical" aria-valuemin="0" aria-valuenow="0" tabindex="0" hidden>
      <div id="panelThumb"></div>
    </div>
    <footer><span id="noteIndicator" role="img" aria-label="Note activity" title="Mint for incoming notes · Amber for auditions">
      <svg viewBox="0 0 16 16" aria-hidden="true"><path fill="currentColor" d="M6 3.4 14 1v10a3 2.2 -15 1 1-1.6-2V5L7.6 6.4v6a3 2.2 -15 1 1-1.6-2Z"/></svg>
      <i id="activity"></i></span>`)
  // Keep Groove outside both swappable rows and the tour's inert player strip.
  .replace('<div id="suggestions"',match=>`<div id="playerOptions" class="row">
    <label class="grooveChoice" title="Scale player swing and bar timing. Off keeps picking, dynamics and articulation. Independent of sound presets.">
      <svg aria-hidden="true" viewBox="0 0 24 20" fill="currentColor">
        <path d="M6 5 21 2v11h-1.8V5.7L7.8 8v8H6Z"/>
        <ellipse cx="4.6" cy="16" rx="3.4" ry="2.5" transform="rotate(-18 4.6 16)"/>
        <ellipse cx="17.8" cy="13" rx="3.4" ry="2.5" transform="rotate(-18 17.8 13)"/>
        <circle cx="11.3" cy="13" r="1.4"/>
      </svg>
      Groove <select id="groove"><option>Off</option><option>Half</option><option selected>Full</option></select>
    </label>
    `+match)
  .replace('<section class="neck">','</div><section class="neck">')
  .replace('<button id="closeLibrary"',scopeMenu+'<button id="closeLibrary"')
  .replace('<button id="play"',`<div id="audition" role="group" aria-label="Audition">
    <button id="play"`)
  .replace('<select id="phrase"',`<div class="loopChoice"><label for="phrase">Loop</label><select id="phrase"`)
  .replace('<div class="timeline">','</div><div class="timeline">')
  .replace('<button id="stop"', '</div><button id="stop"')
  .replace(/<span class="keys">.*?<\/span>/,'<span class="keys" title="Play keys A through K for C3 through C4"><kbd>A</kbd> – <kbd>K</kbd></span>')
  .replace('<button id="pitchToggle"', `<select id="editorScale" aria-label="Editor size" title="Resize the instrument window">
    <option disabled hidden selected>100%</option><option value="0">Fit screen</option>
    ${[75,85,100,115,130].map(n=>'<option value="'+n+'">'+n+'%</option>').join('')}
  </select><button id="pitchToggle"`)
  .replace('Switchback · 64 bars · 2:30','Full Tour · 64 bars · 7 players')
  .replace('<h2>Play Six String Theory</h2>', heading=>heading+`
<p>The note light in the footer flashes mint for incoming notes and amber for the built-in loops and tour. The portrait lights up on the player’s strokes. Hold a chord to see how the player turns one input into several attacks.</p>
<p><strong>Try the Chords bank.</strong> Each loop is a set of held chords. Start with Garage rock for power chords or Bossa nova for jazz changes. The chord appears beside the bar number. Hover over the loop to see the whole progression. Melodies and Bass lines supply written lines. Player studies feature a particular player and mode. Utility isolates notes for sound design.</p>
<p><strong>Meet the players.</strong> Loop Open voicings with As written. Keep the same sound and use the portrait menu to choose The Fingerpicker. Choose Travis Roll on the line below and listen for the bass alternating under the higher notes. Now try The Funk Player with Offbeat Stabs. Listen to the spaces between the attacks.</p>
<p>Try the same comparison on a held chord from your piano roll. Player and Player Mode also work on incoming notes. You can automate both in your DAW. As written turns the player off.</p>
<p><strong>The Driver.</strong> Choose Iron Heel. Hold a low E power chord for Tight Chug’s gallop. Now add the higher strings and switch to Punk Drive. The pick skims the low strings between wide downstrokes. Hold a chord at 120 BPM or slower for sixteenths, or above 120 for eighths. Set Groove below the player to Off to keep the accents and straighten the timing.</p>
<p><strong>The Architect.</strong> Hold a chord for Crosscut’s rolling eighths. The seven-note pattern carries across chord changes and loop wraps, coming back into phase at bar 29. Try Crosscut A or B with Angle Iron. Each plays one guitar. B enters a sixteenth later. Try Split Bend with a two-note grip. One fretted note bends up a semitone, or a whole tone on hard attacks. Glissando slides between adjacent notes that can share a fretted string. Try the matching loops with Angle Iron, Signal Flare and Endless Line.</p>
<p><strong>Fret Grind.</strong> New instances start at Full. Try a fretted note with The Romantic or raise the mod wheel, then compare Half and Off. Changing players or sounds keeps your setting. Listen for extra sustain and a faint rub as the finger moves. Split Bend and MPE bends work per string. The global whammy and open strings bypass it. Contact Sounds handles the attacks and releases separately.</p>
<p><strong>Banks → Load</strong> sets what changes when you browse sounds or automate Sound. Full chain loads everything in the Output strip. Through amp keeps your Phaser, Delay and Room. Sound only keeps the whole strip. To use external effects, set Phaser and Delay to Off and Room to Dry, then choose Through amp. A/B and Return restore complete snapshots.</p>
<p>Use the percentage menu at the bottom to size the panel. Fit screen uses the space available on this display. When the arrows appear, scroll with two fingers, the mouse wheel or the bar on the right. Drag knobs up or down, hold Shift for finer changes and double-click to reset.</p>`)
  .replace('Rate sets the speed and Depth sets the pitch swing at full wheel.', 'Rate sets the typical speed and Depth limits each movement. A straight note pushes up. A raised note relaxes and returns to the bend.')
  .replace('▶ Preset tour','▶ Full Tour')
  .replace('<span>PRESET TOUR</span>','<button id="tourClick" type="button" aria-pressed="true" title="Musical click for Full Tour only">Click</button>')
  .replace('Preset tour plays Switchback','Full Tour plays')
  .replace('Space follows you across sounds and A/B in this tab.', 'Each sound stores Pickup, Tone, Amp, Phaser, Delay, Room, Palm Mute and Contact Sounds. Your player, output, controller and quality settings stay with you.')
  .replace('Full Tour plays once', 'All loops follow Player and Player Mode. As written restores each loop’s original performance. Full Tour plays once')
  .replace('Jump to any section with the arrows or menu.', 'Jump to any section with the arrows or menu. Hover over the section menu for a listening cue. Click toggles the musical pulse. Groove starts at Half for the tour and returns to your setting on stop.')
  .replace('Choose a Space at the bottom','Choose Room at the end of the Output strip')
  .replace('Switchback sets','Full Tour sets')
  .replace(/First light and Home .*?full width\./,'The portrait shows the featured player. Turn Amp up from Off for a clean combo, then further for breakup. Tone shapes the sound going into the amp. Output at the top right sets the final level. Below the main dials, the signal runs through Pickup, Tone, Amp, Phaser, Delay and Room.</p><p>Choose a Phaser, Delay or Room preset, then adjust its amount underneath. Double-click an amount to reset it. Select Off or Dry to bypass. Classic Four sweeps two notches through the sound. Wide Stereo moves them separately on each side.</p><p>Delay follows the selected loop, the tour or your host tempo for incoming notes. Digital Slap uses a sixteenth-note triplet. Dotted eighths can echo in the centre or alternate left and right. Tape gives each quarter-note repeat a little less top end.')
  .replace('<section class="transport">',match=>match+panelStyle(read('native/player.html')))
  .replace(/<script src="([^"]+)"><\/script>/g,(_,file)=>{
    const before=file==='src/editor.js'?read('native/repertoire.js')+'\n'+read('native/panel.js')+'\n'+read('native/bridge.js'):''
    let source=read(file)
    if(file==='src/editor.js')source=source.replaceAll(/\b(localStorage|sessionStorage)\b/g,'vstStorage')
    return '<script>'+before+'\n'+source+'</script>'
  })
// MSVC limits the size of a string literal. Emit the same UTF-8 bytes
// with a terminating zero on all platforms, including non-ASCII controls.
const bytes=Buffer.from(html,'utf8')
const lines=[]
for(let i=0;i<bytes.length;i+=64)lines.push(bytes.subarray(i,i+64).join(',')+',')
writeFileSync(process.argv[2],'#pragma once\nstatic constexpr unsigned char page[]={\n'+lines.join('\n')+'\n0};\n')
