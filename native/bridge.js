// This script is bundled only into the local VST page. The editor owns UI
// state, the native processor owns the voices. Never open a second audio device.
// Draw on new telemetry or a local edit. Some hosts suspend WebKit's
// requestAnimationFrame even while the embedded view is on screen.
let pendingPaint=false
function repaintEditor(){
  if(pendingPaint)return
  pendingPaint=true
  setTimeout(()=>{
    pendingPaint=false
    lastDraw=-Infinity
    if(showPreview)lastLightDraw=-Infinity
    animate(performance.now())
  },16)
}
for(const event of ['resize','click','input'])
  window.addEventListener(event,repaintEditor,{passive:true})
for(const event of ['pointermove','pointerleave'])
  document.getElementById('spectrum').addEventListener(event,repaintEditor)
const vst=window.__JUCE__.backend
let revision=0
const sendNative=message=>vst.emitEvent('sst',{...message,revision})
let bankDirty=false,recallPending=false,presetPending=false
const vstStorage={
  values:{},
  getItem(key){return this.values[key]??null},
  setItem(key,value){
    if(!restoring&&key==='six-string-theory.user-bank.v1'){
      // Check the merged, formatted bank so it can still be exported.
      if(new TextEncoder().encode(value).length>4*1024*1024)throw Error('My sounds would exceed 4 MiB.')
      bankDirty=true
    }
    this.values[key]=value
    saveEditor()
  }
}
let initialized=false,restoring=false,queued=false,hostIndex=0

