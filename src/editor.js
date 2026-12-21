const $=id=>document.getElementById(id)
const clamp=(v,a,b)=>Math.max(a,Math.min(b,v))
const names=['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B']
const note=p=>names[p%12]+(Math.floor(p/12)-1)
const format=(key,v)=>key==='ring'?(.12*200**(v/100)).toFixed(2)+' s':['focus','build'].includes(key)?v.toFixed(1)+' ×':v+'%'
const sounds=presetStore(),userBank='My sounds'
const opening=sounds.factory.find(s=>s.patch.name===loopSounds[openingPhrase][0])
const slots=[structuredClone(opening.patch),{...presets[2]}]
let active=0,open=-1,playing=false,view,showPreview=true,selected=-1
// A tour gets a disposable working copy. Neither slot is replaced by
// automation, even if the page is reloaded in the middle of a section.
let tourPatch=null,tourIndex=-1,run=0,beforeTourSpace=null
const current=()=>tourPatch??slots[active]
const memory='six-strings.0132'
const fingers=new Set()
const qualityKey='six-string-theory.quality'
let economy=false
try{economy=localStorage.getItem(qualityKey)==='Economy'}catch{}
function showQuality(){
  const mode=economy?'Economy':'Full'
  for(const button of $('quality').children)button.setAttribute('aria-pressed',button.textContent===mode)
  put($('qualityHint'),economy?'16 partials · Less CPU':'32 partials · Full detail')
}
showQuality()
const livePatch=()=>({...current(),volume:+$('volume').value,touching:fingers.size>0,economy,memberRange:+$('memberRange').value})
for(const button of $('quality').children)button.onclick=()=>{
  economy=button.textContent==='Economy'
  showQuality()
  try{localStorage.setItem(qualityKey,button.textContent)}catch{}
  send({type:'patch',value:{economy}})
  if(showPreview)preview()
}
const panLabel=value=>value===0?'C':(value<0?'L':'R')+Math.abs(value)
const stereoKeys=['pan','width']
const readSpace=()=>({room:$('space').value,amount:+$('spaceAmount').value})
function remember(){
  const {room:space,amount:spaceAmount}=beforeTourSpace??readSpace()
  try{sessionStorage.setItem(memory,JSON.stringify({slots,previous,active,open,phrase:$('phrase').value,hideTry:$('trySounds').hidden,
    mpe,memberRange:+$('memberRange').value,space,spaceAmount}))}catch{}
}
// Down and Up show only an explicit one-shot cue, never automatic picking.
let armed=null
function showCue(cue){
  if(cue===armed)return
  armed=cue
  for(const button of $('cues').children)
    button.setAttribute('aria-pressed',button.dataset.pick===cue)
}
const backend=(window.pluginBackend??browserBackend)(snapshot=>{
  if(snapshot.error){if(tourPatch)stop();$('status').textContent=snapshot.error;return}
  if(playing&&snapshot.run!==run)return
  if(tourPatch&&snapshot.finishedTour){stop();return}
  showCue(snapshot.cue)
  if(showPreview)return
  view=snapshot
  if(tourPatch&&snapshot.tourPart>=0&&snapshot.tourPart!==tourIndex)showSection(snapshot.tourPart)
  display()
})
function send(m){
  backend.send(m,livePatch()).catch(e=>{
    playing=false;showPreview=true;leaveTour();transport();$('status').textContent='Audio unavailable · '+e.message
  })
}
function preview(){
  const synth=new Instrument(44100,livePatch())
  if(armed)synth.message({type:'cue',direction:armed})
  const {events}=sequence(+$('phrase').value,44100)
  const first=events[0]
  // Include separate thumb and finger attacks on the opening beat.
  for(const event of events){
    if(event.at!==first.at)break
    synth.message(event)
  }
  const sweep=current().gather?(first.notes.length-1)*current().gap:0
  synth.render(new Float32Array(4096+Math.ceil(44.1*sweep)))
  view=synth.snapshot()
  display()
}
function apply(){
  send({type:'patch',value:livePatch()})
  if(showPreview)preview()
  refresh()
}
function change(key,v){
  const p=current()
  p[key]=v
  if(key==='material')Object.assign(p,materials[v])
  if(key==='stiffness'||key==='loss')p.material='Custom'
  if(key==='feed'&&v>0&&p.path==='Off')p.path='Hold'
  if(key==='path'&&v==='Off')p.feed=0
  if(key==='path'&&v!=='Off'&&!p.feed)p.feed=85
  if(key==='swell'||key==='build'){
    p.path='Feedback'
    if(!p.feed)p.feed=100
  }
  apply()
}
for(const id of ['phrase','libLoop']){
  const menu=$(id)
  if(backend.loopBanks){
    for(const [label,names] of Object.entries(backend.loopBanks)){
      const group=document.createElement('optgroup')
      group.label=label
      for(const name of names)group.append(new Option(name,scores.findIndex(row=>row[0]===name)))
      menu.append(group)
    }
  }else scores.forEach(([name],i)=>menu.add(new Option(name,i)))
}
$('phrase').value=scores.findIndex(([name])=>name===openingPhrase)
for(const key of ['material','source','path','damping','damper'])$(key).onchange=()=>change(key,$(key).value)
for(const button of $('octave').children)button.onclick=()=>change('octave',+button.dataset.octave)
// Routing follows the controller across preset changes. The travel and
// vibrato settings belong to the sound. Wheels are transient gestures.
let mpe=false
for(const key of ['bendDown','bendUp','memberRange']){
  const [lo,hi]=pitchLimits[key]||[1,48]
  for(let n=lo;n<=hi;n++)$(key).add(new Option((key==='memberRange'?'±':'')+n+' st',n))
}
$('memberRange').value=48
const controllerPanel=$('pitchPanel'),controllerButton=$('pitchToggle')
function showControllers(expanded){
  controllerPanel.hidden=!expanded
  controllerButton.setAttribute('aria-expanded',expanded)
}
controllerButton.onclick=()=>showControllers(controllerPanel.hidden)
$('closePitch').onclick=()=>{showControllers(false);controllerButton.focus()}
document.addEventListener('keydown',e=>{
  if(e.key==='Escape'&&!controllerPanel.hidden)$('closePitch').click()
})
document.addEventListener('pointerdown',e=>{
  if(!controllerPanel.hidden&&!controllerPanel.contains(e.target)&&!controllerButton.contains(e.target))showControllers(false)
})
function showRouting(){
  const mode=mpe?'MPE':'MIDI'
  for(const tag of controllerButton.children)tag.classList.toggle('activeMode',tag.textContent===mode)
  controllerButton.setAttribute('aria-label','MPE / MIDI CTRL · '+mode+' active')
  for(const button of $('pitchMode').children)button.setAttribute('aria-pressed',button.textContent===mode)
  $('memberSettings').hidden=!mpe
  put($('pitchHint'),mpe?'MIDI Polyphonic Expression · Ch 1 controls both wheels. Use one note per channel on 2–16.':'MIDI · The pitch wheel bends the whole chord. Choose MPE for independent note bends.')
}
function wheelReadout(){
  const p=current(),wheel=+$('pitchWheel').value/1000,mod=+$('modWheel').value
  const shift=wheel*(wheel<0?p.bendDown:p.bendUp)
  put($('pitchWheel').nextElementSibling,p.whammy?shift.toFixed(1)+' st':'Off')
  put($('modWheel').nextElementSibling,Math.round(100*mod/127)+'%')
}
function performanceEvent(m){
  if(!m)return
  if(m.type==='on'){showPreview=false;selected=-1}
  if(m.type==='cue'){cueStroke(m.direction);return}
  if(m.type==='stop'){muteAll();return}
  if(!m.channel&&m.type!=='off'&&m.type!=='on'){
    if(m.type==='bend')$('pitchWheel').value=Math.round(1000*m.value)
    if(m.type==='vibrato')$('modWheel').value=Math.round(127*m.value)
    if(m.type==='resetWheels')$('pitchWheel').value=$('modWheel').value=0
    wheelReadout()
  }
  send(m)
}
function resetWheels(){performanceEvent({type:'resetWheels'})}
function muteAll(){resetWheels();stop(true)}
for(const button of $('pitchMode').children)button.onclick=()=>{
  const next=button.textContent==='MPE'
  if(next===mpe)return
  mpe=next
  resetWheels();showRouting();remember()
}
$('memberRange').onchange=()=>{send({type:'patch',value:{memberRange:+$('memberRange').value}});remember()}
$('whammy').onclick=()=>change('whammy',!current().whammy)
for(const key of Object.keys(pitchLimits)){
  $(key).oninput=e=>change(key,+e.target.value)
  $(key).ondblclick=()=>change(key,home(key))
}
let wheelHeld=false
$('pitchWheel').oninput=e=>{
  wheelHeld=true
  performanceEvent({type:'bend',channel:0,value:+e.target.value/1000})
}
function centreWheel(){
  if(wheelHeld)performanceEvent({type:'bend',channel:0,value:0})
  wheelHeld=false
}
window.addEventListener('blur',centreWheel)
$('pitchWheel').onblur=centreWheel
const springKeys=['ArrowLeft','ArrowRight','ArrowUp','ArrowDown','PageUp','PageDown','Home','End']
$('pitchWheel').onkeyup=e=>{if(springKeys.includes(e.key))centreWheel()}
$('pitchWheel').onpointerdown=e=>{
  if(e.button!==0)return
  const release=event=>{
    if(event.pointerId!==e.pointerId)return
    window.removeEventListener('pointerup',release,true)
    window.removeEventListener('pointercancel',release,true)
    centreWheel()
  }
  window.addEventListener('pointerup',release,true)
  window.addEventListener('pointercancel',release,true)
}
$('modWheel').oninput=e=>performanceEvent({type:'vibrato',value:+e.target.value/127})
$('modWheel').ondblclick=()=>performanceEvent({type:'vibrato',value:0})
function refreshPitch(p){
  showRouting()
  $('whammy').setAttribute('aria-pressed',p.whammy)
  for(const key of Object.keys(pitchLimits)){
    $(key).value=p[key]
    if(key.startsWith('bend'))$(key).disabled=!p.whammy
  }
  $('pitchWheel').disabled=!p.whammy
  put($('bendSpread').nextElementSibling,p.bendSpread+'%')
  put($('vibRate').nextElementSibling,p.vibRate.toFixed(1)+' Hz')
  put($('vibDepth').nextElementSibling,(window.pluginBackend?'':'±')+p.vibDepth+'¢')
  wheelReadout()
}
$('pickMode').onchange=e=>{
  const p=current()
  if(p.gather)p.lastGather=p.gather
  change('gather',e.target.value==='Manual'?0:p.lastGather||30)
}
for(const button of $('gather').children)button.onclick=()=>change('gather',+button.dataset.ms)
$('strumStart').onchange=e=>change('timing',e.target.value)
$('stroke').onchange=e=>change('stroke',e.target.value)
$('balance').oninput=e=>change('balance',+e.target.value)
$('balance').ondblclick=()=>change('balance',0)
function cueStroke(direction){
  showCue(direction)
  send({type:'cue',direction})
}
for(const button of $('cues').children)button.onclick=()=>{
  const direction=button.dataset.pick
  cueStroke(armed===direction?null:direction)
}
$('gap').oninput=e=>change('gap',+e.target.value)
$('gap').ondblclick=()=>change('gap',home('gap'))
$('swellMain').oninput=e=>change('swell',+e.target.value)
for(const key of stereoKeys){
  $(key).oninput=e=>change(key,+e.target.value)
  $(key).ondblclick=()=>change(key,0)
}
const fingerFields=['amount','point','delay','duration']
for(const key of fingerFields){
  $(key).oninput=e=>{
    const x=+e.target.value
    change(key,timeScale[key]?timeFromSlider(key,x):key==='amount'?pressureFromSlider(x):x)
  }
  if(timeScale[key])$(key).onkeydown=e=>{
    const delta={ArrowRight:1,ArrowUp:1,ArrowLeft:-1,ArrowDown:-1}[e.key]
    if(!delta)return
    e.preventDefault()
    change(key,clamp(current()[key]+delta,...ranges[key]))
  }
  $(key).ondblclick=()=>change(key,home(key))
}
for(const button of $('nodes').children)button.onclick=()=>change('point',100/+button.dataset.node)
function touch(id,down){
  if(down)fingers.add(id)
  else if(!fingers.delete(id))return
  $('touch').setAttribute('aria-pressed',!!fingers.size)
  send({type:'patch',value:{touching:!!fingers.size}})
  if(showPreview)preview()
}
$('touch').onpointerdown=e=>{
  if(e.button!==0)return
  $('touch').setPointerCapture(e.pointerId)
  touch(e.pointerId,true)
}
$('touch').onlostpointercapture=e=>touch(e.pointerId,false)
$('touch').onkeydown=e=>{
  if(['Enter','Space'].includes(e.code)){e.preventDefault();e.stopPropagation();if(!e.repeat)touch(e.code,true)}
}
for(let i=5;i>=0;i--)$('follow').add(new Option('',i))
$('follow').onchange=()=>display()
let movingFinger=false
function pointAt(e){
  const r=$('wave').getBoundingClientRect()
  const point=100*(e.clientX-r.left)/r.width
  if(movingFinger){
    const snap=[25,100/3,50,200/3,75].find(v=>Math.abs(point-v)<1)
    change('point',snap??clamp(Math.round(point*10)/10,2,98))
  }else change('position',clamp(Math.round(point),3,48))
}
$('wave').onpointerdown=e=>{
  const r=$('wave').getBoundingClientRect()
  movingFinger=e.shiftKey||e.clientY>r.bottom-18&&Math.abs(e.clientX-r.left-r.width*shownValue('point')/100)<15
  $('wave').setPointerCapture(e.pointerId);pointAt(e)
}
$('wave').onpointermove=e=>{if($('wave').hasPointerCapture(e.pointerId))pointAt(e)}
let mine=[],storageIssue=''
try{mine=sounds.read(localStorage)}catch{storageIssue='My sounds could not be read. Check browser storage.'}
const catalog=()=>[...sounds.factory,...mine.map(patch=>({bank:userBank,patch,about:describePatch(patch)}))]
function lookup(name){
  const original=sounds.factory.find(s=>s.patch.name===name)
  if(original)return original
  const patch=mine.find(p=>p.name===name)
  if(patch)return {bank:userBank,patch,about:describePatch(patch)}
}
function describePatch(p){
  const moving=Object.values(p.mods).filter(m=>m.enabled&&m.amount).length
  return [p.material,p.source,p.path==='Off'?null:p.path,p.body==='Off'?null:p.body+' plate',
    p.damper==='Manual'?null:p.damper,moving?moving+' modulated':null].filter(Boolean).join(' · ')
}
const previous=[null,null]
let browsing,menuBank,saveMode
function loadSound(name){
  if(tourPatch)stop()
  const entry=lookup(name)
  if(!entry)return
  if(!previous[active]||isEdited(current()))previous[active]=current()
  slots[active]=structuredClone(entry.patch)
  backend.recall?.(current(),true)
  if(JSON.stringify(previous[active])===JSON.stringify(slots[active]))previous[active]=null
  apply()
}
function returnSound(){
  if(!previous[active])return
  slots[active]=previous[active]
  backend.recall?.(current())
  previous[active]=null
  apply()
}
function baseline(p){return lookup(p.name)?.patch||presets[0]}
function isEdited(p){
  const def=baseline(p)
  for(const key of Object.keys(def)){
    const a=def[key],b=p[key]
    if(key==='space'){
      if(a.room!==b?.room||Math.abs(a.amount-b.amount)>.0001)return true
    }else if(key==='mods'){
      if(JSON.stringify(a)!==JSON.stringify(b))return true
    }else if(typeof a==='number'&&typeof b==='number'){
      if(Math.abs(a-b)>.0001)return true
    }else if(a!==b)return true
  }
  return false
}
function switchSound(step){
  const menu=$('preset')
  loadSound(menu.options[(menu.selectedIndex+step+menu.length)%menu.length].value)
}
function showSound(){
  const p=current(),entry=lookup(p.name),bank=entry?.bank||userBank
  const menu=$('preset'),title=p.name+(isEdited(p)?' *':'')
  if(menuBank!==bank){
    menuBank=bank
    menu.replaceChildren()
    for(const item of catalog().filter(s=>s.bank===bank))menu.add(new Option(item.patch.name,item.patch.name))
    $('bankLabel').textContent=bank
  }
  if(menu.value!==p.name||menu.dataset.last!==p.name){
    menu.dataset.last=p.name
    for(const option of menu.options)if(option.textContent!==option.value)option.textContent=option.value
    menu.value=p.name
  }
  if(menu.selectedOptions[0]?.textContent!==title&&menu.selectedIndex>=0)menu.selectedOptions[0].textContent=title
  menu.title=entry?.about||''
  const old=tourPatch?null:previous[active]
  for(const id of ['returnSound','libReturn']){
    $(id).hidden=!old
    $(id).title=old?'Return to '+old.name:''
  }
  for(const b of $('trySounds').children)b.setAttribute('aria-pressed',b.textContent===p.name)
  $('libCurrent').textContent=(active?'B':'A')+'  ·  '+title
  $('deleteSound').hidden=entry?.bank!==userBank
  $('deleteSound').title='Delete '+p.name+' from My sounds'
  for(const b of $('soundList').children)if(b.value)b.setAttribute('aria-pressed',b.value===p.name)
}
function makeButton(parent,label,onClick){
  const b=document.createElement('button')
  b.textContent=label;b.onclick=onClick;parent.append(b)
  return b
}
function suggestions(){
  const loop=scores[+$('phrase').value][0]
  $('trySounds').replaceChildren()
  for(const name of loopSounds[loop]){
    const item=lookup(name)
    const b=makeButton($('trySounds'),name,()=>loadSound(name))
    b.setAttribute('aria-pressed',name===current().name)
    b.title=item.bank+' · '+item.about
  }
  $('libLoop').value=$('phrase').value
}
$('toggleTry').onclick=()=>{
  $('trySounds').hidden=!$('trySounds').hidden
  $('toggleTry').setAttribute('aria-expanded',!$('trySounds').hidden)
  remember()
}
$('returnSound').onclick=returnSound
$('libReturn').onclick=()=>{returnSound();listBank(lookup(current().name).bank)}
$('preset').onchange=()=>loadSound($('preset').value)
$('prev').onclick=()=>switchSound(-1)
$('next').onclick=()=>switchSound(1)
$('libPlay').onclick=()=>$('play').click()
$('libLoop').onchange=()=>{
  $('phrase').value=$('libLoop').value
  $('phrase').onchange()
}
$('banks').onclick=()=>{
  if(tourPatch)stop()
  $('library').showModal()
  listBank(lookup(current().name).bank)
}
$('closeLibrary').onclick=$('keepSound').onclick=()=>$('library').close()
function listBank(bank){
  browsing=bank
  $('searchSounds').value=''
  listSounds()
}
function listSounds(){
  const all=catalog(),q=$('searchSounds').value.trim().toLowerCase()
  const nav=$('bankList'),list=$('soundList')
  nav.replaceChildren();list.replaceChildren()
  const banks=[...new Set(sounds.factory.map(s=>s.bank)),userBank]
  for(const bank of banks){
    const b=makeButton(nav,bank,()=>listBank(bank))
    b.setAttribute('aria-current',!q&&bank===browsing)
    const count=document.createElement('span')
    count.textContent=all.filter(x=>x.bank===bank).length
    b.append(count)
  }
  const matches=all.filter(({patch,bank,about})=>q?
    [patch.name,bank,about,describePatch(patch)].join(' ').toLowerCase().includes(q):bank===browsing)
  for(const {patch,bank,about} of matches){
    const b=makeButton(list,'',()=>loadSound(patch.name))
    b.value=patch.name
    const name=document.createElement('strong')
    name.textContent=patch.name
    const detail=document.createElement('span')
    detail.textContent=about
    const tag=document.createElement('small')
    if(bank===sideDemo){
      const sweep=patch.mods.spacing
      tag.textContent=patch.upperBeats+' · '+(sweep?.mode?sweep.mode+' spread':sweep?'Sweep '+sweep.speed+' Hz':'Spacing '+patch.spacing+'%')
    }else tag.textContent=q?bank:patch.source+' · '+(patch.path==='Off'?patch.material:patch.path)
    b.append(name,tag,detail)
  }
  if(!matches.length)element('emptyList',list,q?'No matches. Try “wood” or “strike”.':'Save your current sound here, or import a bank file.')
  $('libInfo').textContent=storageIssue||(!q&&browsing===sideDemo?
    'Depth 200% · Try the Side modes phrase.':'Choose a sound to load it.')
  $('exportSounds').disabled=!mine.length
  showSound()
  list.scrollTop=0
  list.querySelector('[aria-pressed=true]')?.scrollIntoView({block:'nearest'})
}
$('searchSounds').oninput=listSounds
function savePrompt(mode){
  saveMode=mode
  const remove=mode==='delete',name=current().name
  $('saveTitle').textContent=remove?'Delete “'+name+'”?':'Save to My sounds'
  $('saveHint').textContent=remove?'The saved copy will be removed from this browser. Your current settings will stay in the editor.':
    'Saved in this browser. Export My sounds from Banks for a backup.'
  if(backend.bank)$('saveHint').textContent=remove?'Remove the saved copy from this instance. Your current settings will stay in the editor.':'Save your project to retain My sounds. Export from Banks for a backup.'
  $('soundName').hidden=remove
  $('soundName').required=!remove
  $('soundName').value=lookup(name).bank===userBank?name:''
  $('soundName').placeholder=('My '+name).slice(0,48)
  $('saveError').textContent=''
  saveLabel()
  $('saveDialog').showModal()
  if(!remove)$('soundName').select()
  else $('cancelSave').focus()
}
function saveLabel(){
  const update=mine.some(p=>sounds.sameName(p.name,current().name)&&sounds.sameName(p.name,$('soundName').value.trim()))
  $('confirmSave').textContent=saveMode==='delete'?'Delete':update?'Update existing':'Save new'
  $('confirmSave').classList.toggle('danger',saveMode==='delete')
}
$('soundName').oninput=saveLabel
$('saveSound').onclick=$('libSave').onclick=()=>savePrompt('save')
$('deleteSound').onclick=()=>savePrompt('delete')
$('cancelSave').onclick=()=>$('saveDialog').close()
function persist(next){
  if(storageIssue)throw Error(storageIssue)
  mine=sounds.write(localStorage,mine,next)
  menuBank=null
}
function saveMessage(error){
  return error instanceof DOMException?'Unable to save. Check browser storage and free space.':error.message
}
$('saveForm').onsubmit=e=>{
  e.preventDefault()
  const p=current()
  try{
    if(saveMode==='delete'){
      persist(mine.filter(x=>x.name!==p.name))
      // Detached working copies remain playable in either slot after deletion.
      for(const copy of [...slots,...previous])if(copy?.name===p.name)copy.name=presets[0].name
    }else{
      const patch=sounds.normalize({...p,name:$('soundName').value})
      const match=catalog().find(s=>sounds.sameName(s.patch.name,patch.name))
      if(match){
        if(match.bank!==userBank||match.patch.name!==p.name)throw Error('That name is taken. Choose another name.')
        patch.name=p.name
        persist(mine.map(x=>x.name===p.name?patch:x))
      }else persist([...mine,patch])
      slots[active]=patch
      previous[active]=null
    }
    $('saveDialog').close()
    refresh()
    if($('library').open)listBank(userBank)
  }catch(error){$('saveError').textContent=saveMessage(error)}
}
$('exportSounds').onclick=()=>{
  if(backend.bank)return backend.bank(sounds.encode(mine))
  const a=document.createElement('a')
  a.download='Six-String-Theory-My-sounds.json'
  a.href=URL.createObjectURL(new Blob([sounds.encode(mine)],{type:'application/json'}))
  a.click()
  setTimeout(()=>URL.revokeObjectURL(a.href),1000)
}
$('importSounds').onclick=()=>backend.bank?backend.bank():$('bankFile').click()
function importBankText(text){
  try{
    const incoming=sounds.decode(text)
    const before=mine.length
    persist(sounds.merge(mine,incoming))
    listBank(userBank)
    $('libInfo').textContent='Added '+(mine.length-before)+' to My sounds.'
  }catch(error){$('libInfo').textContent=error instanceof SyntaxError?'Invalid bank file.':saveMessage(error)}
}
$('bankFile').onchange=async e=>{
  const file=e.target.files[0]
  if(!file)return
  try{importBankText(await file.text())}
  catch(error){$('libInfo').textContent=saveMessage(error)}
  e.target.value=''
}
for(const [i,id] of ['a','b'].entries())$(id).onclick=()=>{if(tourPatch)stop();active=i;backend.recall?.(current());apply()}
$('copy').onclick=()=>{slots[1-active]=structuredClone(current());previous[1-active]=null;remember();$('status').textContent=active?'Copied B to A':'Copied A to B'}
$('volume').oninput=()=>send({type:'patch',value:{volume:+$('volume').value}})
function updateSpace(sendChange=true){
  const room=$('space').value,slider=$('spaceAmount')
  slider.disabled=room==='Dry'
  const label=slider.disabled?'Off':slider.value+'%'
  slider.nextElementSibling.textContent=label
  slider.setAttribute('aria-valuetext',label)
  if(sendChange)backend.space(room,+slider.value)
}
function showSpace({room,amount}){
  const slider=$('spaceAmount')
  slider.max=tourPatch?tour.spaceLimit:100
  slider.title=tourPatch?'Tour amount · Up to '+tour.spaceLimit+'% until the next section':'Room amount · Double-click to reset'
  $('space').value=room
  slider.value=amount
  // The audio clock applies section cues. Never re-send a late display update.
  updateSpace(false)
}
$('space').onchange=$('spaceAmount').oninput=()=>{updateSpace();remember()}
$('spaceAmount').ondblclick=()=>{$('spaceAmount').value=$('spaceAmount').defaultValue;updateSpace();remember()}
$('reference').onclick=()=>$('guide').showModal()
$('close').onclick=()=>$('guide').close()
function transport(){
  backend.transport?.(playing,!!tourPatch)
  $('libPlay').textContent=playing?'■ Stop':'▶ Play'
  $('play').textContent=playing?'■':'▶'
  $('play').setAttribute('aria-label',tourPatch?'Stop tour':playing?'Stop phrase':'Play phrase')
  $('phrase').hidden=$('suggestions').hidden=!!tourPatch
  $('tourName').hidden=$('tourStrip').hidden=!tourPatch
  $('copy').disabled=$('saveSound').disabled=!!tourPatch
  const [,bpm,bars]=scores[+$('phrase').value]
  if(tourPatch)showTourTime(tourTime.seconds(tourIndex*32))
  else{
    $('tempo').textContent=bpm+' BPM · '+bars+' bars'
    $('bar').textContent=backend.loopBar?.(scores[+$('phrase').value],0)??'Bar 1'
  }
}
function showTourTime(elapsed){
  const {bar,bpm}=tourTime.position(elapsed)
  put($('tempo'),bpm+' BPM · '+tour.bars+' bars')
  put($('bar'),'Bar '+bar)
}
$('tourName').textContent=tour.name
tour.sections.forEach(([title,sound],i)=>
  $('tourPart').add(new Option(String(i*4+1).padStart(2,'0')+' · '+title+' / '+sound,i)))
