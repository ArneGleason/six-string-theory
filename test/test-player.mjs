import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {runInNewContext} from 'node:vm'

const read=name=>readFileSync(new URL('../'+name,import.meta.url),'utf8')
const outputEffects=Function(read('src/engine.js')+'\n'+read('src/perform.js')+'\nreturn outputEffects')()

test('Note lamp retriggers, distinguishes input from audition and ignores player-only strokes',()=>{
  const timers=new Map()
  const lamp=()=>({classList:{
    state:new Set(),
    add(k){this.state.add(k)},remove(k){this.state.delete(k)},
    toggle(k,on){if(on)this.add(k);else this.remove(k)}
  }})
  const activity=lamp(),playerStrip=lamp()
  const show=runInNewContext(read('native/panel.js')+'\nshowActivity',{
    $:key=>({activity,playerStrip})[key],
    setTimeout(fn,delay){timers.set(fn,delay);return fn},
    clearTimeout(fn){timers.delete(fn)}
  })
  show({auditionHit:true})
  assert.ok(activity.classList.state.has('audition'))
  const first=activity.lightTimer
  show({inputHit:true,auditionHit:true})
  assert.ok(!timers.has(first))
  assert.ok(!activity.classList.state.has('audition'))
  assert.ok(activity.classList.state.has('lit'))
  activity.lightTimer()
  show({playerHit:true})
  assert.ok(!activity.classList.state.has('lit'))
  assert.ok(playerStrip.classList.state.has('lit'))
  playerStrip.lightTimer()
  show({})
  assert.ok(!playerStrip.classList.state.has('lit'))
})

test('Dial drags ignore sideways motion, change precision in place and always release once',()=>{
  let capture,blur,begins=0,ends=0,value=50,prevented=0
  const window={
    addEventListener(type,fn){if(type==='blur')blur=fn},
    removeEventListener(type,fn){if(type==='blur'&&blur===fn)blur=null}
  }
  const dial={
    classList:{add(){},remove(){}},focus(){},
    setPointerCapture(id){capture=id},hasPointerCapture(id){return capture===id},
    releasePointerCapture(){capture=null}
  }
  const bind=runInNewContext(read('src/dial.js')+'\nbindDialDrag',{window})
  bind(dial,0,100,()=>value,v=>value=v,()=>begins++,()=>ends++)
  const start={button:0,pointerId:1,clientY:144,preventDefault(){prevented++}}
  dial.onpointerdown({...start,button:2})
  assert.equal(begins,0)
  dial.onpointerdown(start)
  assert.equal(prevented,1)
  assert.equal(dial.ondragstart(),false)
  dial.onpointermove({...start,clientX:200})
  dial.onpointermove({...start,pointerId:2,clientY:0})
  assert.equal(value,50)
  dial.onpointermove({...start,clientY:108})
  assert.equal(value,75)
  dial.onpointermove({...start,clientY:76,shiftKey:true})
  assert.equal(value,80)
  dial.onpointercancel({pointerId:2})
  assert.equal(capture,1)
  dial.onpointercancel(start)
  dial.onlostpointercapture(start)
  dial.onpointermove({...start,clientY:0})
  assert.equal(value,80)
  assert.equal(ends,1)
  dial.onpointerdown(start)
  blur({})
  dial.onpointerup(start)
  assert.equal(capture,null)
  assert.equal(blur,null)
  assert.equal(begins,2)
  assert.equal(ends,2)
})

