// Stable local origin for keyboard permission. Refresh to hear source edits.
import {createServer} from 'node:http'
import {readFile} from 'node:fs/promises'

const files=new Map([
  ['/', ['../SixStrings.html','text/html']],
  ['/src/editor.css',['../src/editor.css','text/css']],
  ['/src/theory.css',['../src/theory.css','text/css']],
  ...['engine.js','perform.js','editor.js','lessons.js','theory.js'].map(name=>['/src/'+name,['../src/'+name,'text/javascript']])
])
createServer(async (req,res)=>{
  const file=files.get(req.url.split('?')[0])
  if(!file||req.headers.host!=='127.0.0.1:3188'||!['GET','HEAD'].includes(req.method)){
    res.writeHead(404).end()
    return
  }
  try{
    const data=await readFile(new URL(file[0],import.meta.url))
    res.writeHead(200,{'Content-Type':file[1]+'; charset=utf-8','Cache-Control':'no-store',
      'Permissions-Policy':'midi=(self)','X-Frame-Options':'DENY'}).end(data)
  }catch{
    res.writeHead(500).end('Could not read '+file[0])
  }
}).listen(3188,'127.0.0.1',()=>console.log('Six String Theory on http://127.0.0.1:3188/'))
