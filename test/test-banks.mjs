import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'

const code=['engine','perform'].map(n=>readFileSync(new URL('../src/'+n+'.js',import.meta.url),'utf8')).join('\n')
const {presetStore,openingPhrase,loopSounds,scores,sequence,tour,tourTime,tourSequence,Instrument,ranges}=Function(code+
  ';return {presetStore,openingPhrase,loopSounds,scores,sequence,tour,tourTime,tourSequence,...sixStringModel()}')()
const store=presetStore(),factory=store.factory
const patch=name=>factory.find(x=>x.patch.name===name).patch
const rate=44100

function checkAudio(s,frames,name){
  const left=new Float32Array(frames),right=new Float32Array(frames)
  s.render(left,right)
  for(const track of [left,right]){
    const peak=track.reduce((a,x)=>Math.max(a,Math.abs(x)),0)
    assert.ok(peak>.005&&peak<.95,name+' peak '+peak)
  }
  assert.equal(s.dropped,0,name)
}

test('Switchback builds twice, breathes in the middle and slows into the last chord',()=>{
  const at=bar=>tourTime.seconds((bar-1)*8)
  const length=bar=>at(bar+1)-at(bar)
  assert.ok(length(1)>length(9)&&length(9)>length(23))
  assert.ok(length(32)>length(29)&&length(37)>length(41)&&length(41)>length(44))
  assert.ok(length(56)<length(61)&&length(63)<length(64))
  assert.equal(Math.round(tourTime.duration),150)
  for(let bar=1;bar<=64;bar++){
    assert.equal(tourTime.position(at(bar)).bar,bar)
    assert.equal(tourTime.position(at(bar+1)-.001).bar,bar)
  }
  for(const sr of [44100,48000,96000]){
    const song=tourSequence(sr)
    const releases=new Map(song.events.filter(e=>e.type==='off').map(e=>[e.id,e.at]))
    for(const e of song.events)if(e.type==='on'){
      for(const n of e.notes)assert.ok(e.at<releases.get(n.id)&&releases.get(n.id)<song.frames)
    }
  }
})

test('only the tour bookends narrow Across the Neck, including the first transient',()=>{
  const wide=patch('Across the Neck'),song=tourSequence(rate)
  const cues=song.events.filter(e=>e.type==='patch')
  assert.equal(wide.width,100)
  for(const [i,cue] of cues.entries()){
    const original=patch(cue.value.name)
    assert.deepEqual(cue.value,i===0||i===15?{...wide,width:42}:original)
  }
  const s=new Instrument(rate,wide)
  s.message({type:'start',song})
  s.render(new Float32Array(1))
  assert.equal(s.snapshot().pans[0],-.42)
  assert.equal(wide.width,100)
})