function showSection(i){
  beforeTourSpace??=readSpace()
  tourIndex=i
  tourPatch=sectionPatch(i,structuredClone(lookup(tour.sections[i][1]).patch))
  backend.section?.(tourPatch)
  showSpace(tour.sections[i][3])
  $('tourPart').value=i
  if(tour.listen){
    const [genre,cue]=tour.listen[i]
    $('tourPart').title=genre+' · '+cue
    $('tourPart').setAttribute('aria-description',$('tourPart').title)
  }
  $('tourPrev').disabled=i===0
  $('tourNext').disabled=i===tour.sections.length-1
  $('tourNextSound').textContent=tour.sections[i+1]?'Next · '+tour.sections[i+1][1]:'Final section'
  refresh()
}
function startTour(part){
  showPreview=false;playing=true;selected=-1
  showSection(part);transport()
  send({type:'start',part,run:++run})
}
function leaveTour(){
  if(!tourPatch)return
  tourPatch=null;tourIndex=-1
  backend.section?.(null)
  showSpace(beforeTourSpace)
  beforeTourSpace=null
  refresh()
}
$('playTour').onclick=()=>startTour(0)
$('tourPart').onchange=e=>startTour(+e.target.value)
$('tourPrev').onclick=()=>startTour(tourIndex-1)
$('tourNext').onclick=()=>startTour(tourIndex+1)
$('tourKeep').onclick=()=>{
  const kept=tourPatch
  stop()
  previous[active]=slots[active];slots[active]=kept;backend.recall?.(kept);apply()
}
function start(){
  showPreview=false;playing=true;selected=-1;transport()
  send({type:'start',index:+$('phrase').value,run:++run})
}
function stop(mute=false){
  showCue(null);playing=false;showPreview=true;selected=-1
  send({type:'stop',mute})
  if(tourPatch){leaveTour();send({type:'patch',value:livePatch()})}
  transport();preview()
}
$('play').onclick=()=>playing?stop():start()
$('stop').onclick=muteAll
$('phrase').onchange=()=>{suggestions();remember();if(playing)start();else{stop()}}
function trigger(id,pitch,pin,velocity=.9,stamp){
  showPreview=false;selected=-1
  send({type:'on',stamp,notes:[{pitch,id,pin,velocity}]})
}
const release=id=>send({type:'off',id})
const keymap='awsedftgyhujk'
const held=new Set()
document.addEventListener('keydown',e=>{
  if(e.repeat||e.altKey||e.metaKey||e.ctrlKey||$('guide').open||$('theory').open||$('saveDialog').open||e.target===$('searchSounds'))return
  if(e.code==='Space'&&e.target.matches('button')&&($('library').open||e.target.closest('#tourStrip,#playTour,#pitchPanel,#pitchToggle,#quality,#outputStage')))return
  if(e.code==='KeyZ'){e.preventDefault();touch(e.code,true);return}
  if(e.code==='Space'&&!e.target.matches('select')){e.preventDefault();$('play').click();return}
  const k=keymap.indexOf(e.key.toLowerCase())
  if(k<0||e.key.length!==1)return
  e.preventDefault()
  held.add(e.code);trigger(e.code,48+k,null,.9,e.timeStamp)
})
document.addEventListener('keyup',e=>{touch(e.code,false);if(held.delete(e.code))release(e.code)})
window.addEventListener('blur',()=>{held.forEach(release);held.clear();for(const id of fingers)touch(id,false)})
function midiNotice(text){
  $('midiNotice').hidden=!text
  put($('midiNotice'),text)
}
$('midi').onclick=async()=>{
  const enable=$('midi')
  enable.disabled=true
  midiNotice('')
  try{
    if(!navigator.requestMIDIAccess)throw Error('MIDI requires a compatible browser')
    const midi=await navigator.requestMIDIAccess({sysex:false})
    const menu=document.createElement('select')
    menu.id='input';menu.setAttribute('aria-label','MIDI input')
    let port
    function devices(){
      const last=menu.value
      menu.replaceChildren(new Option('MIDI off',''))
      for(const input of midi.inputs.values())menu.add(new Option(input.name,input.id))
      if(port&&!midi.inputs.has(last)){port.onmidimessage=null;port=null;muteAll()}
      menu.value=port?last:''
      midiNotice(midi.inputs.size?'':'Connect a MIDI keyboard')
    }
    menu.onchange=()=>{
      if(port)port.onmidimessage=null
      muteAll()
      port=midi.inputs.get(menu.value)
      if(port)port.onmidimessage=({data,timeStamp})=>performanceEvent(midiPerformance(data,timeStamp,mpe))
    }
    midi.onstatechange=devices;devices()
    const label=document.createElement('label')
    label.htmlFor='input';label.textContent='Device'
    enable.replaceWith(label,menu)
  }catch(e){enable.disabled=false;midiNotice(e.message)}
}

