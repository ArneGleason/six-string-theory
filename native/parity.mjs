import {readFileSync,rmSync} from 'node:fs'
import {execFileSync} from 'node:child_process'
import assert from 'node:assert/strict'
const code=['engine','perform'].map(n=>
  readFileSync(new URL('../src/'+n+'.js',import.meta.url),'utf8')).join('\n')
const vst=readFileSync(new URL('repertoire.js',import.meta.url),'utf8')
const {factory,Instrument}=Function(code+'\n'+vst+';return {factory:presetStore().factory,...sixStringModel()}')()
const [host,bundle]=process.argv.slice(2)
const file='sst-audit-'+process.pid+'.raw'
let data,names
try {
  names=execFileSync(host,[bundle,'--audit',file],{encoding:'utf8'}).trim().split(/\r?\n/)
  data=readFileSync(file)
} finally { rmSync(file,{force:true}) }
const audio=new Float32Array(data.buffer,data.byteOffset,data.length/4)
const keys=[40,47,52,56,59,64]
let cursor=0,run=0
console.log('bank,sound,mode,relative_error_db,peak_delta,level_delta_db')
for(const {bank,patch} of factory) for(const economy of [false,true]) {
  assert.equal(names[run++],bank+' / '+patch.name)
  const synth=new Instrument(48000,{...patch,economy,volume:75})
  let error=0,ref=0,native=0,peak=0
  for(const pitch of keys) synth.message({type:'on',stamp:0,notes:[{pitch,id:pitch,velocity:100/127,channel:1}]})
  const left=new Float32Array(128),right=new Float32Array(128)
  for(let b=0;b<375;b++){
    if(b===282) for(const id of keys) synth.message({type:'off',id})
    synth.render(left,right)
    for(const track of [left,right]) for(const x of track){
      const y=audio[cursor++]
      assert.ok(Number.isFinite(y)&&Math.abs(y)<.95)
      peak=Math.max(peak,Math.abs(x-y))
      ref+=x*x
      native+=y*y
      error+=(x-y)**2
    }
  }
  assert.ok(ref>0 && native>0,patch.name)
  const relative=10*Math.log10(error/ref)
  console.log([bank,patch.name,economy?'Economy':'Full',relative.toFixed(2),peak.toPrecision(4),(10*Math.log10(native/ref)).toFixed(3)].join(','))
  assert.ok(relative < -50,patch.name+' error '+relative)
  if(['Wire Bloom','Porcelain','Rubber Core'].includes(patch.name))
    assert.ok(relative < -70,patch.name+' regression '+relative)
}
assert.equal(cursor,audio.length)