test('Switchback cues every section on the beat and finishes without stealing notes',()=>{
  for(const [sr,economy] of [[44100,false],[48000,true]]){
    const song=tourSequence(sr),cues=song.events.filter(e=>e.type==='patch')
    assert.equal(song.frames,Math.round(tourTime.duration*sr))
    assert.equal(cues.length,16)
    assert.equal(new Set(cues.map(e=>e.value.name)).size,14)
    const s=new Instrument(sr,{...patch('Moving Touch'),volume:62,economy})
    const strike=s.strike.bind(s)
    let heard=0
    s.strike=(n,f,pick)=>{
      assert.equal(s.strings[f.i].id,null)
      heard++
      strike(n,f,pick)
      // Check the actual grip, including sustains from earlier attacks.
      const frets=s.strings.filter(a=>a.id!==null&&a.fret>0).map(a=>a.fret)
      const {bar}=tourTime.position((s.frame+.5)/sr)
      assert.ok(frets.length<=4,'too many stopped notes at bar '+bar)
      assert.ok(Math.max(...frets)-Math.min(...frets)<=3,'stretch at bar '+bar)
    }
    s.message({type:'space',room:'Studio',amount:65})
    s.message({type:'start',song,run:4})
    for(const [i,cue] of cues.entries()){
      assert.equal(cue.at,s.frame)
      assert.equal(cue.at,Math.round(tourTime.seconds(i*32)*sr))
      assert.equal(song.events.find(e=>e.at===cue.at),cue)
      assert.ok(song.events.some(e=>e.at===cue.at&&e.type==='on'))
      checkAudio(s,(cues[i+1]?.at??song.frames)-cue.at,cue.value.name)
      assert.equal(s.snapshot().tourPart,i)
      assert.equal(s.space.room,cue.space.room)
      assert.equal(s.space.mix,cue.space.amount*.01)
      assert.equal(s.target.name,tour.sections[i][1])
      assert.equal(s.base.volume,62)
      assert.equal(s.target.economy,economy)
    }
    assert.equal(heard,song.events.reduce((sum,e)=>sum+(e.notes?.length||0),0))
    s.render(new Float32Array(128))
    assert.ok(s.snapshot().finishedTour)
    assert.equal(s.song,null)
    assert.equal(s.tourGain,1)
    assert.equal(s.space.next,'Studio')
    assert.equal(s.space.amount,.65)
    assert.ok(s.strings.every(a=>a.id===null))
    for(const [i,cue] of cues.entries()){
      s.message({type:'start',song:tourSequence(sr,i),run:i+5})
      s.render(new Float32Array(128))
      assert.equal(s.frame,cue.at+128)
      assert.equal(s.space.next,cue.space.room)
      assert.equal(s.space.amount,cue.space.amount*.01)
      assert.equal(tourTime.position(s.snapshot().elapsed).bar,i*4+1)
      assert.equal(s.snapshot().run,i+5)
      assert.equal(s.target.name,cue.value.name)
      s.message({type:'stop'})
      assert.equal(s.snapshot().finishedTour,false)
    }
  }
})

test('Fingerstyle is the same four bars in the loop and tour, with three independent voices',()=>{
  const loop=sequence(scores.findIndex(([name])=>name==='Fingerstyle'),rate)
  const song=tourSequence(rate,1)
  const attacks=(part,start,end,step)=>part.events.filter(e=>e.type==='on'&&e.at>=start&&e.at<end)
    .map(e=>[Math.round(step(e.at)),e.notes[0].pin,e.notes[0].pitch,e.notes[0].velocity])
  assert.equal(loop.bpm,104)
  const played=attacks(loop,0,loop.frames,t=>t*loop.bpm/(rate*15))
  assert.deepEqual(played,attacks(song,song.start,Math.round(tourTime.seconds(64)*rate),
    t=>Math.round(2*tourTime.position(t/rate).eighth)-64))
  const thumb=played.filter(([,i])=>i<3)
  assert.deepEqual(thumb.map(([at])=>at),Array.from({length:16},(_,i)=>4*i))
  assert.deepEqual(thumb.map(([,i])=>i),[0,2,1,2,1,2,0,2,0,2,1,2,1,2,1,2])
  const inner=played.filter(([,i])=>i===3),top=played.filter(([,i])=>i>3)
  assert.ok(inner.some(([at])=>at%2===1))
  assert.ok(top.some(([at])=>at%2===1))
  assert.ok(Math.max(...inner.map(n=>n[3]))<Math.min(...top.map(n=>n[3])))
  const s=new Instrument(rate,patch('Nylon Parlor'))
  s.message({type:'start',song:loop})
  s.render(new Float32Array(128))
  assert.deepEqual(s.strings.filter(a=>a.id!==null).map(a=>a.pitch),[40,59])
  assert.ok(s.pending.every(p=>!p))
})

test('Dry Pulse replaces the old rhythm sound in the tour, suggestions and saved tabs',()=>{
  const dry=patch('Dry Pulse')
  assert.equal(tour.sections[4][1],dry.name)
  assert.ok(loopSounds['Seven against four'].includes(dry.name))
  const old={...patch('Wire Bloom'),name:'Palm Heel',path:'Off',feed:0,damper:'Hold',
    amount:44,point:9,delay:32,position:22,force:90,balance:-24,ring:59,width:22}
  assert.deepEqual(store.restoreRhythm(old),dry)
  assert.deepEqual(store.restoreRhythm({...old,width:70}),{...dry,width:70})
  assert.equal(store.restoreRhythm(dry),dry)
})

