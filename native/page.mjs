import {readFileSync,writeFileSync} from 'node:fs'
const read=file=>readFileSync(new URL('../'+file,import.meta.url),'utf8')
const html=read('SixStrings.html')
  .replace(/<link rel="stylesheet" href="([^"]+)">/g,(_,file)=>'<style>'+read(file)+'</style>')
  .replace('Switchback · 64 bars · 2:30','One More Turn · 64 bars · 6 players')
  .replace('▶ Preset tour','▶ One More Turn')
  .replace('Preset tour plays Switchback','One More Turn plays')
  .replace('Space follows you across sounds and A/B in this tab.', 'Each sound stores Space, Pickup, Tone, Amp, Palm Mute and Contact Sounds. Your player, output, controller and quality settings stay with you.')
  .replace('One More Turn plays once', 'All loops follow Player and Player Mode. As written restores each loop’s original performance. One More Turn plays once')
  .replace('Switchback sets','One More Turn sets')
  .replace(/First light and Home .*?full width\./,'The portrait shows the featured player. Turn Amp up from Off for a clean combo, then further for breakup. Tone shapes the sound going into the amp. Output sets the final level.')
  .replace('<section class="transport">',match=>match+read('native/player.html'))
  .replace(/<script src="([^"]+)"><\/script>/g,(_,file)=>{
    const before=file==='src/editor.js'?read('native/repertoire.js')+'\n'+read('native/bridge.js'):''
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