const macros=[
  ['Force','force',0,120,'Energy of the next contact',[['Edge hardness','edge',0,100,1],['Fret pressure','pressure',0,100,1]]],
  ['Position','position',3,48,'Contact point measured from the bridge',[['Stiffness','stiffness',0,100,1],['Intonation','intonation',0,100,1]]],
  ['Ring','ring',0,100,'Time for the fundamental to decay by 60 dB',[['Upper loss','loss',0,100,1],['Ring','ring',0,100,1]]],
  ['Feed','feed',0,100,'Energy returned to vibrating partials',[['Harmonic focus','focus',1,8,.1],['Swell level','swell',1,100,1],['Build speed','build',.5,4,.1],['Feed','feed',0,100,1]]],
  ['Side modes','sideModes',0,200,'Amount sets beat depth. Spacing sets beat speed.',[['Amount','sideModes',0,200,1],['Spacing','spacing',10,200,1]]]
]
function home(key){return baseline(current())[key]}
const {ranges,modValue,mountX,Instrument,spreadKeys,patterns,spreadValue}=sixStringModel()
const plateKeys=['substance','size','thickness','spread','coupling','bodyMix']
const plateLabel=(key,v)=>key==='size'?v.toFixed(1)+' cm':key==='thickness'?v.toFixed(1)+' mm':
  key==='substance'?({0:'Wood',50:'Plastic',100:'Metal'}[v]||Math.round(v)+'%'):Math.round(v)+'%'