test('Switchback bars 17–20 keep the pulse audible without sharp attacks',()=>{
  const sr=48000,song=tourSequence(sr,3),cues=song.events.filter(e=>e.type==='patch')
  const s=new Instrument(sr,cues[3].value)
  s.message({type:'start',song})
  // Include the incoming patch transition from Clipped Funk.
  const l=new Float32Array(cues[5].at-song.start),r=new Float32Array(l.length)
  s.render(l,r)
  const start=cues[4].at-song.start
  for(const track of [l,r]){
    let energy=0,step=0
    for(let i=start;i<track.length;i++){
      energy+=track[i]**2
      step=Math.max(step,Math.abs(track[i]-track[i-1]))
    }
    const rms=Math.sqrt(energy/(track.length-start))
    assert.ok(rms>.045&&rms<.085)
    assert.ok(step/rms<.8)
  }
})

test('Octave shifts the modeled frequencies while leaving all six fingerings and note IDs intact',()=>{
  const p=patch('Bare Wire')
  const s=new Instrument(rate,p)
  const notes=[40,47,52,55,59,66].map((pitch,id)=>({pitch,id,velocity:.8}))
  s.message({type:'on',notes})
  checkAudio(s,2048,'written')
  const before=s.snapshot(),bases=s.strings.map(a=>a.base)
  for(const octave of [-1,-2,0]){
    s.message({type:'patch',value:{octave}})
    checkAudio(s,2048,'shifted')
    const now=s.snapshot()
    assert.deepEqual(now.writtenOpen,before.open)
    for(const [i,a] of now.strings.entries()){
      assert.equal(now.open[i],before.open[i]+12*octave)
      assert.equal(a.pitch,before.strings[i].pitch+12*octave)
      assert.equal(a.fret,before.strings[i].fret)
      assert.equal(a.serial,before.strings[i].serial)
      assert.ok(Math.abs(s.strings[i].base-bases[i]*2**octave)<1e-9)
    }
  }
  for(const n of notes)s.message({type:'off',id:n.id})
  assert.ok(s.strings.every(a=>a.id===null))
})
test('Bass patches and Low road sound an octave down, then the next section returns to written pitch',()=>{
  assert.deepEqual(factory.filter(x=>x.patch.octave!==0).map(x=>x.patch.name),['Flatwound','Pick Bass'])
  for(const name of ['Flatwound','Pick Bass']){
    const p=patch(name)
    assert.equal(p.octave,-1)
    const s=new Instrument(rate,p)
    s.message({type:'start',song:sequence(scores.findIndex(([n])=>n==='Bass steps'),rate)})
    checkAudio(s,2048,name)
    assert.equal(s.snapshot().strings[0].pitch,24)
    assert.equal(s.mapper.open[0],36)
  }
  const s=new Instrument(rate,patch('Across the Neck'))
  for(const [part,pitch] of [[2,28],[3,40]]){
    s.message({type:'start',song:tourSequence(rate,part)})
    checkAudio(s,2048,'tour')
    assert.equal(s.snapshot().strings[0].pitch,pitch)
    assert.equal(s.snapshot().strings[0].fret,0)
  }
  const sound={...patch('Pick Bass'),name:'Test',octave:-2}
  assert.deepEqual(store.decode(store.encode([sound])),[sound])
  delete sound.octave
  assert.equal(store.normalize(sound).octave,0)
  for(const octave of [-3,-.5,1,'-1'])assert.throws(()=>store.normalize({...sound,octave}))
})
test('pitch settings survive bank round trips and older sounds get working wheels',()=>{
  const sound={...patch('Pick Bass'),name:'Dive',bendSpread:72,whammy:false,bendUp:1,bendDown:17,vibDepth:90,vibRate:3.2}
  const copy=store.decode(store.encode([sound]))[0]
  assert.deepEqual(copy,sound)
  for(const k of ['bendSpread','whammy','bendUp','bendDown','vibDepth','vibRate']){
    assert.throws(()=>store.normalize({...copy,[k]:999}))
    delete copy[k]
  }
  assert.deepEqual(store.normalize(copy),{...patch('Pick Bass'),name:'Dive'})
})
test('Each factory preset is complete, unique, playable and bounded',()=>{
  const names=new Set(),variants=new Set()
  for(const {bank,patch:p,about} of factory){
    assert.ok(bank&&about)
    names.add(p.name.toLowerCase())
    const settings=store.normalize(p)
    delete settings.name
    variants.add(JSON.stringify(settings))
    for(const economy of [false,true]){
      const s=new Instrument(rate,{...p,economy})
      s.message({type:'on',notes:[{id:1,pitch:52,velocity:.9}]})
      checkAudio(s,rate,p.name)
    }
  }
  assert.equal(names.size,factory.length)
  assert.equal(variants.size,factory.length)
  assert.deepEqual(Object.keys(patch('Everything Moves').mods).sort(),Object.keys(ranges).sort())
})
test('The opening chord sweeps down, Nylon Parlor brushes successive chords in both directions',()=>{
  assert.equal(openingPhrase,'Open voicings')
  const [first,second]=loopSounds[openingPhrase]
  assert.equal(first,'Across the Neck')
  assert.equal(second,'Concert Harp')
  const song=sequence(scores.findIndex(([name])=>name===openingPhrase),rate)
  for(const [name,gap,next] of [[first,38,'Down'],['Nylon Parlor',20,'Up']]){
    const s=new Instrument(rate,patch(name))
    s.message({type:'start',song})
    checkAudio(s,rate,name)
    const strings=s.snapshot().strings
    for(const [i,a] of strings.entries()){
      assert.equal(a.direction,'Down')
      assert.equal(Math.round(rate*(1-a.age)),Math.round(i*gap*rate/1000))
    }
    checkAudio(s,rate*3,name)
    assert.equal(s.snapshot().lastStroke,next)
  }
})
test('String Choir varies depth while spacing stays with each string',()=>{
  const p=patch('String Choir')
  for(const economy of [false,true]){
    const s=new Instrument(rate,{...p,economy})
    s.message({type:'on',notes:[40,47,52,55,59,66].map((pitch,id)=>({pitch,id,velocity:.99}))})
    checkAudio(s,rate,p.name)
    const crest=s.snapshot()
    checkAudio(s,rate*2,p.name)
    const trough=s.snapshot()
    assert.ok(crest.modulation.sideModes>170&&trough.modulation.sideModes<125)
    const spacing=v=>v.strings.map(a=>Math.round(a.spacing))
    assert.deepEqual(spacing(crest),[22,58,29,51,36,44])
    assert.deepEqual(spacing(trough),spacing(crest))
    for(const a of trough.strings)assert.ok(a.fastestBeat>0&&a.fastestBeat<8)
  }
})
test('Side modes compares only beat curves, then explores spacing and sweep speeds',()=>{
  const names=loopSounds['Side modes']
  const trio=names.map(patch)
  const bank=factory.filter(s=>s.bank==='Side modes').map(s=>s.patch)
  assert.deepEqual(bank.slice(0,3),trio)
  assert.deepEqual(trio.map(p=>p.upperBeats),['Original','Smooth','Slow'])
  for(const p of trio)assert.deepEqual({...p,name:'',upperBeats:''},{...trio[0],name:'',upperBeats:''})
  assert.equal(trio[0].spacing,100)
  assert.ok(bank.some(p=>p.spacing<25)&&bank.some(p=>p.spacing>150))
  const sweeps=bank.filter(p=>p.mods.spacing?.enabled).map(p=>p.mods.spacing.speed)
  assert.ok(Math.min(...sweeps)<.25&&Math.max(...sweeps)>1)
  assert.equal(patch('Side Pairs').upperBeats,'Slow')
  assert.equal(patch('Broken Chimes').upperBeats,'Smooth')
  const song=sequence(scores.findIndex(([title])=>title==='Side modes'),rate)
  for(const p of bank){
    assert.equal(p.sideModes,200)
    for(const economy of [false,true]){
      const s=new Instrument(rate,{...p,economy})
      s.message({type:'start',song})
      checkAudio(s,rate,p.name)
      const first=s.snapshot().strings.filter(Boolean)
      assert.equal(first.length,1)
      assert.equal(first[0].pitch,64)
      checkAudio(s,song.frames-rate+128,p.name)
      assert.equal(s.frame,128)
    }
  }
})
test('Every loop offers three playable sounds, with contrasting banks outside the matched demo',()=>{
  for(const [i,[title]] of scores.entries()){
    const names=loopSounds[title]
    assert.equal(names.length,3)
    const banks=names.map(name=>factory.find(s=>s.patch.name===name).bank)
    if(title==='Side modes')assert.ok(banks.every(bank=>bank===title))
    else assert.equal(new Set(banks).size,3)
    for(const name of names){
      const song=sequence(i,rate),s=new Instrument(rate,patch(name))
      s.message({type:'start',song})
      checkAudio(s,song.frames+128,title+' / '+name)
      assert.equal(s.frame,128)
    }
  }
})
test('Personal banks round trip without transport or output and merge without overwrites',()=>{
  const source={...patch('Everything Moves'),name:'My sounds 1',volume:22,phrase:5,touching:true,lastGather:30,economy:true}
  const sound=store.normalize(source)
  assert.equal(sound.volume,undefined)
  assert.equal(sound.economy,undefined)
  assert.equal(sound.phrase,undefined)
  assert.equal(sound.touching,undefined)
  assert.deepEqual(sound.mods,source.mods)
  assert.deepEqual(store.decode(store.encode([sound])),[sound])
  assert.deepEqual(store.merge([sound],[sound]),[sound])
  const other={...sound,ring:10}
  assert.deepEqual(store.merge([sound],[other]),[sound,{...other,name:'My sounds 1 (2)'}])
  const db=new Map(),storage={getItem:k=>db.get(k)??null,setItem:(k,v)=>db.set(k,v)}
  store.write(storage,[],[sound])
  assert.throws(()=>store.write(storage,[],[other]))
  assert.deepEqual(store.read(storage),[sound])
  store.write(storage,[sound],[other])
  store.write(storage,[other],[])
  assert.deepEqual(store.read(storage),[])
})
test('Upper beats travels with a sound and older banks keep Original',()=>{
  const p={...patch('Bare Wire'),name:'Legacy'}
  delete p.upperBeats
  const load=p=>store.decode(JSON.stringify({format:'six-string-theory.user-bank.v1',patches:[p]}))[0]
  assert.equal(load(p).upperBeats,'Original')
  for(const upperBeats of ['Smooth','Slow']){
    const next={...p,upperBeats}
    assert.deepEqual(store.decode(store.encode([next])),[next])
  }
  assert.throws(()=>load({...p,upperBeats:'unknown'}))
})
test('String spread recalls its pattern and previous LFO rate and rejects invalid destinations',()=>{
  const source={...patch('Six Currents'),name:'My six'}
  const m=source.mods.spacing
  assert.equal(m.mode,'Mix')
  for(const mode of ['Straight','Invert','Mix']){
    const next={...source,mods:{spacing:{...m,mode}}}
    assert.deepEqual(store.decode(store.encode([next])),[next])
  }
  for(const mods of [{volume:m},{spacing:{...m,mode:'unknown'}},{spacing:{...m,mode:'constructor'}}])
    assert.throws(()=>store.normalize({...source,mods}))
})
test('Invalid files, duplicate names and unsafe settings are refused',()=>{
  const p={...patch('Bare Wire'),name:'Saved'}
  for(const invalid of [{name:' '},{name:'wire bloom'},{force:500},{source:'Unknown'},
      {mods:{pressure:{enabled:true,amount:100,speed:100}}},{mods:{bogus:{}}}]){
    assert.throws(()=>store.decode(store.encode([{...p,...invalid}])))
  }
  assert.throws(()=>store.decode(store.encode([p,p])))
  assert.throws(()=>store.decode('{}'))
})