test('Player editor follows automation without writing back or saving a new sound',()=>{
  const names=read('native/Player.h').match(/playerNames\[\] = \{([^}]+)\}/)[1].match(/"[^"]+"/g).map(JSON.parse)
  const modes=read('native/Player.h').split('Style styles[][3]=')[1].split('};')[0].trim().split('\n').slice(1).map(row=>row.match(/"[^"]+"/g).map(JSON.parse))
  assert.equal(modes.length,names.length)
  const events={},writes=[]
  const backend={addEventListener:(key,fn)=>events[key]=fn,emitEvent:(key,m)=>writes.push(m)}
  const elements={
    player:{
      replaceChildren(...options){this.options=options},
      get value(){return this.options[this.selectedIndex].text}
    },
    playerMode:{
      replaceChildren(...options){this.options=options},
      get value(){return this.options[this.selectedIndex].text}
    },modeName:{},modeLabel:{},
    volume:{value:75},playerPrev:{},playerNext:{},playerName:{},
    tourClick:{setAttribute(k,v){this[k]=v}},touchControls:{content:{}},groove:{},
    fretGrind:{children:[0,1,2].map(()=>({setAttribute(key,value){this[key]=value}}))},
    contactSounds:{children:[0,1,2].map(()=>({setAttribute(key,value){this[key]=value}}))},
    pickup:{replaceChildren(...options){this.options=options}},
    ampValue:{},amp:{style:{setProperty(k,v){this[k]=v}},setPointerCapture(id){this.pointer=id},
      setAttribute(k,v){this[k]=v},focus(){}},
    toneValue:{},tone:{style:{setProperty(k,v){this[k]=v}},setPointerCapture(id){this.pointer=id},
      setAttribute(k,v){this[k]=v},focus(){}},
    palmMuteValue:{},palmMute:{defaultValue:0,setPointerCapture(id){this.pointer=id}},
    playerStrip:{},instrument:{style:{setProperty(){}}},
    portraits:{children:names.map(()=>({style:{}}))}
  }
  const bridge=read('src/dial.js')+'\n'+read('native/bridge.js')
  const page=read('native/player.html')+read('native/output.html')+read('native/page.mjs')
  for(const id of Object.keys(elements))if(id!=='volume')assert.ok(page.includes('id="'+id+'"'))
  for(const [id,,,menu] of outputEffects){
    const slider={id:id.replace('Preset','Amount'),setAttribute(k,v){this[k]=v},nextElementSibling:{}}
    if(menu){
      elements[id]={...elements.pickup,nextElementSibling:slider}
      elements[slider.id]=slider
    }
  }
  elements.libraryScope={}
  const context={
    loopBanks:{},loopBar(){},outputEffects,window:{__JUCE__:{backend},addEventListener(){},removeEventListener(){}},
    document:{getElementById:()=>({addEventListener(){}}),querySelector:()=>({after(){}})},
    $:id=>elements[id],Option:class{constructor(text){this.text=text}},
    showSound(){},showSpace(space){elements.space=space},economy:false,mpe:false,showPreview:false,slots:[{}],active:0,tourPatch:null,current:()=>context.slots[0]
  }
  runInNewContext(bridge+'\ninitialized=true;saveEditor=()=>{}',context)
  runInNewContext('setupPlayers('+JSON.stringify(names)+','+JSON.stringify(modes)+')',context)
  const pickups=[...read('native/Pickup.h').matchAll(/\{"([^"]+)"/g)].map(m=>m[1])
  assert.equal(pickups.length,7)
  runInNewContext('setupTouchControls('+JSON.stringify(pickups)+')',context)
  events.host([0,false,75,false,0,35,2,0])
  assert.equal(elements.playerMode.disabled,true)
  assert.equal(elements.palmMuteValue.textContent,'35%')
  assert.equal(elements.playerName.textContent,'As written')
  elements.playerPrev.onclick()
  elements.playerNext.onclick()
  elements.player.selectedIndex=2
  elements.player.onchange()
  assert.deepEqual(writes.map(x=>[x.type,x.index]),[['player',7],['player',0],['player',2]])
  for(const [index,name] of names.entries()){
    events.host([0,false,75,false,index,66,1,2])
    assert.equal(elements.modeName.textContent,modes[index][index?2:0])
    assert.equal(elements.playerName.textContent,name)
    assert.deepEqual(elements.portraits.children.map(x=>x.style.display),names.map((_,i)=>i===index?'':'none'))
  }
  assert.equal(writes.length,3)
  events.host([0,false,75,false,6,66,1,2])
  elements.playerMode.selectedIndex=1
  elements.playerMode.onchange()
  assert.equal(elements.modeName.textContent,'Fusion')
  elements.playerPrev.onclick()
  assert.equal(elements.modeName.textContent,'Scratch')
  assert.deepEqual(writes.slice(3).map(x=>[x.type,x.index]),[['playerMode',1],['player',5]])
  const slider=elements.palmMute
  assert.equal(slider.value,66)
  slider.onpointerdown({button:0,pointerId:2})
  assert.equal(slider.pointer,2)
  slider.value='84.5'
  slider.oninput()
  events.host([0,false,75,false,0,20,0,0])
  assert.equal(slider.value,84.5)
  slider.onlostpointercapture()
  slider.onblur()
  events.host([0,false,75,false,0,20,0,0])
  assert.equal(slider.value,20)
  slider.ondblclick()
  const choices=elements.contactSounds.children
  const selected=()=>choices.map(b=>b['aria-pressed'])
  assert.deepEqual(selected(),[true,false,false])
  choices[1].onclick()
  assert.deepEqual(selected(),[false,true,false])
  choices[2].onclick()
  assert.deepEqual(selected(),[false,false,true])
  choices[0].onclick()
  assert.deepEqual(selected(),[true,false,false])
  assert.deepEqual(writes.slice(5).map(x=>[x.type,x.value??x.index]),[
    ['palmBegin',undefined],['palmValue',84.5],['palmEnd',undefined],['palmValue',0],
    ['contactSounds',1],['contactSounds',2],['contactSounds',0]
  ])
  assert.equal(elements.groove.selectedIndex,2)
  elements.groove.selectedIndex=1
  elements.groove.onchange()
  assert.equal(writes.at(-1).type,'groove')
  assert.equal(writes.at(-1).index,1)
  const grind=elements.fretGrind.children
  const grindSelection=()=>grind.map(b=>b['aria-pressed'])
  assert.deepEqual(grindSelection(),[false,false,true])
  grind[1].onclick()
  assert.deepEqual(grindSelection(),[false,true,false])
  assert.equal(writes.at(-1).type,'fretGrind')
  assert.equal(writes.at(-1).index,1)
  events.host([0,false,75,false,0,20,0,0,5,0,0,0,0,0,70,0,32,0,2,0])
  assert.equal(elements.groove.selectedIndex,0)
  assert.deepEqual(grindSelection(),[false,false,true])
  assert.deepEqual(selected(),[true,false,false])
  assert.equal(context.slots[0].fretGrind,undefined)
  context.tourPatch={}
  context.run=42
  elements.tourClick.onclick()
  assert.equal(elements.tourClick['aria-pressed'],false)
  assert.deepEqual([writes.at(-1).type,writes.at(-1).run,writes.at(-1).click,writes.at(-1).groove],
                   ['tourSettings',42,false,1])
  elements.groove.selectedIndex=2
  elements.groove.onchange()
  assert.equal(writes.at(-1).type,'tourSettings')
  assert.equal(writes.at(-1).groove,2)
  context.tourPatch=null
  const toneStart=writes.length
  const tone=elements.tone
  assert.equal(elements.toneValue.textContent,'5.0')
  events.host([0,false,75,false,0,20,0,0,2.5])
  assert.equal(tone.style['--angle'],'-67.5deg')
  Object.assign(tone,{classList:{add(){},remove(){}},hasPointerCapture:()=>false})
  tone.onpointerdown({preventDefault(){},button:0,pointerId:3,clientX:20,clientY:72})
  tone.onpointermove({pointerId:3,clientX:20,clientY:0})
  events.host([0,false,75,false,0,20,0,0,1])
  assert.equal(elements.toneValue.textContent,'7.5')
  tone.onlostpointercapture({pointerId:3})
  tone.onblur({})
  for(const key of ['Home','ArrowRight','End'])tone.onkeydown({key,preventDefault(){}})
  tone.ondblclick()
  assert.equal(tone['aria-valuetext'],'5.0 neutral')
  assert.deepEqual(writes.slice(toneStart).map(x=>[x.type,x.value]),[
    ['toneBegin',undefined],['toneValue',7.5],['toneEnd',undefined],
    ['toneValue',0],['toneValue',.1],['toneValue',10],['toneValue',5]
  ])
  events.host([0,false,75,false,0,20,0,0,3,6])
  assert.equal(elements.pickup.selectedIndex,6)
  elements.pickup.selectedIndex=2
  elements.pickup.onchange()
  assert.equal(writes.at(-1).type,'pickup')
  assert.equal(writes.at(-1).index,2)
  assert.equal(context.slots[0].pickup,2)
  assert.equal(elements.ampValue.textContent,'Off')
  events.host([0,false,75,false,0,20,0,0,3,6,4.5])
  assert.equal(elements.ampValue.textContent,'4.5')
  events.host([0,false,75,false,0,12,1,0,3,6,4.5,3,22])
  assert.equal(context.slots[0].palmMute,12)
  assert.equal(context.slots[0].contactSounds,1)
  assert.equal(elements.space.room,'Small Hall')
  assert.equal(elements.space.amount,22)
  elements.amp.onkeydown({key:'End',preventDefault(){}})
  elements.amp.ondblclick()
  assert.deepEqual(writes.slice(-2).map(x=>[x.type,x.value]),[['ampValue',10],['ampValue',0]])
  const recall=runInNewContext('recallVoice',context)
  const saved={palmMute:32,contactSounds:1,tone:6.5,pickup:4,amp:7.2,space:{room:'Booth',amount:9}}
  recall(saved)
  assert.equal(slider.value,32)
  assert.equal(elements.ampValue.textContent,'7.2')
  assert.deepEqual(selected(),[false,true,false])
  assert.equal(elements.space.room,'Booth')
  const old={}
  recall(old)
  assert.equal(slider.value,0)
  assert.equal(elements.ampValue.textContent,'Off')
  assert.equal(elements.space.room,'Dry')
  assert.deepEqual(selected(),[false,false,true])
  assert.equal(elements.phaseAmount.disabled,true)
  assert.equal(elements.delayAmount.disabled,true)
  events.host([0,false,75,false,0,12,1,0,3,6,4.5,3,22,4,64,3,28])
  assert.equal(elements.phaseAmount.nextElementSibling.textContent,'64%')
  assert.equal(elements.delayPreset.selectedIndex,3)
  assert.equal(elements.delayAmount.disabled,false)
  elements.phaseAmount.ondblclick()
  assert.equal(writes.at(-1).type,'fxValue')
  assert.equal(writes.at(-1).index,1)
  assert.equal(writes.at(-1).value,70)
  elements.delayPreset.selectedIndex=0
  elements.delayPreset.onchange()
  assert.equal(elements.delayAmount.disabled,true)
  assert.equal(writes.at(-1).index,2)
  assert.equal(writes.at(-1).value,0)
  assert.equal(old.tone,5)
  assert.equal(old.pickup,0)
  recall(saved)
  assert.equal(elements.space.amount,9)
  elements.libraryScope.selectedIndex=2
  elements.libraryScope.onchange()
  assert.equal(elements.libraryScope.selectedIndex,2)
  assert.equal(writes.at(-1).type,'presetScope')
  const dry={pickup:1,tone:2,amp:0,delayPreset:6,palmMute:17}
  const strings={...dry}
  recall(strings,true)
  assert.equal(strings.palmMute,17)
  assert.equal(strings.amp,7.2)
  assert.equal(strings.pickup,4)
  assert.equal(strings.tone,6.5)
  assert.equal(strings.space.room,'Booth')
  assert.equal(strings.delayPreset,0)
  elements.libraryScope.selectedIndex=1
  elements.libraryScope.onchange()
  assert.equal(writes.at(-1).index,1)
  const amp={...dry}
  recall(amp,true)
  assert.equal(amp.amp,0)
  assert.equal(amp.tone,2)
  assert.equal(amp.delayPreset,0)
  assert.equal(amp.space.amount,9)
  recall({...dry})
  assert.equal(elements.delayPreset.selectedIndex,6)
  assert.equal(elements.space.room,'Dry')
})

test('Economy picking survives a sound bank round trip',()=>{
  const store=Function(read('src/engine.js')+'\n'+read('src/perform.js')+'\nreturn presetStore()')()
  const patch={...store.factory[0].patch,name:'Sweep test',stroke:'Economy'}
  assert.equal(store.decode(store.encode([patch]))[0].stroke,'Economy')
})

test('Crosscut lines move one voice per bar over the same Dorian collection',()=>{
  const source=['src/engine.js','src/perform.js','native/repertoire.js'].map(read).join('\n')
  const {scores,playerLoops}=Function(source+'\nreturn {scores,playerLoops}')()
  const dorian=new Set([3,5,6,8,10,0,1]) // Eb F Gb Ab Bb C Db
  const heard=new Set()
  for(const [name,offset,strings] of [['Crosscut A',0,3],['Crosscut B',.5,4]]){
    const [,tempo,bars,notes]=scores.find(row=>row[0]===name)
    assert.deepEqual([tempo,bars,notes.length],[120,4,4])
    assert.deepEqual(playerLoops[name],{player:7,mode:0})
    notes.forEach(([at,duration,keys],i)=>{
      assert.equal(at,8*i+offset)
      assert.equal(at+duration,Math.min(at+8,32))
      assert.equal(new Set(keys).size,strings)
      const prev=notes[(i+3)%4][2]
      const moves=keys.map((k,j)=>Math.abs(k-prev[j])).filter(Boolean)
      assert.equal(moves.length,1)
      assert.ok(moves[0]<=2)
      for(const key of keys)heard.add(key%12)
    })
  }
  assert.deepEqual(heard,dorian)
})

test('Loop banks preserve phrase IDs and show the chord at each change',()=>{
  const source=['src/engine.js','src/perform.js','native/repertoire.js'].map(read).join('\n')
  const {scores,loopBanks,playerLoops,loopBar,chordNames}=Function(source+'\nreturn {scores,loopBanks,playerLoops,loopBar,chordNames}')()
  const names=scores.map(([name])=>name)
  assert.deepEqual(names.slice(0,17),['Open voicings','String crossing','Bass steps','Held single',
    'Same pitch','Seven against four','Side modes','Re-pick','Fingerstyle','Tight Chug','Travis Roll',
    'Legato','Fusion','Crosscut A','Split Bend','Glissando','Crosscut B'])
  assert.deepEqual(Object.values(loopBanks).flat().sort(),[...names].sort())
  assert.deepEqual([...loopBanks['Player studies']].sort(),Object.keys(playerLoops).sort())
  assert.equal(Object.keys(loopBanks)[0],'Chords')
  assert.equal(loopBanks.Chords.length,6)
  for(const name of loopBanks.Chords){
    const score=scores[names.indexOf(name)], [,,bars,notes]=score
    assert.equal(playerLoops[name],undefined)
    assert.equal(notes.length,chordNames[name].length)
    assert.equal(notes[0][0],0)
    for(const [i,[at,length,grip,,pins]] of notes.entries()){
      assert.equal(at%4,0)
      assert.ok(grip.length>=3 && grip.length<=6)
      assert.equal(pins,undefined)
      const end=notes[i+1]?.[0]??bars*8
      assert.ok(length<=end-at && length>=end-at-.25)
      assert.equal(loopBar(score,at/(bars*8)),'Bar '+(1+Math.floor(at/8))+' · '+chordNames[name][i])
    }
  }
  assert.equal(loopBar(scores[0],.25),'Bar 2 · Dadd9/F♯')
  assert.equal(loopBar(scores[0],.875),'Bar 4 · B7(♭9)')
  assert.equal(loopBar(scores[0],1),'Bar 4 · B7(♭9)')
  assert.equal(loopBar(scores[2],.5),'Bar 3')
})

test('VST factory voicings, player loops and Full Tour share a playable catalog',()=>{
  const base=read('src/engine.js')+'\n'+read('src/perform.js')
  const old=Function(base+'\nreturn presetStore().factory')()
  const {bank,scores,loopSounds,tour,song,playerLoops}=Function(base+'\n'+read('native/repertoire.js')+
    '\nreturn {bank:presetStore(),scores,loopSounds,tour,song:tourSequence(48000),playerLoops}')()
  const names=bank.factory.map(s=>s.patch.name)
  for(const {patch} of old)assert.ok(names.includes(patch.name))
  assert.equal(new Set(names).size,64)
  assert.deepEqual(names.slice(0,7),['Porch Light','Cut Wire','Iron Heel','After Hours','Angle Iron','Signal Flare','Endless Line'])
  assert.equal(names.length,64)
  assert.equal(bank.factory[0].bank,'Electric')
  assert.equal(bank.factory.at(-1).bank,'Originals')
  assert.equal(loopSounds['Open voicings'][0],'Porch Light')
  assert.deepEqual(bank.factory.filter(s=>s.bank==='Bass').map(s=>s.patch.name),
    ['Flatwound','Pick Bass','Upright','P Bass Drive'])
  assert.deepEqual(bank.factory.filter(s=>s.bank==='Rhythm').map(s=>s.patch.name),
    ['Dry Pulse','Clipped Funk','Woodblock','Octave Engine'])
  for(const {patch} of bank.factory.filter(s=>s.bank==='Bass'))assert.equal(patch.octave,-1)
  assert.equal(scores.length,24)
  for(const {bank:group,patch} of bank.factory){
    const [restored]=bank.decode(bank.encode([{...patch,name:'My variation'}]))
    assert.equal(restored.pickup,patch.pickup)
    assert.equal(restored.tone,patch.tone)
    for(const k of ['amp','palmMute','contactSounds','space','phasePreset','phaseAmount','delayPreset','delayAmount']){
      assert.ok(Object.hasOwn(patch,k),patch.name+' missing '+k)
      assert.deepEqual(restored[k],patch[k])
    }
    if(['Workshop','Side modes'].includes(group)){
      assert.equal(patch.space.room,'Dry')
      assert.equal(patch.phasePreset,0)
      assert.equal(patch.delayPreset,0)
      assert.equal(patch.amp,0)
      assert.equal(patch.palmMute,0)
    }
  }
  for(const [name] of scores){
    assert.equal(loopSounds[name].length,3)
    for(const sound of loopSounds[name])assert.ok(names.includes(sound),sound)
  }
  assert.equal(Object.keys(playerLoops).length,8)
  const sections=song.events.filter(e=>e.type==='patch')
  assert.equal(sections.length,16)
  assert.equal(tour.name,'Full Tour')
  assert.equal(tour.listen.length,sections.length)
  const groups=song.events.filter(e=>e.type==='on')
  for(const {notes} of groups){
    for(const {velocity} of notes)assert.ok(velocity>0&&velocity<=1)
  }
  const bells=groups.slice(-3)
  assert.ok(bells.every(e=>e.notes.length===1))
  assert.deepEqual(bells.map(({notes:[n]})=>[n.pitch,n.pin,n.harmonic]),[[50,2,2],[55,3,2],[59,4,3]])
  assert.equal(groups.flatMap(e=>e.notes).filter(n=>n.harmonic).length,3)
  const split=groups.filter(e=>e.at>=sections[12].at&&e.at<sections[13].at&&e.notes.length===2)
  assert.deepEqual(split.map(e=>e.notes[1].velocity>=.85),[true,false,true,true])
  assert.ok(split.every(e=>e.notes[0].velocity<e.notes[1].velocity))
  assert.equal(new Set(tour.sections.map(row=>row[5])).size,8)
  assert.equal(sections[0].value.pickup,1)
  assert.equal(sections[8].value.amp,9.1)
  const punk=groups.filter(e=>e.at>=sections[13].at&&e.at<sections[14].at)
  assert.equal(punk.length,12)
  const eighth=48000*30/112
  for(const {at,notes} of punk){
    const offset=(at-sections[13].at)/eighth
    assert.ok(Math.abs(offset-Math.round(offset))*eighth<1)
    assert.ok(notes.every(note=>note.velocity===.94))
  }
  assert.equal(sections[11].value.body,'Shared')
  assert.ok(sections[11].value.mods.spacing.enabled)
  assert.equal(sections[11].value.amp,0)
  assert.ok(sections[15].value.tone<sections[0].value.tone)
  sections.forEach(({value},i)=>assert.equal(value.name,tour.sections[i][1]))
  const mine={...bank.factory.find(s=>s.patch.name==='Iron Heel').patch,name:'Mine',amp:0,contactSounds:0,palmMute:43.5,
    space:{room:'Studio',amount:38},player:3,mode:1,economy:true,mpe:true,memberRange:12,volume:42,phrase:7}
  Object.assign(mine,{phasePreset:4,phaseAmount:33,delayPreset:6,delayAmount:28})
  const [copy]=bank.decode(bank.encode([mine]))
  for(const [id] of outputEffects)assert.equal(copy[id],mine[id])
  for(const key of ['player','mode','economy','mpe','memberRange','volume','phrase'])assert.ok(!(key in copy))
  for(const key of ['palmMute','contactSounds','amp','space'])assert.deepEqual(copy[key],mine[key])
  for(const invalid of [{phasePreset:.5},{phasePreset:5},{phaseAmount:101},{delayPreset:7},{delayAmount:-1},{palmMute:101},{palmMute:-1},{contactSounds:.5},{contactSounds:3},
    {space:null},{space:{room:'Vault',amount:12}},{space:{room:'Dry',amount:101}},{amp:11},{tone:-1},{tone:11},{pickup:7},{pickup:1.5}])
    assert.throws(()=>bank.normalize({...bank.factory[0].patch,...invalid}))
})