let lastControls=[],lastRange,edited
function saveEditor(){
  if(!initialized||restoring||queued)return
  queued=true
  queueMicrotask(()=>{
    queued=false
    if(restoring)return
    const memberRange=+$('memberRange').value
    if(tourPatch&&!bankDirty&&memberRange===lastRange){
      // The tour owns a temporary patch. Global controls remain live.
      const controls=[hostIndex,economy,+$('volume').value,mpe]
      const changed=controls.map((v,i)=>i>0&&v!==lastControls[i])
      lastControls=controls
      if(changed.some(Boolean))sendNative({type:'controls',changed,state:{index:hostIndex,economy,volume:controls[2],mpe}})
      return
    }
    // Range is global. Saving it during a tour must retain the player slot and room.
    bankDirty=false
    lastRange=memberRange
    const player=slots[active]
    if(showPreview&&lightsDirty)repaintEditor()
    const index=sounds.factory.findIndex(s=>s.patch.name===player.name)
    if(!tourPatch&&index>=0)hostIndex=index
    edited={index:hostIndex,patch:structuredClone(player)}
    const controls=[hostIndex,economy,+$('volume').value,mpe]
    const changed=controls.map((v,i)=>v!==lastControls[i])
    lastControls=controls
    const recall=recallPending
    const presetLoad=presetPending
    recallPending=presetPending=false
    sendNative({type:'state',changed,recall,presetLoad,state:{index:hostIndex,patch:tourPatch?{...player,memberRange,touching:false}:livePatch(),volume:+$('volume').value,
      economy,mpe,slots,active,previous,mine,phrase:$('phrase').value,open,space:beforeTourSpace??readSpace()}})
  })
}
let playerModes,displayedPlayer=-1,modeSlot=0
// Audition controls last for the editor session. Never automate the
// musician's host parameter or save the click into a sound.
let hostGroove=2
const tourSettings={click:true,groove:1}
function updateTourSettings(){
  if(tourPatch)sendNative({type:'tourSettings',run,...tourSettings})
}
function showPlayer(index,slot=modeSlot){
  modeSlot=slot
  const modes=$('playerMode')
  if(displayedPlayer!==index){
    modes.replaceChildren(...playerModes[index].map(name=>new Option(name)))
    modes.disabled=!index
    $('modeLabel').className=index?'':'inactive'
    displayedPlayer=index
  }
  modes.selectedIndex=index?slot:0
  $('modeName').textContent=modes.value
  $('modeLabel').title=index?'Player Mode '+['I','II','III'][slot]+' · '+modes.value:'Choose a player to use modes'
  const menu=$('player')
  menu.selectedIndex=index
  $('playerName').textContent=menu.value
  $('instrument').style.setProperty('--portrait',['#a4b0b1','#ffad60','#87e1ca','#ffda83','#ffabbf','#c2a8ff','#ffcb78','#8ed5fc'][index])
  $('playerStrip').title=[
    'Use the original MIDI and picking settings',
    'Punchy downstrokes, lighter returns and a late eighth',
    'Spare bass and treble replies with room between strokes',
    'Alternating thumb and fingers with a ringing top line',
    'Slow sweeps, economy picking and expressive vibrato',
    'Short, syncopated strokes and a muted finish',
    'Hammer-ons, pull-offs and two-hand taps for wide reaches',
    'Crosscut for rolling eighths in groups of seven, Split Bend for one moving string, Glissando for connected leads'
  ][index]+' · Host MIDI'
  Array.from($('portraits').children).forEach((g,i)=>g.style.display=i===index?'':'none')
}
function setupPlayers(names,modes){
  playerModes=modes
  displayedPlayer=-1
  $('playerMode').onchange=()=>{
    const index=$('playerMode').selectedIndex
    showPlayer($('player').selectedIndex,index)
    sendNative({type:'playerMode',index})
  }
  const menu=$('player')
  menu.replaceChildren(...names.map(name=>new Option(name)))
  const choose=index=>{
    showPlayer(index)
    sendNative({type:'player',index})
  }
  menu.onchange=()=>choose(menu.selectedIndex)
  $('playerPrev').onclick=()=>choose((menu.selectedIndex+names.length-1)%names.length)
  $('playerNext').onclick=()=>choose((menu.selectedIndex+1)%names.length)
}
const rooms=['Dry','Booth','Studio','Small Hall','Large Hall']
let hostVoice={tone:5,pickup:0,amp:0,palmMute:0,contactSounds:2,space:{room:'Dry',amount:0}},hostPlayer=0,hostMode=0
const voiceDials={}
function displayVoice(p){
  voiceDials.tone.show(p.tone??5)
  voiceDials.amp.show(p.amp??0)
  $('pickup').selectedIndex=p.pickup??0
  if(!palmDragging)showPalm(p.palmMute)
  showContacts(p.contactSounds)
  showSpace(p.space)
  for(const [id,,home] of outputEffects)effectControls[id].show(p[id]??home)
}
let presetScope=0
function showScope(index){
  presetScope=index
  const menu=$('libraryScope')
  menu.selectedIndex=index
  menu.title=['Load the sound and its entire Output strip',
    'Load through Amp. Keep Phaser, Delay and Room',
    'Load the instrument. Keep Pickup, Tone, Amp, Phaser, Delay and Room'][index]
  menu.onchange=()=>{
    showScope(menu.selectedIndex)
    sendNative({type:'presetScope',index:presetScope})
  }
}
function recallVoice(p,presetLoad=false){
  presetPending=presetLoad
  if(presetLoad&&presetScope){
    // Only the working copy changes. Saved patches and A/B stay complete.
    p.space={...hostVoice.space}
    for(const [id] of outputEffects)p[id]=hostVoice[id]
    if(presetScope===2)for(const id of ['pickup','tone','amp'])p[id]=hostVoice[id]
  }
  // Older banks lack some controls. Use predictable, dry defaults.
  hostVoice={pickup:p.pickup??0,tone:p.tone??5,amp:p.amp??0,palmMute:p.palmMute??0,
    contactSounds:p.contactSounds??2,space:p.space??{room:'Dry',amount:0}}
  for(const [id,,home] of outputEffects)hostVoice[id]=p[id]??home
  Object.assign(p,hostVoice)
  displayVoice(hostVoice)
  // Send the complete patch and its host parameters together in saveEditor.
  recallPending=true
}
function setupVoiceDial(key,home){
  const dial=$(key)
  let drag=null,value=home
  function paint(v){
    value=v
    const label=v.toFixed(1),off=key==='amp'&&v===0
    dial.style.setProperty('--angle',(v-5)*27+'deg')
    dial.setAttribute('aria-valuenow',v)
    dial.setAttribute('aria-valuetext',key==='amp'?(off?'Bypassed':label):label+(v===5?' neutral':v<5?' warm':' bright'))
    $(key+'Value').textContent=off?'Off':label
  }
  function turn(v){
    paint(Math.max(0,Math.min(10,Math.round(v*10)/10)))
    current()[key]=value
    if(tourPatch){patchChanged();return}
    hostVoice[key]=value
    sendNative({type:key+'Value',value})
    if(!drag){saveEditor();showSound()}
  }
  bindDialDrag(dial,0,10,()=>value,v=>{
    if(drag.scene===tourPatch)turn(v)
  },()=>{
    drag={scene:tourPatch}
    if(!tourPatch)sendNative({type:key+'Begin'})
  },()=>{
    const scene=drag.scene
    drag=null
    if(!scene){sendNative({type:key+'End'});saveEditor();showSound()}
  })
  dial.ondblclick=()=>turn(home)
  dial.onkeydown=e=>{
    const delta={ArrowUp:.1,ArrowRight:.1,ArrowLeft:-.1,ArrowDown:-.1,Home:-10,End:10}
    if(!Object.hasOwn(delta,e.key))return
    e.preventDefault()
    turn(value+delta[e.key])
  }
  voiceDials[key]={show(v){if(!drag||drag.scene!==tourPatch)paint(v)},read(v){return drag?value:v}}
}
const effectControls={}
function setupEffect([id,label,home,menu],index){
  const node=$(id)
  let drag=null
  function show(value){
    if(drag&&drag.scene===tourPatch)return
    if(menu){
      node.selectedIndex=value
      node.nextElementSibling.disabled=!value
    }else{
      node.value=value
      const text=node.disabled?'Off':Math.round(value)+'%'
      node.nextElementSibling.textContent=text
      node.setAttribute('aria-valuetext',text)
    }
  }
  function edit(){
    if(drag&&drag.scene!==tourPatch)return
    const value=menu?node.selectedIndex:+node.value
    current()[id]=value
    if(menu){
      show(value)
      const slider=node.nextElementSibling
      effectControls[slider.id].show(+slider.value)
    }else{
      node.nextElementSibling.textContent=value+'%'
      node.setAttribute('aria-valuetext',value+'%')
    }
    if(tourPatch){patchChanged();return}
    hostVoice[id]=value
    sendNative({type:'fxValue',index,value})
    if(!drag){saveEditor();showSound()}
  }
  effectControls[id]={show,read:v=>drag?hostVoice[id]:v}
  if(menu){
    node.replaceChildren(...menu.map(name=>new Option(name)))
    node.onchange=edit
    return
  }
  node.onpointerdown=e=>{
    if(e.button!==0||drag)return
    node.setPointerCapture(e.pointerId)
    drag={scene:tourPatch}
    if(!tourPatch)sendNative({type:'fxBegin',index})
  }
  node.onlostpointercapture=node.onblur=()=>{
    if(!drag)return
    const scene=drag.scene
    drag=null
    if(!scene){sendNative({type:'fxEnd',index});saveEditor();showSound()}
  }
  node.oninput=edit
  node.ondblclick=()=>{node.value=home;edit()}
}
let palmDragging=false
function showPalm(value){
  $('palmMute').value=value
  $('palmMuteValue').textContent=Math.round(value)+'%'
}
function showContacts(index,id='contactSounds'){
  Array.from($(id).children).forEach((button,i)=>button.setAttribute('aria-pressed',i===index))
}
function setupTouchControls(pickups){
  document.querySelector('.pickMain').after($('touchControls').content)
  setupVoiceDial('tone',5)
  setupVoiceDial('amp',0)
  outputEffects.forEach(setupEffect)
  const pickup=$('pickup')
  pickup.replaceChildren(...pickups.map(name=>new Option(name)))
  pickup.onchange=()=>{
    const index=pickup.selectedIndex
    current().pickup=index
    if(tourPatch){patchChanged();return}
    hostVoice.pickup=index
    sendNative({type:'pickup',index})
    saveEditor();showSound()
  }
  palmDragging=false
  const slider=$('palmMute')
  let palmScene=null
  slider.onpointerdown=e=>{
    if(e.button!==0||palmDragging)return
    slider.setPointerCapture(e.pointerId)
    palmDragging=true
    palmScene=tourPatch
    if(!palmScene)sendNative({type:'palmBegin'})
  }
  slider.onlostpointercapture=slider.onblur=()=>{
    if(!palmDragging)return
    palmDragging=false
    if(!palmScene){sendNative({type:'palmEnd'});saveEditor();showSound()}
  }
  slider.oninput=()=>{
    if(palmDragging&&palmScene!==tourPatch)return
    const value=+slider.value
    current().palmMute=value
    showPalm(value)
    if(tourPatch){patchChanged();return}
    hostVoice.palmMute=value
    sendNative({type:'palmValue',value})
    if(!palmDragging){saveEditor();showSound()}
  }
  slider.ondblclick=()=>{slider.value=slider.defaultValue;slider.oninput()}
  $('tourClick').onclick=()=>{
    tourSettings.click=!tourSettings.click
    $('tourClick').setAttribute('aria-pressed',tourSettings.click)
    updateTourSettings()
  }
  $('groove').onchange=()=>{
    const index=$('groove').selectedIndex
    if(tourPatch){tourSettings.groove=index;updateTourSettings();return}
    hostGroove=index
    sendNative({type:'groove',index})
  }
  Array.from($('fretGrind').children).forEach((button,index)=>{
    button.onclick=()=>{
      showContacts(index,'fretGrind')
      sendNative({type:'fretGrind',index})
    }
  })
  Array.from($('contactSounds').children).forEach((button,index)=>{
    button.onclick=()=>{
      showContacts(index)
      current().contactSounds=index
      if(tourPatch){patchChanged();return}
      hostVoice.contactSounds=index
      sendNative({type:'contactSounds',index})
      saveEditor();showSound()
    }
  })
}
function syncHost([index,eco,level,mode,playerIndex,palm,contacts,slot,tone=5,pickup=0,amp=0,room=0,wet=0,...fx],saved){
  showScope(fx[outputEffects.length]??0)
  hostGroove=fx[outputEffects.length+2]??2
  $('groove').selectedIndex=tourPatch?tourSettings.groove:hostGroove
  showContacts(fx[outputEffects.length+1]??2,'fretGrind')
  hostVoice={pickup,tone:voiceDials.tone.read(tone),amp:voiceDials.amp.read(amp),
    palmMute:palmDragging?hostVoice.palmMute:palm,contactSounds:contacts,
    space:{room:rooms[room],amount:Math.round(wet)}}
  outputEffects.forEach(([id,,home],i)=>{
    hostVoice[id]=effectControls[id].read(Math.round(fx[i]??home))
  })
  hostPlayer=playerIndex;hostMode=slot
  restoring=true
  try{
    if(saved!==undefined){
      bankDirty=false
      noteIds.clear()
      playing=false;showPreview=true;leaveTour()
      edited=null
      if(!saved){
        active=0;mine=[];menuBank=null
        previous.fill(null)
        slots[1]=structuredClone(sounds.factory[2].patch)
        $('phrase').value=scores.findIndex(([name])=>name===openingPhrase)
        $('memberRange').value=48
        vstStorage.setItem('six-string-theory.user-bank.v1',sounds.encode([]))
      }
    }
    if(saved){
      edited={index:saved.index,patch:structuredClone(saved.slots[saved.active])}
      mine=saved.mine
      vstStorage.setItem('six-string-theory.user-bank.v1',sounds.encode(mine))
      $('memberRange').value=saved.patch.memberRange??48
      active=saved.active===1?1:0
      slots.splice(0,2,...saved.slots)
      previous.splice(0,2,...saved.previous)
      $('phrase').value=saved.phrase
      menuBank=null
    }
    if(saved!==undefined)lastRange=+$('memberRange').value
    const switched=!initialized||index!==hostIndex||saved!==undefined
    if(switched)slots[active]=structuredClone(edited?.index===index?edited.patch:sounds.factory[index].patch)
    Object.assign(slots[active],hostVoice)
    if(tourPatch)beforeTourSpace=hostVoice.space
    else{
      displayVoice(hostVoice)
      showPlayer(hostPlayer,hostMode)
      if(!switched)showSound()
    }
    hostIndex=index
    if(switched||economy!==eco){economy=eco;showQuality()}
    if(switched||mpe!==mode){mpe=mode;showRouting()}
    if(+$('volume').value!==Math.round(level))$('volume').value=Math.round(level)
    lastControls=[index,eco,Math.round(level),mode]
    if(switched){
      details(saved?.open??-1)
      suggestions();transport()
      if(showPreview)preview()
    }
    initialized=true
    if(switched){lightsDirty=true;repaintEditor()}
  }finally{restoring=false}
}
function readState(json){
  if(!json)return null
  try{
    const s=JSON.parse(json)
    if(![0,1].includes(s.active)||s.slots.length!==2||s.previous.length!==2||
       !Number.isInteger(s.open)||s.open< -1||s.open>=macros.length||
       !Number.isInteger(+s.phrase)||!scores[+s.phrase]||!s.space||!s.patch)return null
    s.slots=s.slots.map(sounds.normalize)
    s.previous=s.previous.map(p=>p&&sounds.normalize(p))
    s.mine=sounds.decode(sounds.encode(s.mine))
    return s
  }catch{return null}
}
vst.addEventListener('init',([values,json,version,names,modes,pickups])=>{
  setupTouchControls(pickups)
  setupPlayers(names,modes)
  revision=version
  syncHost(values,readState(json))
})
vst.addEventListener('host',values=>syncHost(values))
const noteIds=new Map()
let nextId=0
function noteEvent(message){
  if(message.type==='on'){
    for(const n of message.notes){
      const id=nextId++%65536
      noteIds.set(n.id,{key:n.pitch,id})
      sendNative({type:'on',id,key:n.pitch,pin:n.pin??-1,velocity:n.velocity})
    }
  }else if(message.type==='off'){
    const n=noteIds.get(message.id)
    if(n)sendNative({type:'off',...n})
    noteIds.delete(message.id)
  }
}
// Only explicit user edits are sent back. A late telemetry frame that
// displays the next section must never reapply its defaults to the DSP.
function patchChanged(){
  if(tourPatch)sendNative({type:'scene',part:tourIndex,run,patch:livePatch(),space:readSpace()})
  saveEditor()
}
function pluginBackend(observer){
  vst.addEventListener('bank',([version,exporting,error,text])=>{
    if(version!==revision)return
    if(error||exporting)$('libInfo').textContent=error||'Exported My sounds.'
    else importBankText(text)
  })
  vst.addEventListener('frame',frame=>{
    if(playing&&frame.run!==run)return
    showActivity(frame)
    if(playing&&!frame.running){
      playing=false;showPreview=true;leaveTour();transport();preview()
    }
    const p=current(),transpose=12*p.octave
    const strings=frame.strings.map(a=>{
      if(!a)return null
      while(a.levels.length<32)a.levels.push(0)
      while(a.sides.length<13){a.sides.push(0);a.beatHz.push(0)}
      return {...a,pitch:a.pitch+transpose,level:Math.hypot(...a.levels),attack:p.source,
        fastestBeat:Math.max(0,...a.beatHz.filter((_,i)=>a.sides[i]>1e-6))}
    })
    if(strings.some(Boolean))showPreview=false
    if(!strings.some(Boolean)){lastLightDraw=-Infinity;lightsDirty=true}
    const pan=frame.pan/100
    const wheel=$('pitchWheel'),mod=$('modWheel')
    if(+wheel.value!==Math.round(1000*frame.wheel)&&!wheel.matches(':active'))wheel.value=Math.round(1000*frame.wheel)
    if(+mod.value!==Math.round(127*frame.vibrato)&&!mod.matches(':active'))mod.value=Math.round(127*frame.vibrato)
    wheelReadout()
    observer({...frame,strings,writtenOpen:frame.open,open:frame.open.map(k=>k+transpose),
      pans:frame.open.map((_,i)=>pan+(.4*i-1)*frame.width*.01*(1-Math.abs(pan))),
      plate:{low:frame.low,levels:frame.mounts,spread:frame.spread},
      cue:frame.cue===1?'Down':frame.cue===2?'Up':null,strum:frame.count?{count:frame.count,span:frame.span}:null,
      run:frame.run,tourPart:frame.part})
    lastDraw=-Infinity
    animate(performance.now())
  })
  return {
    loopBanks,loopBar,
    transport(playing,tour){
      const group=$('audition')
      group.classList.toggle('playing',playing)
      group.classList.toggle('touring',tour)
      const menu=$('phrase'), option=menu.selectedOptions[0]
      group.querySelector('label').textContent=tour?'Tour':'Loop · '+option.parentElement.label
      const chords=chordNames[option.text]
      menu.title=$('libLoop').title=chords?chords.join(' → '):option.text
      $('status').classList.toggle('audition',playing)
    },
    stringLight(track,a){
      const energy=a?Math.tanh(5*a.level)*(.36+.64*Math.exp(-a.age*8)):0
      const step=Math.round(12*energy)
      if(track.lightStep===step)return
      track.lightStep=step
      track.style.setProperty('--energy',String(step/12))
    },
    panelScale:()=>instrumentScale,
    status(title,running){
      if(tourPatch)return tour.name+'\n'+tourPatch.name
      if(!running)return 'Note input'
      const demo=playerLoops[title]
      const loop='Loop · '+title
      if(!demo&&displayedPlayer<=0)return loop
      const player=displayedPlayer>0?displayedPlayer:demo.player
      const mode=displayedPlayer>0?modeSlot:demo.mode
      return loop+'\n'+$('player').options[player].text+' · '+playerModes[player][mode]
    },
    recall:recallVoice,
    section(p){
      displayVoice(p??hostVoice)
      $('groove').selectedIndex=p?tourSettings.groove:hostGroove
      const cue=p?tour.sections[tourIndex]:null
      showPlayer(cue?cue[5]:hostPlayer,cue?cue[6]:hostMode)
      $('playerStrip').inert=!!p
      if(!p)Object.assign(slots[active],hostVoice)
    },
    bank(json){sendNative(json===undefined?{type:'importBank'}:{type:'exportBank',json})},
    space(room,amount){
      current().space={room,amount}
      if(!tourPatch){
        hostVoice.space=current().space
        sendNative({type:'space',room:rooms.indexOf(room),amount})
        showSound()
      }
      patchChanged()
    },
    guide(open){if(open){if(playing)stop();else sendNative({type:'stop'})}},
    lesson(chapter,time){sendNative(chapter==null?{type:'stop'}:{type:'guide',chapter,time})},
    async send(m){
      if(m.type==='patch')patchChanged()
      else if(m.type==='start'||m.type==='stop'){
        noteIds.clear()
        sendNative(m.type==='start'&&m.part!=null?{...m,...tourSettings}:m)
      }
      else if(m.type==='on'||m.type==='off')noteEvent(m)
      else sendNative(m)
    }
  }
}
window.addEventListener('load',()=>{
  setupPanel()
  // Keep changing pixels separate from the surrounding gradients and shadows.
  for(const el of document.querySelectorAll('.dial canvas,#volume,#wave,#spectrum,#mounts')){
    el.style.transform='translateZ(0)'
    el.style.contain='strict'
  }
  // Leave room for the native macOS slider thumb within its paint bounds.
  $('volume').style.height='18px'
  $('midi').disabled=true
  $('midi').textContent='MIDI via host'
  sendNative({type:'ready'})
})