$('body').onchange=e=>change('body',e.target.value)
for(const b of $('materials').children)b.onclick=()=>{
  if(current().body==='Off')current().body='Shared'
  change('substance',+b.dataset.material)
}
for(const key of plateKeys){
  $(key).oninput=e=>change(key,+e.target.value)
  $(key).ondblclick=()=>change(key,home(key))
}
function spreadMounts(e){
  const r=$('mounts').getBoundingClientRect()
  change('spread',clamp(Math.round(Math.abs((e.clientX-r.left)/r.width-.47)*100/.42),0,100))
}
$('mounts').onpointerdown=e=>{
  if(e.button!==0)return
  $('mounts').setPointerCapture(e.pointerId)
  spreadMounts(e)
}
$('mounts').onpointermove=e=>{if($('mounts').hasPointerCapture(e.pointerId))spreadMounts(e)}
const panel=$('modPanel')
let modKey=null,modButton=null
const modNames={volume:'Output',balance:'Force balance',gap:'Per string',amount:'Damper pressure',
  point:'Damper point',pressure:'Fret pressure',position:'Pick position',swell:'Swell level',substance:'Plate material'}
const defaultMod={enabled:false,amount:10,speed:.5}
function setMod(values){
  const p=current()
  // Immutable edits keep A/B copies and the original preset independent.
  const mod={...defaultMod,...p.mods[modKey],...values}
  if(mod.mode==='LFO')delete mod.mode
  p.mods={...p.mods,[modKey]:mod}
  apply()
}
function closeMod(){
  if(modButton)modButton.setAttribute('aria-expanded','false')
  modButton=modKey=null
  panel.hidden=true
}
// One drawing for the source switch and every collapsed control.
// Shapes follow the physical strings from bass to treble.
const sourcePaths={LFO:'M1 7C4 -1 7 -1 10 7S16 15 19 7'}
for(const [mode,offsets] of Object.entries(patterns))
  sourcePaths[mode]=offsets.map((v,i)=>'M'+(2+3.2*i)+' 13V'+(6-5*v)).join('')
