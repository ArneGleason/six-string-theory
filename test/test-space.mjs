import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'

const code=['engine','perform'].map(n=>readFileSync(new URL('../src/'+n+'.js',import.meta.url),'utf8')).join('\n')
const {Instrument,presets,tourSequence,sequence}=Function(code+';return {...sixStringModel(),presets,tourSequence,sequence}')()
const rooms=['Booth','Studio','Small Hall','Large Hall']
const rms=a=>Math.sqrt(a.reduce((sum,v)=>sum+v*v,0)/a.length)
const space=(s,room,amount)=>s.message({type:'space',room,amount})
const pluck=s=>s.message({type:'on',notes:[{pitch:52,id:1,velocity:.85}]})
function audio(s,n){
  const l=new Float32Array(n),r=new Float32Array(n)
  s.render(l,r)
  return [l,r]
}

test('Dry and zero amount bypass the room exactly',()=>{
  const play=(room,amount)=>{
    const s=new Instrument(48000,presets[0])
    if(room)space(s,room,amount)
    pluck(s)
    return audio(s,24000)
  }
  const dry=play()
  assert.deepEqual(play('Dry',100),dry)
  for(const room of rooms)assert.deepEqual(play(room,0),dry)
})

test('room size increases first reflection time and late energy at three sample rates',()=>{
  for(const rate of [44100,48000,96000]){
    let delay=0,late=0
    for(const name of rooms){
      const s=new Instrument(rate,presets[0])
      space(s,name,100)
      const l=new Float32Array(rate/2),r=new Float32Array(l.length)
      l[0]=1
      s.space.process(l,r,0,1,true)
      s.space.process(l,r,1,l.length-1,false)
      const first=l.findIndex(v=>v!==0)
      assert.ok(first>delay&&first<rate*.015)
      delay=first
      assert.ok(rms(r)>0&&r.some((v,i)=>v!==l[i]))
      const energy=rms(l.subarray(rate*.25))
      assert.ok(energy>late)
      late=energy
    }
  }
})

test('space outlasts released strings, follows master output and clears on Mute all',()=>{
  const s=new Instrument(48000,presets[0])
  space(s,'Large Hall',65)
  pluck(s)
  audio(s,12000)
  s.message({type:'off',id:1})
  audio(s,24000)
  assert.ok(s.strings.every(a=>!a.live))
  assert.ok(audio(s,4096).every(a=>rms(a)>.0001))
  s.message({type:'patch',value:{volume:0}})
  audio(s,12000)
  assert.ok(audio(s,4096).every(a=>rms(a)===0))
  s.message({type:'patch',value:{volume:100}})
  assert.ok(audio(s,4096).every(a=>rms(a)>.00001))
  s.message({type:'stop',mute:true})
  audio(s,2048)
  assert.equal(s.space.tail,0)
  assert.ok(audio(s,4096).every(a=>rms(a)===0))
  assert.equal(s.space.room,'Large Hall')
})

test('ordinary loops keep the chosen room and bypass restores identical string audio',()=>{
  const wet=new Instrument(44100,presets[0]),dry=new Instrument(44100,presets[0])
  space(wet,'Studio',30)
  for(const s of [dry,wet]){
    s.message({type:'start',song:sequence(0,s.rate)})
    audio(s,22050)
  }
  assert.equal(wet.space.room,'Studio')
  assert.equal(wet.space.amount,.3)
  for(const room of [...rooms,'Dry']){
    space(wet,room,100)
    const [l,r]=audio(wet,4103)
    audio(dry,4103)
    for(const a of [l,r])assert.ok(a.every(v=>Math.abs(v)<.95))
    assert.equal(wet.space.room,room)
  }
  assert.deepEqual(audio(wet,4096),audio(dry,4096))
})

test('Switchback opens dry, stays close and saves the largest room for the last refrain',()=>{
  const song=tourSequence(48000)
  const cues=song.events.filter(e=>e.type==='patch')
  assert.equal(song.spaceLimit,40)
  assert.deepEqual(cues[0].space,{room:'Dry',amount:0})
  assert.ok(cues.every(({space:s})=>s.amount>=0&&s.amount<=40))
  assert.ok(cues.filter(e=>['Booth','Studio'].includes(e.space.room)).length>=12)
  assert.deepEqual(cues.filter(e=>e.space.room==='Large Hall').map(e=>e.part),[14])
  assert.equal(cues[14].value.name,'String Choir')
  assert.equal(cues[14].space.amount,38)
  assert.equal(cues[15].space.room,'Booth')
})

test('tour seeks and live edits respect the cap and preserve the original room on stop',()=>{
  const s=new Instrument(48000,presets[0])
  const seek=part=>{
    s.message({type:'start',song:tourSequence(s.rate,part)})
    audio(s,4096)
  }
  space(s,'Small Hall',75)
  seek(0)
  assert.equal(s.space.room,'Dry')
  assert.equal(s.space.mix,0)
  seek(14)
  assert.equal(s.space.mix,.38)
  space(s,'Studio',92)
  audio(s,4096)
  assert.equal(s.space.mix,.4)
  seek(1)
  assert.equal(s.space.mix,.22)
  s.message({type:'stop'})
  audio(s,4096)
  assert.equal(s.space.room,'Small Hall')
  assert.equal(s.space.amount,.75)
})
