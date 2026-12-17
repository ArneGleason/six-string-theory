import {readFileSync,writeFileSync} from 'node:fs'
const read=file=>readFileSync(new URL('../'+file,import.meta.url),'utf8')
const html=read('SixStrings.html')
  .replace(/<link rel="stylesheet" href="([^"]+)">/g,(_,file)=>'<style>'+read(file)+'</style>')
  .replace(/<script src="([^"]+)"><\/script>/g,(_,file)=>{
    const before=file==='src/editor.js'?read('native/bridge.js'):''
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