function sourceIcon(b,m){
  const mode=Object.hasOwn(patterns,m?.mode)?m.mode:'LFO'
  if(b.dataset.source===mode)return
  b.dataset.source=mode
  b.innerHTML='<svg viewBox="0 0 20 14" aria-hidden="true"><path d="'+sourcePaths[mode]+'"/></svg>'
  const name=mode==='LFO'?'LFO':'Spread · '+mode
  if(b.id==='modSource'){
    const hint=mode==='LFO'?'Switch to string spread':'Switch to LFO'
    b.title=name+' · '+hint
    b.setAttribute('aria-label',b.title)
  }else{
    b.title=b.getAttribute('aria-label')+' · '+name
    b.setAttribute('aria-description',name)
  }
}
function attachMod(anchor,key,name,section){
  const b=document.createElement('button')
  const label=modNames[key]||name
  b.className='modButton'
  b.dataset.key=key
  b.title='Modulate '+label
  b.setAttribute('aria-label',b.title)
  b.setAttribute('aria-controls','modPanel')
  b.setAttribute('aria-expanded','false')
  sourceIcon(b,current().mods[key])
  anchor.after(b)
  b.onclick=()=>{
    if(modButton===b){closeMod();return}
    closeMod()
    modKey=key;modButton=b
    section.after(panel)
    $('modName').textContent=label
    b.setAttribute('aria-expanded','true')
    panel.hidden=false
    if(!current().mods[key])setMod({enabled:true})
    else refreshMods()
  }
}
function refreshMods(){
  const mods=current().mods
  for(const b of document.querySelectorAll('.modButton')){
    const m=mods[b.dataset.key]
    b.classList.toggle('running',!!m?.enabled&&m.amount>0)
    sourceIcon(b,m)
  }
  if(!modButton)return
  if(!modButton.isConnected||modButton.closest('[hidden]')){closeMod();return}
  const m=mods[modKey]||defaultMod
  const spatial=Object.hasOwn(patterns,m.mode)
  $('modSource').hidden=!spreadKeys.includes(modKey)
  sourceIcon($('modSource'),m)
  $('modSpeed').hidden=$('modMeter').hidden=spatial
  $('modPatterns').hidden=$('modStrings').hidden=!spatial
  for(const b of $('modPatterns').children)b.setAttribute('aria-pressed',b.textContent===m.mode)
  if(spatial){
    const base=current()[modKey]
    for(const [i,cell] of Array.from($('modStrings').children).entries()){
      const v=m.enabled?spreadValue(modKey,base,m,i):base
      const text=['delay','duration'].includes(modKey)?Math.round(v)+'ms':format(modKey,+v.toFixed(1))
      cell.lastElementChild.textContent=text
      cell.style.setProperty('--level',100*(v-ranges[modKey][0])/(ranges[modKey][1]-ranges[modKey][0])+'%')
    }
  }
  $('modOn').setAttribute('aria-pressed',m.enabled)
  $('modOn').textContent=m.enabled?'On':'Off'
  $('modDepth').value=m.amount
  $('modDepth').nextElementSibling.textContent=m.amount+'%'
  $('modRate').value=Math.log(m.speed/.02)/Math.log(500)*1000
  const rate=m.speed.toFixed(2)+' Hz'
  $('modRate').nextElementSibling.textContent=rate
  $('modRate').setAttribute('aria-valuetext',rate)
}
const lastPattern={}
$('modSource').onclick=()=>{
  const m=current().mods[modKey]||defaultMod
  const spatial=Object.hasOwn(patterns,m.mode)
  if(spatial)lastPattern[modKey]=m.mode
  setMod({mode:spatial?'LFO':lastPattern[modKey]||'Straight',enabled:true})
}
for(const b of $('modPatterns').children)b.onclick=()=>setMod({mode:b.textContent,enabled:true})
$('modOn').onclick=()=>setMod({enabled:!current().mods[modKey]?.enabled})
$('modDepth').oninput=e=>setMod({amount:+e.target.value,enabled:true})
$('modRate').oninput=e=>setMod({speed:Math.round(2*500**(+e.target.value/1000))/100})
$('modClose').onclick=()=>{modButton?.focus();closeMod()}
for(const input of document.querySelectorAll('main input[type=range]')){
  if(panel.contains(input)||input.closest('footer'))continue
  const key=input.id==='swellMain'?'swell':input.id
  if(!Object.hasOwn(ranges,key))continue // Room amount belongs to the output stage.
  const anchor=key==='volume'?input.parentElement:document.querySelector('output[for="'+input.id+'"]')
  attachMod(anchor,key,input.labels[0].textContent,input.closest('.model')||input.closest('section'))
}
function shownValue(key){
  const p=current(),m=p.mods[key]
  const base=key==='volume'?+$('volume').value:p[key]
  if(!m?.enabled||!m.amount)return base
  if(Object.hasOwn(patterns,m.mode)){
    if(selected<0)return base
    if(key==='point'&&!showPreview&&view.strings[selected])return view.strings[selected].damperPoint
    return spreadValue(key,base,m,selected)
  }
  if(!showPreview)return view.modulation[key]??base
  return modValue(key,base,m.amount,Math.sin(performance.now()*.002*Math.PI*m.speed))
}
function showModValue(){
  if(!modKey||$('modMeter').hidden)return
  const key=modKey,value=shownValue(key),[lo,hi]=ranges[key]
  const text=plateKeys.includes(key)?plateLabel(key,value):['duration','delay','gap'].includes(key)?Math.round(value)+' ms':
    key==='pan'?panLabel(Math.round(value)):format(key,+value.toFixed(1))
  if($('modNow').textContent!==text)$('modNow').textContent=text
  panel.style.setProperty('--progress',100*(value-lo)/(hi-lo)+'%')
}
const fine=[]
function details(index){
  open=index
  $('details').hidden=index<0
  $('dampRow').hidden=macros[index]?.[1]!=='feed'
  $('bypassSide').hidden=macros[index]?.[1]!=='sideModes'
  $('beatRow').hidden=$('bypassSide').hidden
  $('fields').replaceChildren()
  fine.length=0
  if(open>=0){
    const [name,,,,description,fields]=macros[open]
    $('detailTitle').textContent=name+' detail';$('explain').textContent=description
    for(const [label,key,min,max,step] of fields){
      const field=document.createElement('div')
      field.className='row'
      field.innerHTML='<label for="'+key+'">'+label+'</label><input type="range" id="'+key+'" min="'+min+'" max="'+max+'" step="'+step+'"><output for="'+key+'"></output>'
      $('fields').append(field)
      $(key).oninput=()=>change(key,+$(key).value)
      $(key).ondblclick=()=>change(key,home(key))
      fine.push({key,value:field.lastElementChild})
      attachMod(field.lastElementChild,key,label,$('details'))
    }
  }
  refresh()
}
$('bypassSide').onclick=()=>change('bypassSide',!current().bypassSide)
for(const button of $('upperBeats').children)
  button.onclick=()=>change('upperBeats',button.textContent)
