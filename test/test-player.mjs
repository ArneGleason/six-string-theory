import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {runInNewContext} from 'node:vm'

const read=name=>readFileSync(new URL('../'+name,import.meta.url),'utf8')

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
    touchControls:{content:{}},
    contactSounds:{children:[0,1,2].map(()=>({setAttribute(key,value){this[key]=value}}))},
    pickup:{replaceChildren(...options){this.options=options}},
    ampValue:{},amp:{style:{setProperty(k,v){this[k]=v}},setPointerCapture(id){this.pointer=id},
      setAttribute(k,v){this[k]=v},focus(){}},
    toneValue:{},tone:{style:{setProperty(k,v){this[k]=v}},setPointerCapture(id){this.pointer=id},
      setAttribute(k,v){this[k]=v},focus(){}},
    palmMuteValue:{},palmMute:{defaultValue:0,setPointerCapture(id){this.pointer=id}},
    playerStrip:{style:{setProperty(){}}},
    portraits:{children:names.map(()=>({style:{}}))}
  }
  const bridge=read('native/bridge.js')
  const page=read('native/player.html')
  for(const id of Object.keys(elements))if(id!=='volume')assert.ok(page.includes('id="'+id+'"'))
  const context={
    window:{__JUCE__:{backend},addEventListener(){}},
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
  assert.deepEqual(writes.map(x=>[x.type,x.index]),[['player',6],['player',0],['player',2]])
  for(const [index,name] of names.entries()){
    events.host([0,false,75,false,index,66,1,2])
    assert.equal(elements.modeName.textContent,modes[index][index?2:0])
    assert.equal(elements.playerName.textContent,name)
    assert.deepEqual(elements.portraits.children.map(x=>x.style.display),names.map((_,i)=>i===index?'':'none'))
  }
  assert.equal(writes.length,3)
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
  const tone=elements.tone
  assert.equal(elements.toneValue.textContent,'5.0')
  events.host([0,false,75,false,0,20,0,0,2.5])
  assert.equal(tone.style['--angle'],'-67.5deg')
  tone.onpointerdown({button:0,pointerId:3,clientX:20,clientY:72})
  tone.onpointermove({pointerId:3,clientX:20,clientY:0})
  events.host([0,false,75,false,0,20,0,0,1])
  assert.equal(elements.toneValue.textContent,'7.5')
  tone.onlostpointercapture()
  tone.onblur()
  for(const key of ['Home','ArrowRight','End'])tone.onkeydown({key,preventDefault(){}})
  tone.ondblclick()
  assert.equal(tone['aria-valuetext'],'5.0 neutral')
  assert.deepEqual(writes.slice(12).map(x=>[x.type,x.value]),[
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
  assert.equal(old.tone,5)
  assert.equal(old.pickup,0)
  recall(saved)
  assert.equal(elements.space.amount,9)
})

test('Economy picking survives a sound bank round trip',()=>{
  const store=Function(read('src/engine.js')+'\n'+read('src/perform.js')+'\nreturn presetStore()')()
  const patch={...store.factory[0].patch,name:'Sweep test',stroke:'Economy'}
  assert.equal(store.decode(store.encode([patch]))[0].stroke,'Economy')
})

test('VST factory voicings, player loops and One More Turn share a playable catalog',()=>{
  const base=read('src/engine.js')+'\n'+read('src/perform.js')
  const old=Function(base+'\nreturn presetStore().factory')()
  const {bank,scores,loopSounds,tour,song,playerLoops}=Function(base+'\n'+read('native/repertoire.js')+
    '\nreturn {bank:presetStore(),scores,loopSounds,tour,song:tourSequence(48000),playerLoops}')()
  const names=bank.factory.map(s=>s.patch.name)
  assert.deepEqual(names.slice(0,55),old.map(s=>s.patch.name))
  assert.equal(names.length,59)
  assert.equal(scores.length,13)
  for(const {bank:group,baseIndex,patch} of bank.factory){
    const [restored]=bank.decode(bank.encode([{...patch,name:'My variation'}]))
    assert.equal(restored.pickup,patch.pickup)
    assert.equal(restored.tone,patch.tone)
    for(const k of ['amp','palmMute','contactSounds','space']){
      assert.ok(Object.hasOwn(patch,k),patch.name+' missing '+k)
      assert.deepEqual(restored[k],patch[k])
    }
    if(['Workshop','Side modes'].includes(group)){
      assert.equal(patch.space.room,'Dry')
      assert.equal(patch.amp,0)
      assert.equal(patch.palmMute,0)
    }
    if(group==='Electric')assert.equal(names[baseIndex],'Bare Wire')
  }
  for(const [name] of scores){
    assert.equal(loopSounds[name].length,3)
    for(const sound of loopSounds[name])assert.ok(names.includes(sound),sound)
  }
  assert.equal(Object.keys(playerLoops).length,4)
  const sections=song.events.filter(e=>e.type==='patch')
  assert.equal(sections.length,16)
  assert.equal(tour.name,'One More Turn')
  assert.equal(new Set(tour.sections.map(row=>row[5])).size,7)
  assert.equal(sections[0].value.pickup,1)
  assert.equal(sections[8].value.amp,8.4)
  assert.equal(sections[11].value.amp,0)
  assert.ok(sections[15].value.tone<sections[0].value.tone)
  sections.forEach(({value},i)=>assert.equal(value.name,tour.sections[i][1]))
  const mine={...bank.factory[57].patch,name:'Mine',amp:0,contactSounds:0,palmMute:43.5,
    space:{room:'Studio',amount:38},player:3,mode:1,economy:true,mpe:true,memberRange:12,volume:42,phrase:7}
  const [copy]=bank.decode(bank.encode([mine]))
  for(const key of ['player','mode','economy','mpe','memberRange','volume','phrase'])assert.ok(!(key in copy))
  for(const key of ['palmMute','contactSounds','amp','space'])assert.deepEqual(copy[key],mine[key])
  for(const invalid of [{palmMute:101},{palmMute:-1},{contactSounds:.5},{contactSounds:3},
    {space:null},{space:{room:'Vault',amount:12}},{space:{room:'Dry',amount:101}},{amp:11},{tone:-1},{tone:11},{pickup:7},{pickup:1.5}])
    assert.throws(()=>bank.normalize({...bank.factory[0].patch,...invalid}))
})
