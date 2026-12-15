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
const vstStorage={
  values:{},
  getItem(key){return this.values[key]??null},
  setItem(key,value){this.values[key]=value;saveEditor()}
}
let initialized=false,restoring=false,queued=false,hostIndex=0

let lastControls=[],edited
function saveEditor(){
  if(!initialized||restoring||queued)return
  queued=true
  queueMicrotask(()=>{
    queued=false
    if(restoring)return
    if(tourPatch){
      // The tour owns a temporary patch. Global controls remain live.
      const controls=[hostIndex,economy,+$('volume').value,mpe]
      const changed=controls.map((v,i)=>i>0&&v!==lastControls[i])
      lastControls=controls
      if(changed.some(Boolean))sendNative({type:'controls',changed,state:{index:hostIndex,economy,volume:controls[2],mpe}})
      return
    }
    if(showPreview&&lightsDirty)repaintEditor()
    const index=sounds.factory.findIndex(s=>s.patch.name===current().name)
    if(index>=0)hostIndex=index
    edited={index:hostIndex,patch:structuredClone(current())}
    const controls=[hostIndex,economy,+$('volume').value,mpe]
    const changed=controls.map((v,i)=>v!==lastControls[i])
    lastControls=controls
    sendNative({type:'state',changed,state:{index:hostIndex,patch:livePatch(),volume:+$('volume').value,
      economy,mpe,slots,active,previous,mine,phrase:$('phrase').value,open,space:readSpace()}})
  })
}
function syncHost([index,eco,level,mode],saved){
  restoring=true
  try{
    if(saved!==undefined){
      noteIds.clear()
      playing=false;showPreview=true;leaveTour()
      edited=null
      if(!saved){
        active=0;mine=[];menuBank=null
        previous.fill(null)
        slots[1]=structuredClone(presets[2])
        $('phrase').value=scores.findIndex(([name])=>name===openingPhrase)
        $('memberRange').value=48
        showSpace({room:'Dry',amount:22})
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
      showSpace(saved.space)
      menuBank=null
    }
    const switched=!initialized||index!==hostIndex||saved!==undefined
    if(switched)slots[active]=structuredClone(edited?.index===index?edited.patch:sounds.factory[index].patch)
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
vst.addEventListener('init',([values,json,version])=>{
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
function pluginBackend(observer){
  vst.addEventListener('frame',frame=>{
    if(playing&&frame.run!==run)return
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
    const next=frame.cue===1?'Down':frame.cue===2?'Up':p.stroke==='Alternate'?(frame.up?'Down':'Up'):p.stroke
    const wheel=$('pitchWheel'),mod=$('modWheel')
    if(+wheel.value!==Math.round(1000*frame.wheel)&&!wheel.matches(':active'))wheel.value=Math.round(1000*frame.wheel)
    if(+mod.value!==Math.round(127*frame.vibrato)&&!mod.matches(':active'))mod.value=Math.round(127*frame.vibrato)
    wheelReadout()
    observer({...frame,strings,writtenOpen:frame.open,open:frame.open.map(k=>k+transpose),
      pans:frame.open.map((_,i)=>pan+(.4*i-1)*frame.width*.01*(1-Math.abs(pan))),
      plate:{low:frame.low,levels:frame.mounts,spread:frame.spread},
      cue:frame.cue?next:null,nextStroke:next,strum:frame.count?{count:frame.count,span:frame.span}:null,
      run:frame.run,tourPart:frame.part})
    lastDraw=-Infinity
    animate(performance.now())
  })
  return {
    space:saveEditor,
    guide(open){if(open){if(playing)stop();else sendNative({type:'stop'})}},
    lesson(chapter,time){sendNative(chapter==null?{type:'stop'}:{type:'guide',chapter,time})},
    async send(m){
      if(m.type==='patch')saveEditor()
      else if(m.type==='start'||m.type==='stop'){noteIds.clear();sendNative(m)}
      else if(m.type==='on'||m.type==='off')noteEvent(m)
      else sendNative(m)
    }
  }
}
window.addEventListener('load',()=>{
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