$('reset').onclick=()=>{
  const [,key,,,,fields]=macros[open]
  const mods={...current().mods}
  for(const item of [key,...fields.map(x=>x[1])]){
    current()[item]=home(item)
    if(home('mods')[item])mods[item]=home('mods')[item]
    else delete mods[item]
  }
  current().mods=mods
  if(key==='feed'){current().path=home('path');current().damping=home('damping')}
  if(key==='sideModes'){
    current().bypassSide=home('bypassSide')
    current().upperBeats=home('upperBeats')
  }
  current().material=Object.keys(materials).find(x=>Object.keys(materials[x]).every(k=>current()[k]===materials[x][k]))||'Custom'
  apply()
}
// Small phosphor displays. Read the same snapshots as Motion, without
// requesting more updates from the audio thread. Bake the soft halos once.
function dialLight(face,tint){
  const screen=document.createElement('canvas')
  const pixels=window.pluginBackend?200:120
  screen.width=screen.height=pixels
  screen.setAttribute('aria-hidden','true')
  if(window.pluginBackend){
    // Keep the radial dial face and rim out of the frequently repainted layer.
    const backdrop=document.createElement('span')
    backdrop.className='dialBackdrop'
    face.append(backdrop)
  }
  face.append(screen)
  const g=screen.getContext('2d')
  g.setTransform(pixels/100,0,0,pixels/100,pixels/2,pixels/2)
  if(window.pluginBackend){g.beginPath();g.arc(0,0,50,0,2*Math.PI);g.clip()}
  g.lineCap=g.lineJoin='round'
  g.globalCompositeOperation='lighter'
  const halo=document.createElement('canvas')
  halo.width=halo.height=96
  const h=halo.getContext('2d'),fade=h.createRadialGradient(48,48,0,48,48,48)
  fade.addColorStop(0,tint)
  fade.addColorStop(.26,tint+'82')
  fade.addColorStop(.64,tint+'24')
  fade.addColorStop(1,tint+'00')
  h.fillStyle=fade;h.fillRect(0,0,96,96)
  function glow(x,y,r,alpha){
    g.globalAlpha=Math.min(1,alpha)
    g.drawImage(halo,x-r,y-r,2*r,2*r)
  }
  function stroke(alpha,width=2){
    g.strokeStyle=tint
    const phosphor=!!window.pluginBackend
    if(phosphor)alpha=Math.min(1,.1+Math.sqrt(alpha)*.93)
    g.globalAlpha=(phosphor?.12:.17)*alpha;g.lineWidth=width*3;g.stroke()
    g.globalAlpha=alpha;g.lineWidth=width;g.stroke()
    // A fine hot core keeps the small traces distinct at Retina scale.
    if(phosphor){
      g.strokeStyle='#fff'
      g.globalAlpha=.38*alpha*alpha;g.lineWidth=width*.4;g.stroke()
    }
  }
  function clear(){g.clearRect(-50,-50,100,100)}
  return {g,glow,stroke,clear}
}
const tints={force:'#ff7637',position:'#ffbe57',ring:'#52edcb',feed:'#39cdfb',sideModes:'#b184ff'}
const lights={}
const dials=macros.map(([name,key,min,max],i)=>{
  const panel=document.createElement('div')
  panel.className='macro'
  const point=(r,a)=>[60+r*Math.sin(a*Math.PI/180),60-r*Math.cos(a*Math.PI/180)].join(',')
  const ticks=Array.from({length:41},(_,i)=>{
    const a=-135+i*6.75
    if(key==='sideModes'&&i===20)return '<path d="M60 1 V10" stroke="#c2a8ff" stroke-width="3"/>'
    return '<path d="M'+point(i%5?54:51,a)+' L'+point(57,a)+'" stroke="'+(i%5?'#75817f':'#dde5de')+'"/>'
  }).join('')
  const arc='M'+point(46,-135)+' A46 46 0 1 1 '+point(46,135)
  panel.innerHTML='<strong>'+name+'</strong><div class="dial" role="slider" tabindex="0" aria-label="'+name+'" aria-valuemin="'+min+'" aria-valuemax="'+max+'"><svg viewBox="0 0 120 120" fill="none">'+ticks+'<g stroke-width="4" stroke-linecap="round"><path stroke="#11191b" d="'+arc+'"/><path pathLength="100" stroke="#ffad60" d="'+arc+'"/></g></svg><i></i></div><output></output><button aria-label="'+name+' details"></button>'
  $('dials').append(panel)
  const dial=panel.querySelector('.dial'),button=panel.querySelector('button')
  const scaleMarks=dial.querySelectorAll('svg > path')
  let illuminated=-1
  lights[key]=dialLight(dial.querySelector('i'),tints[key])
  const actions=element('row macroActions',panel)
  actions.append(button)
  attachMod(button,key,name,$('dials'))
  if(key==='sideModes')dial.title='Violet tick = 100% · Turn past it for deeper beating'
  const turn=v=>change(key,clamp(Math.round(v),min,max))
  bindDialDrag(dial,min,max,()=>current()[key],turn)
  dial.ondblclick=()=>change(key,home(key))
  dial.onkeydown=e=>{
    const delta={ArrowUp:1,ArrowRight:1,ArrowLeft:-1,ArrowDown:-1,Home:min-max,End:max-min}
    if(Object.hasOwn(delta,e.key)){e.preventDefault();turn(current()[key]+delta[e.key])}
  }
  button.onclick=()=>details(open===i?-1:i)
  return p=>{
    const fraction=(p[key]-min)/(max-min)
    if(backend.panelScale){
      const target=Math.round(clamp(fraction,0,1)*(scaleMarks.length-1))
      while(illuminated<target)scaleMarks[++illuminated].classList.add('illuminated')
      while(illuminated>target)scaleMarks[illuminated--].classList.remove('illuminated')
    }
    dial.style.setProperty('--angle',270*fraction-135+'deg')
    dial.setAttribute('aria-valuenow',p[key])
    dial.setAttribute('aria-valuetext',format(key,p[key]))
    panel.querySelector('g path:last-child').setAttribute('stroke-dasharray',100*fraction+' 101')
    const bypassed=key==='sideModes'&&p.bypassSide
    panel.classList.toggle('bypassed',bypassed)
    panel.querySelector('output').textContent=bypassed?'Bypass':format(key,p[key])
    button.textContent=open===i?'Hide −':'Fine tune +'
    button.setAttribute('aria-expanded',open===i)
  }
})
function refresh(){
  const p=current()
  lightsDirty=true
  remember()
  for(const button of $('octave').children)button.setAttribute('aria-pressed',p.octave===+button.dataset.octave)
  refreshPitch(p)
  $('body').value=p.body
  $('plateFields').hidden=$('mounts').hidden=$('bodyHz').hidden=p.body==='Off'
  for(const b of $('materials').children)b.setAttribute('aria-pressed',p.body!=='Off'&&p.substance===+b.dataset.material)
  for(const key of plateKeys){
    const label=plateLabel(key,p[key])
    $(key).value=p[key]
    $(key).nextElementSibling.textContent=label
    $(key).setAttribute('aria-valuetext',label)
  }
  $('pickMode').value=p.gather?'Strum':'Manual'
  $('strumOptions').hidden=!p.gather
  for(const button of $('gather').children)button.setAttribute('aria-pressed',+button.dataset.ms===p.gather)
  $('strumStart').value=p.timing
  $('stroke').value=p.stroke
  $('balance').value=p.balance
  const accent=p.balance?(p.balance<0?'Down ':'Up ')+Math.abs(p.balance)+'%':'Even'
  $('accent').textContent=accent
  $('balance').setAttribute('aria-valuetext',accent)
  $('gap').value=p.gap
  $('gap').nextElementSibling.textContent=p.gap+' ms'
  for(const k of ['source','material','path','damping','damper'])$(k).value=p[k]
  $('swellMain').value=p.swell
  $('swellValue').textContent=p.path==='Feedback'?p.swell+'%':'Off'
  $('swellRow').classList.toggle('inactive',p.path!=='Feedback')
  for(const key of stereoKeys){
    const control=$(key)
    const label=key==='pan'?panLabel(p.pan):p.width+'%'
    control.value=p[key]
    control.nextElementSibling.textContent=label
    control.setAttribute('aria-valuetext',label)
  }
  for(const k of fingerFields){
    $(k).value=timeScale[k]?sliderFromTime(k,p[k]):k==='amount'?sliderFromPressure(p[k]):p[k]
    const label=timeScale[k]?p[k]+' ms':Number(p[k].toFixed(1))+'%'
    $(k).setAttribute('aria-valuetext',label)
    $(k).nextElementSibling.textContent=label
  }
  for(const button of $('nodes').children)button.setAttribute('aria-pressed',p.point===100/+button.dataset.node)
  $('timing').hidden=p.damper==='Manual'
  $('duration').parentElement.hidden=p.damper!=='Timed touch'
  $('timingHint').textContent={'Hold':'Stays down after the delay.','Timed touch':'Lifts after the duration.','Full stop':'Stops all harmonics and feedback after the delay.'}[p.damper]||''
  showSound()
  $('a').setAttribute('aria-pressed',!tourPatch&&active===0)
  $('b').setAttribute('aria-pressed',!tourPatch&&active===1)
  $('bypassSide').setAttribute('aria-pressed',p.bypassSide)
  for(const button of $('upperBeats').children)
    button.setAttribute('aria-pressed',button.textContent===p.upperBeats)
  $('showSides').disabled=p.bypassSide||!(p.sideModes||p.mods.sideModes?.enabled&&p.mods.sideModes.amount)
  $('copy').textContent=active?'B → A':'A → B'
  dials.forEach(f=>f(p))
  refreshMods()
  for(const {key,value} of fine){$(key).value=p[key];value.textContent=format(key,p[key])}
  if(macros[open]?.[1]==='feed'){
    const feedback=p.path==='Feedback'
    $('explain').textContent=feedback?'Swell level sets the target. Build speed sets the rise.':'Moving Swell level or Build speed selects Feedback.'
    $('dampHint').textContent={
      'Normal':'Short release after each note.',
      'Held only':'Quick mute on release. Held open strings can ring.',
      'Fretted only':'Quick mute on release. Excludes open strings, including the lowest note.'
    }[p.damping]
  }
}

