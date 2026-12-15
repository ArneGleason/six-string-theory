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
writeFileSync(process.argv[2],'#pragma once\nstatic constexpr char page[]=R"SSTPAGE('+html+')SSTPAGE";\n')
