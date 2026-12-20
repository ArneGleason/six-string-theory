import {mkdtempSync,readFileSync,rmSync} from 'node:fs'
import {tmpdir} from 'node:os'
import {join} from 'node:path'
import {execFileSync} from 'node:child_process'
import assert from 'node:assert/strict'
const code=['engine','perform'].map(n=>readFileSync(new URL('../src/'+n+'.js',import.meta.url),'utf8')).join('\n')
const {factory,Instrument}=Function(code+';return {factory:presetStore().factory,...sixStringModel()}')()
const dir=mkdtempSync(join(tmpdir(),'sst-'))
let data
try {
  const file=join(dir,'capture.raw')
  execFileSync(process.argv[2],[file])
  data=readFileSync(file)
} finally {rmSync(dir,{recursive:true})}
const audio=new Float32Array(data.buffer,data.byteOffset,data.length/4)
let cursor=0
const notes=[40,47,52,56,59,64].map(pitch=>({pitch,id:pitch,velocity:100/127,channel:1}))
const names=['Wire Bloom','Six Bridges','Everything Moves','Re-pick + quality','Booth','Studio','Small Hall','Large Hall','Room transitions']
console.log('case,initial_mode,relative_error_db,peak_error,energy_from_block_875')
for(const [i,name] of names.entries()) for(const economy of [false,true]){
  const patch=factory.find(s=>s.patch.name===names[i<3?i:0]).patch
  const synth=new Instrument(i===8?44100:48000,{...patch,economy,volume:75})
  const space=(room,amount)=>synth.message({type:'space',room,amount})
  if(i>=4)space(i===8?'Studio':name,65)
  const l=new Float32Array(128),r=new Float32Array(128)
  let energy=0,error=0,peak=0,tail=0
  for(let b=0;b<3000;b++){
    if(i===8&&b===170)space('Large Hall',48)
    if(i===8&&b===462)space('Booth',29)
    if(i===8&&b===595)space('Dry',0)
    if(i===3&&[240,480,720].includes(b))for(const {id} of notes)synth.message({type:'off',id})
    if(i===3&&b===480)synth.message({type:'patch',value:{economy:!economy}})
    if(!b||i===3&&[240,480,720].includes(b))
      for(const n of notes)synth.message({type:'on',notes:[n]})
    if(b===(i>=4?750:2250))for(const {id} of notes)synth.message({type:'off',id})
    synth.render(l,r)
    for(const ch of [l,r])for(const x of ch){
      const y=audio[cursor++],d=x-y
      assert.ok(Number.isFinite(y)&&Math.abs(y)<.95)
      error+=d*d;energy+=x*x;peak=Math.max(peak,Math.abs(d))
      if(b>=875)tail+=y*y
    }
  }
  const db=10*Math.log10(error/energy)
  console.log([name,economy?'Economy':'Full',db.toFixed(2),peak.toPrecision(4),tail.toPrecision(4)].join(','))
  assert.ok(energy>0&&db<(i===2?-55:-90),name+' relative error '+db)
  if(i>=4&&i<=7)assert.ok(tail>1e-7,name+' lost its tail')
  if(i===8)assert.equal(tail,0)
  if(i<4)assert.ok(tail>1,name+' ended early')
}
assert.equal(cursor,audio.length)