// Draw from mapper snapshots. Nothing here assigns a pitch to a string.
let columns=0
const rows=[]
function element(cls,parent,text=''){
  const node=document.createElement('div');node.className=cls;node.textContent=text;parent.append(node);return node
}
function buildBoard(size){
  columns=size
  const board=$('board')
  board.replaceChildren();element('',board)
  const labels=element('fretLabels',board)
  element('',board)
  const scale=element('panScale',board)
  for(const label of ['L','C','R'])element('',scale,label)
  const centre=f=>(100*(f+.5)/size)+'%'
  for(let f=0;f<size;f++){
    if(size>13&&f%2&&f!==1)continue
    const label=document.createElement('span')
    label.textContent=f;label.style.left=centre(f);labels.append(label)
  }
  for(let i=5;i>=0;i--){
    const label=element('tune',board)
    const track=element('track',board)
    track.style.setProperty('--gauge',(1+(5-i)*.32)+'px')
    const info=element('readout',board)
    const lane=element('panLane',board)
    const dot=element('panDot',lane)
    for(let j=1;j<size;j++){
      const line=document.createElement('i')
      if(j===1)line.className='nut'
      line.style.left=100*j/size+'%'
      track.append(line)
      if((i===3&&[3,5,7,9,15,17,19,21].includes(j))||([12,24].includes(j)&&[1,4].includes(i))){
        const dot=element('dot',track);dot.style.left=centre(j)
      }
    }
    const mark=element('mark',track)
    track.onpointerdown=e=>{
      if(e.button!==0)return
      const rect=track.getBoundingClientRect()
      const fret=clamp(Math.floor((e.clientX-rect.left)/rect.width*size),0,size-1)
      track.setPointerCapture(e.pointerId)
      trigger('tap'+e.pointerId,view.writtenOpen[i]+fret,i)
    }
    track.onlostpointercapture=e=>release('tap'+e.pointerId)
    rows[i]={track,label,info,mark,lane,dot}
  }
}
function put(el,text){if(el.textContent!==text)el.textContent=text}
function display(){
  const {strings,open:roots,position,running,progress}=view
  const count=strings.filter(a=>a?.held).length
  const follow=+$('follow').value
  const size=strings.some(a=>a?.fret>12)?25:13
  if(size!==columns)buildBoard(size)
  for(let i=0;i<6;i++){
    const a=strings[i],{label,track,info,mark,lane,dot}=rows[i]
    track.classList.toggle('followed',i===follow)
    const option=$('follow').options[6-i]
    if(option.text!==note(roots[i]))option.text=note(roots[i])
    put(label,note(roots[i]))
    const cents=Math.round((a?.shift||0)*100)
    info.classList.toggle('bending',!!cents)
    put(info,cents?(cents>0?'+':'')+cents+'¢':a?note(a.pitch)+' · '+a.fret:'-')
    const hot=a&&!showPreview&&a.age<.15
    const colour=hot?'#ffad60':a?'#87e1ca':'#607072'
    dot.style.left=(50+50*view.pans[i])+'%'
    dot.style.backgroundColor=colour
    lane.title=label.textContent+' · '+panLabel(Math.round(view.pans[i]*100))
    track.style.setProperty('--wire',colour)
    backend.stringLight?.(track,showPreview?null:a)
    info.style.color=cents?'':colour
    mark.hidden=!a
    if(a){
      mark.classList.toggle('hot',hot)
      mark.style.opacity=a.held?'1':String(clamp(a.level*2,0,.45))
      mark.style.left=100*(a.fret+.5)/size+'%'
      put(mark,note(a.pitch))
    }
  }
  selected=-1
  for(let i=0;i<6;i++)if(strings[i]&&(!strings[selected]||strings[i].held>strings[selected].held||
    strings[i].held===strings[selected].held&&strings[i].serial>strings[selected].serial))selected=i
  if(follow>=0)selected=follow
  const a=strings[selected]
  put($('beatReadout'),a?.fastestBeat?'Fastest pair  '+a.fastestBeat.toFixed(1)+' Hz':'No active pair')
  put($('mapping'),showPreview?'PREVIEW':running?'PLAYING':'LIVE')
  put($('lastNote'),a?note(a.pitch)+' → '+note(roots[selected])+' string · fret '+a.fret:follow>=0?note(roots[follow])+' · resting':'')
  put($('allocation'),count+' / 6 strings'+(view.dropped?' · '+view.dropped+' unassigned':''))
  const group=view.strum
  put($('caught'),!current().gather?'Direct':showPreview||!group?'Ready':
    group.count+' key'+(group.count===1?'':'s')+' · '+Number(group.span.toFixed(1))+' ms')
  put($('hand'),'Hand position '+position.toFixed(1)+' · Click any fret to play')
  const [title,,bars]=scores[+$('phrase').value]
  const status=backend.status?.(title,running&&!showPreview)??(tourPatch?tour.name+' · '+tourPatch.name:
    showPreview?'Ready · Press Play to audition':running?'Playing · '+title:count?'Live input':'Ready')
  put($('status'),status)
  if($('status').title!==status)$('status').title=status
  if(tourPatch)showTourTime(view.elapsed)
  else put($('bar'),backend.loopBar?.(scores[+$('phrase').value],progress)??'Bar '+(1+Math.floor(progress*bars)))
  document.querySelector('.progress i').style.width=progress*100+'%'
  put($('scopeTag'),a?note(a.pitch)+' · '+a.attack:'Idle')
  $('finger').classList.toggle('engaged',!!a&&(a.contact>.01||a.stopped))
  put($('motionReadout'),a&&a.feed>.01?'Focus '+a.focus.toFixed(1)+'×':'')
  put($('dominant'),a&&a.level>.001?'Peak '+(1+a.levels.indexOf(Math.max(...a.levels)))+'×':'')
}
function canvas(id){
  const el=$(id),scale=(window.devicePixelRatio||1)*(backend.panelScale?.()??1)
  const w=el.clientWidth,h=el.clientHeight
  if(el.width!==Math.round(w*scale)||el.height!==Math.round(h*scale)){
    el.width=Math.round(w*scale);el.height=Math.round(h*scale)
  }
  const g=el.getContext('2d')
  g.setTransform(scale,0,0,scale,0,0);g.clearRect(0,0,w,h)
  return {g,w,h}
}
let showSides=true,inspect=-1,lastFrame=0,traceSerial=-1
const drift=new Float64Array(13),sideMotion=new Float64Array(13)
const motion=new Float64Array(16)
let waveWidth=0,shapes,lastDraw=0
function prepareWave(w){
  if(w===waveWidth)return
  waveWidth=w
  shapes=new Float64Array((w+1)*16)
  for(let i=0;i<=w;i++)for(let k=1;k<=16;k++)shapes[i*16+k-1]=Math.sin(k*i*Math.PI/w)
}
$('showSides').onclick=()=>{
  showSides=!showSides
  $('showSides').setAttribute('aria-pressed',showSides)
}
$('spectrum').onpointermove=e=>{
  const r=e.currentTarget.getBoundingClientRect()
  inspect=clamp(Math.floor(16*(e.clientX-r.left)/r.width),0,15)
}
$('spectrum').onpointerleave=()=>{inspect=-1}
function drawPlate(){
  if(current().body==='Off')return
  const plate=view.plate
  const label=plate?Math.round(plate.low)+' Hz':'—'
  if($('bodyHz').textContent!==label)$('bodyHz').textContent=label
  const {g,w,h}=canvas('mounts')
  const spread=showPreview?shownValue('spread'):plate?.spread??current().spread
  const shared=current().body==='Shared'
  for(let i=0;i<6;i++){
    const y=shared?h/2:2+(h-4)*(i+.5)/6
    if(!shared||!i){
      g.fillStyle='#485653'
      g.fillRect(0,y-.5,w,1)
    }
    const x=w*mountX(i,spread)
    const level=Math.min(1,Math.sqrt(plate?.levels[i]||0)*2)
    g.fillStyle='rgba(157,199,241,'+(.42*level)+')'
    g.beginPath();g.arc(x,y,2+level*10,0,Math.PI*2);g.fill()
    g.fillStyle=view.strings[i]?.held?'#b5d7ff':'#98b5ae'
    g.beginPath();g.arc(x,y,shared?3.5:2.1,0,Math.PI*2);g.fill()
  }
}
const stillLights=matchMedia('(prefers-reduced-motion: reduce)')
let lastLightDraw=-Infinity,lightsDirty=true,lightPhase=0,feedPhase=0,beatPhase=0
function drawDialLights(time){
  const p=current(),quiet=showPreview||stillLights.matches||!view.strings.some(a=>a)
  if(quiet&&!lightsDirty)return
  if(time-lastLightDraw<(economy?80:32))return
  const dt=Math.min(.1,(time-lastLightDraw)/1000)
  lastLightDraw=time
  lightsDirty=!quiet
  const tau=2*Math.PI,voices=view.strings
  let level=0,drive=0,pair=0,hz=0,impact=0
  for(const a of voices)if(a&&!quiet){
    level=Math.max(level,a.level)
    drive=Math.max(drive,a.feed)
    for(let j=0;j<a.sides.length;j++)if(a.sides[j]>pair){
      pair=a.sides[j];hz=a.beatHz[j]
    }
  }
  const energy=Math.tanh(4*level)
  if(quiet){lightPhase=0;feedPhase=0;beatPhase=0}
  else{
    lightPhase=(lightPhase+dt*3)%tau
    feedPhase=drive?(feedPhase+dt*drive*3)%tau:0
    beatPhase=pair>1e-6&&!p.bypassSide?(beatPhase+dt*tau*hz/20)%tau:0
  }
  const t=lightPhase
  const force=lights.force,pos=lights.position
  force.clear()
  // One filament and one contact per physical string. Bass is at the bottom.
  for(let i=0;i<6;i++){
    const a=quiet?null:voices[i],hit=a?Math.tanh(a.force)*Math.exp(-6*a.age):0
    impact=Math.max(impact,hit)
    const angle=i*tau/6-.37,dx=Math.cos(angle),dy=Math.sin(angle)
    const r=17+21*p.force/120+7*hit
    const bend=4+7*hit*Math.sin(3*t+i*5)
    const g=force.g
    g.beginPath();g.moveTo(0,0)
    g.lineTo(dx*r*.43-dy*bend,dy*r*.43+dx*bend)
    g.lineTo(dx*r*.61+dy*bend,dy*r*.61-dx*bend)
    g.lineTo(dx*r,dy*r)
    force.stroke(.2+.34*p.force/120+.46*hit,2+hit)
    force.glow(dx*r,dy*r,9+12*hit,.4+.59*hit)
    if(hit>.08){
      g.beginPath();g.moveTo(dx*r*.61+dy*bend,dy*r*.61-dx*bend)
      g.lineTo(dx*r*.74+dy*9,dy*r*.74-dx*9)
      g.lineTo(dx*r*.9+dy*12,dy*r*.9-dx*12)
      force.stroke(hit*.84,1.5)
    }
  }
  force.glow(0,0,21+p.force*.11+impact*12,.2+.34*p.force/120+.38*impact)
  force.glow(0,0,6+impact*7,.75)
  pos.clear()
  // Finish one backing store before issuing commands to the next.
  for(let i=0;i<6;i++){
    const a=quiet?null:voices[i],hit=a?Math.tanh(a.force)*Math.exp(-6*a.age):0
    const y=9*(2.5-i),end=Math.sqrt(38*38-y*y)
    const x=end*(4*(a?.point??p.position/100)-1)
    const wave=a?Math.tanh(a.level*5):0
    const c=pos.g
    c.beginPath();c.moveTo(-end,y);c.quadraticCurveTo(x,y+wave*6*Math.sin(t*3+i),end,y)
    pos.stroke(.18+.34*wave,1.45)
    pos.glow(x,y,14+hit*8,.54+.4*wave)
    pos.glow(x,y,4.8,.88)
  }
  // Decaying wavefronts. The envelope, including damping, comes from the model.
  const ring=lights.ring
  ring.clear()
  ring.glow(0,0,45,.13+.3*energy)
  for(let i=0;i<3;i++){
    const u=(i+.45+3*t/tau)/3%1
    ring.g.beginPath()
    ring.g.arc(0,0,4+(20+.21*p.ring)*u,0,tau)
    ring.stroke((.55+.44*energy)*Math.pow(1-u,.58),2+energy)
  }
  ring.glow(0,0,9+energy*10,.7)
  // Two inward coils trace the return of energy through the sustainer.
  const feed=lights.feed,f=p.path==='Off'?0:p.feed/100
  feed.clear()
  for(let arm=0;arm<2;arm++){
    feed.g.beginPath()
    for(let j=0;j<=48;j++){
      const u=j/48,r=4+u*32,angle=arm*Math.PI+u*(3+4*f)+feedPhase
      feed.g.lineTo(r*Math.cos(angle),r*Math.sin(angle))
    }
    feed.stroke(.14+.29*f+.53*drive,2.4)
  }
  feed.glow(0,0,29,.06+.25*f+.67*drive)
  feed.glow(0,0,6+8*drive,.21+.3*f+.45*drive)
  // The strongest audible partner sets the relative drift, slowed as in Motion.
  const side=lights.sideModes,depth=p.bypassSide?0:p.sideModes/200
  const shine=p.bypassSide?0:Math.tanh(150*pair)
  side.clear()
  for(const sign of [-1,1]){
    side.g.beginPath()
    for(let j=0;j<=72;j++){
      const u=tau*j/72
      side.g.lineTo(35*Math.cos(u),22*Math.sin(2*u+sign*(.15+depth*1.1+beatPhase)))
    }
    side.stroke(.1+.27*depth+.35*shine,2.2)
  }
  side.glow(0,0,44,.07+.2*depth+.44*shine)
}
function animate(time){
  if(!window.pluginBackend)requestAnimationFrame(animate)
  if($('theory').open||$('library').open||$('saveDialog').open)return
  if(time-lastDraw<(economy?1000/24:1000/60)-1)return
  lastDraw=time
  drawDialLights(time)
  showModValue()
  drawPlate()
  const a=view.strings[selected]
  const {g,w,h}=canvas('wave')
  const nextPoint=shownValue('position')/100
  const point=a?.point??nextPoint,x=point*w
  const phase=showPreview?.95:time*.004
  const dt=showPreview?0:Math.min(.1,(time-lastFrame)/1000)
  lastFrame=time
  const strongest=a?Math.max(...a.sides):0
  const paired=strongest>1e-6&&!$('showSides').disabled
  const index=inspect>=0?inspect-3:paired?a.sides.indexOf(strongest):-1
  const key=paired&&index>=0?(index+4)+'× +'+a.beatHz[index].toFixed(1)+' Hz':
    inspect>=0?(inspect+1)+'× only':''
  if($('sideKey').textContent!==key)$('sideKey').textContent=key
  g.strokeStyle='#385153';g.beginPath();g.moveTo(0,h/2);g.lineTo(w,h/2);g.stroke()
  if(a&&Math.abs(a.point-nextPoint)>.001){
    const next=w*nextPoint
    g.strokeStyle='#ffad60';g.strokeRect(next-3,5,6,6)
  }
  if(a&&a.feed>.01){
    const centre=w*.62,glow=g.createRadialGradient(centre,h/2,0,centre,h/2,46)
    glow.addColorStop(0,'rgba(79,229,194,'+a.feed*.34+')');glow.addColorStop(1,'transparent')
    g.fillStyle=glow;g.fillRect(0,0,w,h)
    g.strokeStyle='#86e2c8';g.beginPath();g.arc(centre,h/2,6+5*a.feed+2*Math.sin(phase*3),0,Math.PI*2);g.stroke()
  }
  if(a&&w){
    prepareWave(w)
    for(let layer=3;layer>=0;layer--){
      g.beginPath()
      for(let k=1;k<=16;k++)motion[k-1]=Math.sin((phase-layer*.17)*k)
      for(let i=0;i<=w;i+=2){
        let y=0
        for(let j=0;j<16;j++)y+=a.levels[j]*shapes[16*i+j]*motion[j]
        g.lineTo(i,h/2+27*Math.tanh(1.45*y))
      }
      g.strokeStyle=layer?'rgba(115,225,199,.23)':'#94f2d7'
      g.lineWidth=layer?1:1.65;g.stroke()
    }
    // Slow the frequency gaps 20x for the illustration. Keep integrating
    // while hidden so showing the overlay doesn't restart the motion.
    if(showPreview||traceSerial!==a.serial){drift.fill(0);traceSerial=a.serial}
    for(let j=0;j<a.sides.length;j++){
      drift[j]+=dt*2*Math.PI*a.beatHz[j]/20
      sideMotion[j]=inspect<0||j===index?a.sides[j]*Math.sin(phase*(j+4)+drift[j]):0
    }
    if(paired&&showSides&&(inspect<0||index>=0)){
      g.beginPath()
      for(let i=0;i<=w;i++){
        let y=0
        for(let j=0;j<sideMotion.length;j++)y+=sideMotion[j]*shapes[16*i+j+3]
        g.lineTo(i,h/2+27*Math.tanh(1.45*64*y))
      }
      g.strokeStyle='#c2a8ff';g.lineWidth=1.5;g.stroke()
    }
  }else{
    traceSerial=-1
  }
  const hit=a&&!showPreview?Math.max(0,1-a.age/.25):.3
  const y=8+hit*13
  g.fillStyle='#ffad60';g.beginPath();g.moveTo(x-5,y);g.lineTo(x+5,y);g.lineTo(x,y+9);g.fill()
  g.strokeStyle='#ffad6088';g.beginPath();g.moveTo(x,y+10);g.lineTo(x,h-4);g.stroke()
  const fingerX=w*shownValue('point')/100,depth=a?.contact||0
  const tip=h-10-depth*(h/2-10)
  g.fillStyle='#ffa0bc';g.strokeStyle='#ffa0bc'
  g.beginPath();g.moveTo(fingerX,tip);g.lineTo(fingerX,h-4);g.stroke()
  g.beginPath();g.arc(fingerX,tip,3+depth*3,0,Math.PI*2);g.fill()
  g.fillRect(fingerX-6,h-4,12,3)
  const spec=canvas('spectrum')
  const width=spec.w/16,gap=Math.min(2,width*.15)
  const barHeight=value=>Math.min(51,51*Math.log1p(500*value)/Math.log(401))
  for(let i=0;i<16;i++){
    const left=i*width+gap/2,span=width-gap
    const split=paired&&i>=3,mainWidth=split?span*.6:span
    spec.g.fillStyle=i===inspect?'#556568':'#273a3d'
    spec.g.fillRect(left,9,span,51)
    const height=a?barHeight(a.levels[i]):0
    spec.g.fillStyle=a&&a.feed>.02&&Math.abs(a.focus-i-1)<.55?'#ffad60':'#85dac6'
    spec.g.fillRect(left,60-height,mainWidth,height)
    if(split){
      const sideHeight=barHeight(a.sides[i-3])
      spec.g.fillStyle='#c2a8ff'
      spec.g.fillRect(left+mainWidth,60-sideHeight,span-mainWidth,sideHeight)
    }
  }
}
let restored=-1
try{
  const saved=JSON.parse(sessionStorage.getItem(memory))
  if(saved?.slots?.length===2){
    for(const [i,slot] of saved.slots.entries()){
      const p=lookup(slot.name)?slot:sounds.restoreRhythm(slot)
      // 0134 used one menu for both collection timing and sweep direction.
      if(p.stroke==='First key')p.stroke='Alternate'
      else if(!p.timing&&p.stroke)p.timing='Whole chord'
      const def=baseline(p)
      slots[i]={...def,...p,name:def.name}
      const prior=saved.previous?.[i]
      const old=prior&&!lookup(prior.name)?sounds.restoreRhythm(prior):prior
      if(old&&lookup(old.name))previous[i]={...pitchDefaults,upperBeats:'Original',octave:baseline(old).octave,...old}
    }
    active=saved.active===1?1:0
    if(scores[saved.phrase])$('phrase').value=saved.phrase
    if([...$('space').options].some(o=>o.value===saved.space))$('space').value=saved.space
    if(Number.isFinite(saved.spaceAmount))$('spaceAmount').value=saved.spaceAmount
    if(macros[saved.open])restored=saved.open
    $('trySounds').hidden=!!saved.hideTry
    mpe=!!saved.mpe
    if(Number.isInteger(saved.memberRange)&&saved.memberRange>=1&&saved.memberRange<=48)$('memberRange').value=saved.memberRange
    $('toggleTry').setAttribute('aria-expanded',!saved.hideTry)
  }
}catch{}
updateSpace();suggestions();transport();details(restored);preview()
if(!window.pluginBackend)requestAnimationFrame(animate)
