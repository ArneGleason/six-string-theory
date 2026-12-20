// The bank compiler shares these choices with the editor and VST automation.
// ID, host label, default, optional ordered menu. Amounts run from 0 to 100.
const outputEffects=[
  ['phasePreset','Phaser',0,['Off','Slow Drift','Classic Four','Funk Sweep','Wide Stereo']],
  ['phaseAmount','Phaser Amount',70],
  ['delayPreset','Delay',0,['Off','Digital Slap','Clean 1/8','Dotted 1/8 Mono','Dotted 1/8 Stereo','Quarter Triplet','Tape 1/4']],
  ['delayAmount','Delay Amount',32]
]
const materials={
  Fibre:{stiffness:12,loss:76},Wire:{stiffness:48,loss:34},Glass:{stiffness:80,loss:14}
}
const pitchDefaults={whammy:true,bendDown:12,bendUp:6,bendSpread:35,vibRate:5.5,vibDepth:40}
const pitchLimits={bendDown:[0,36],bendUp:[0,24],bendSpread:[0,100],vibRate:[.5,12],vibDepth:[0,200]}
const presets=[
  ['Wire Bloom','Wire','Pluck','Climb',77,18,74,91,3,64],
  ['Rubber Core','Fibre','Pluck','Off',98,37,36,0,1,32],
  ['Porcelain','Glass','Strike','Off',85,12,55,0,2,83],
  ['Long Grain','Fibre','Strike','Hold',66,28,92,94,1,14],
  ['Silver Arc','Glass','Pluck','Climb',64,11,72,98,5,60],
  ['Copper Key','Wire','Strike','Hold',85,21,62,71,2,84],
  ['Feather Tap','Wire','Strike','Feedback',2,26,78,100,1,22],
  ['Harmonic Touch','Wire','Pluck','Off',79,19,87,0,1,16,{
    damper:'Timed touch',delay:29,amount:79.3,sideModes:45,mods:{
      delay:{enabled:true,amount:1,speed:.5},edge:{enabled:true,amount:16,speed:.5},
      position:{enabled:true,amount:10,speed:.11}
    }
  }],
  ['Quick Swell','Wire','Strike','Feedback',2,21,80,100,1,42,{build:3}],
  ['Moving Touch','Wire','Pluck','Hold',70,23,88,74,2,58,{
    damper:'Hold',amount:9,point:50,mods:{
      position:{enabled:true,amount:58,speed:.37},point:{enabled:true,amount:35,speed:.19}
    }
  }],
  ['Cedar Table','Fibre','Pluck','Off',76,26,67,0,1,48,
    {body:'Shared',size:47,thickness:4.4,substance:0,coupling:59,spread:32,bodyMix:65}],
  ['Poly Keys','Wire','Strike','Off',83,31,49,0,1,70,
    {body:'Shared',size:34,thickness:6.2,substance:50,coupling:72,spread:86,bodyMix:75}],
  ['Silver Sheet','Wire','Strike','Off',65,19,74,0,1,64,
    {body:'Shared',size:58,thickness:3.1,substance:100,coupling:60,spread:72,bodyMix:68}]
].map(([name,material,source,path,force,position,ring,feed,focus,edge,extra])=>({
  name,material,source,path,force,position,ring,feed,focus,edge,...materials[material],pressure:0,intonation:0,octave:0,
  sideModes:10,spacing:100,upperBeats:'Original',bypassSide:false,swell:80,build:1,damping:path==='Feedback'?'Held only':'Normal',
  damper:'Manual',amount:60,point:50,delay:0,duration:120,pan:0,width:50,
  body:'Off',substance:0,size:45,thickness:4,spread:60,coupling:55,bodyMix:55,
  gather:0,timing:'First key',stroke:'Alternate',balance:0,gap:14,mods:{},...pitchDefaults,...extra
}))
// A logarithmic taper gives the lower half of damper pressure 77% of
// the travel. Presets and the audio engine keep physical percentages.
const pressureFromSlider=x=>Math.round(1000*Math.expm1(Math.log(16)*x/100)/15)/10
const sliderFromPressure=p=>100*Math.log1p(.15*p)/Math.log(16)
// Translate travel to milliseconds only at the UI boundary. Offset the
// delay scale by 10 ms so zero remains reachable on a log taper.
const timeScale={delay:{offset:10,ratio:401},duration:{offset:0,ratio:200}}
function timeFromSlider(key,x){
  const {offset,ratio}=timeScale[key]
  return Math.round(10*ratio**(x/100)-offset)
}
function sliderFromTime(key,ms){
  const {offset,ratio}=timeScale[key]
  return 100*Math.log((ms+offset)/10)/Math.log(ratio)
}
// A stepped CC pulse sets one stroke. Its trailing zero is safe even
// when it arrives before the note or during the chord gathering window.
function midiStroke(status,cc,value){
  if((status>>4)!==11||cc!==20||!value)return null
  return value<64?'Down':'Up'
}
// Channel 0 is our shared wheel. Keep MIDI's 1-based member numbers
// on the notes themselves, even when the mapper delays a strum.
function midiPerformance([status,key,v],stamp,mpe){
  const kind=status>>4,channel=(status&15)+1,id='m'+(channel-1)+'-'+key
  if(kind===14){
    const raw=(v<<7)+key-8192
    return {type:'bend',channel:mpe&&channel>1?channel:0,value:raw/(raw<0?8192:8191)}
  }
  if(kind===11){
    if(key===1&&(!mpe||channel===1))return {type:'vibrato',value:v/127}
    if(key===121)return {type:'resetWheels',channel:mpe&&channel>1?channel:0}
    if(key===123||key===120)return {type:'stop'}
    const direction=midiStroke(status,key,v)
    if(direction)return {type:'cue',direction}
  }
  if(kind===9&&v&&key>=28&&key<=88)
    return {type:'on',stamp,notes:[{pitch:key,id,channel,velocity:v/127}]}
  if(kind===8||kind===9&&!v)return {type:'off',id}
  return null
}
const sideDemo='Side modes'
// Low E to high E, zero-based pins as used by the fretboard.
const writtenOpen=sixStringModel().tuning
function fingerstyle(){
  const notes=[]
  // Independent plucks, even on a pinch. Leave the top voice ringing
  // across the thumb beats. Numbers here use guitar string numbering.
  function line(bar,voice){
    for(const [offset,len,string,fret,v] of voice){
      const pin=6-string
      notes.push([8*bar+offset,len,[writtenOpen[pin]+fret],v,[pin]])
    }
  }
  // Thumb: Em, Cmaj7, G, Am7 to B7. Walk through the fifth on beat 3.
  const bass=[
    [[6,0],[4,2],[5,2],[4,2]],
    [[5,3],[4,2],[6,3],[4,2]],
    [[6,3],[4,0],[5,2],[4,0]],
    [[5,0],[4,2],[5,2],[4,1]]
  ]
  bass.forEach((beats,i)=>line(i,beats.map(([s,f],j)=>
    [2*j,[1.68,1.12,1.52,1.18][j],s,f,[.88,.62,.77,.59][j]])))
  // Middle voice answers in the holes, gaining a little momentum on G.
  line(0,[[1,1.8,3,0,.49],[3.5,1.28,3,2,.57],[5,2.5,3,0,.52]])
  line(1,[[.5,1.8,3,0,.48],[3,1.6,3,0,.56],[5.5,1.2,3,2,.58],[7,.75,3,0,.47]])
  line(2,[[1,.78,3,0,.53],[2.5,1.25,3,2,.57],[4,1.8,3,0,.5],[6.5,1.3,3,0,.52]])
  line(3,[[1,1.3,3,0,.53],[3,.7,3,2,.58],[4.5,1.2,3,2,.51],[6,1.5,3,2,.54]])
  // B–D–E, a descending answer, then G against a rising inner A.
  line(0,[[0,1.32,2,0,.84],[1.5,1.3,2,3,.76],[3,2.8,1,0,.97],[6,1,1,2,.75],[7,1,1,0,.82]])
  line(1,[[0,2.35,1,3,.95],[2.5,1.35,1,0,.86],[4,1.8,2,3,.79],[6,1.65,2,0,.76]])
  line(2,[[0,1.25,2,0,.77],[1.5,1.8,2,3,.81],[3.5,2.15,1,3,.96],[6,.88,1,2,.79],[7,.9,1,0,.83]])
  line(3,[[0,1.36,2,1,.81],[1.5,2.1,1,0,.91],[4,1.4,1,2,.87],[5.5,1.3,2,0,.74],[7,.78,2,4,.77]])
  return notes
}
const scores=[
  ['Open voicings',88,4,[
    [0,7.8,[40,47,52,55,59,66]],[8,7.8,[48,52,55,59,64]],
    [16,7.8,[43,47,50,57,62,66]],[24,3.9,[45,52,55,62,64]],[28,3.9,[45,52,55,61,64]]
  ]],
  ['String crossing',112,4,[40,47,55,66,59,55,52,59,48,52,55,64,59,55,52,59,
    43,50,55,62,57,55,50,57,45,52,57,64,62,57,61,52].map((n,i)=>[i,Math.min(2.9,8-i%8),[n]])],
  ['Bass steps',104,4, [36,36,43,46,48,43,39,41,36,43,46,48,51,48,46,43].map((n,i)=>[2*i+(i%4===1?.5:0),i%4===0?1.9:1.2,[n]])],
  ['Held single',60,2,[[0,7,[57]]]],
  ['Same pitch',96,4,[[0,6,[64]],[8,6,[59,64]],[16,6,[55,59,64]],[24,7,[50,55,59,64]]]],
  ['Seven against four',126,4, [40,55,64,51,59,66,47,40,56,63,52,59,65,48,40,57,62,53,59,64,49,40,56,63,52,59,65,48,40,47,52,59].map((n,i)=>[i,1.8,[n]])],
  // Leave room for the beat to develop before adding lower strings.
  [sideDemo,84,4,[
    [0,7.75,[64]],[8,3.75,[52]],[12,3.75,[59,66]],
    [16,7.75,[45]],[17,6.75,[52]],[18,5.75,[59]],[19,4.75,[64]],
    [24,7.75,[40,47,54,55,59,64]]
  ]],
  // End each note on the next attack to catch the still-ringing string.
  ['Re-pick',108,4,[
    ...[.95,.34,.5,.8,.3,.64,.94,.37].map((v,i)=>[i,1,[40],v]),
    ...[40,40,43,43,42,42,40,40].map((n,i)=>[8+i,1,[n],i%2?.42:.86]),
    [16,3,[40,47,52,55,59,64],.78],[19,1,[40,47,52,55,59,64],.42],
    [20,2,[40,47,52,55,59,64],.7],[22,2,[43,47,50,55,59,67],.64],
    [24,3,[45,52,55,60,64],.85],[27,1,[45,52,55,60,64],.4],
    [28,3.85,[40,47,52,55,59,64],.8]
  ]],
  ['Fingerstyle',104,4,fingerstyle()]
]
// Scores use eighth notes. Events at one timestamp release first and
// assign the new chord jointly. The mapper runs at playback time.
function sequence(index,rate){
  return scoreEvents(scores[index],rate)
}
function scoreEvents([name,bpm,bars,notes],rate,at=beat=>Math.round(beat*30*rate/bpm)){
  const events=[],frames=at(bars*8)
  for(const [id,[start,len,pitches,velocity=start%4===0?.99:.81,pins,bend,harmonic]] of notes.entries()){
    // A written grip can voice its strings individually without splitting
    // the joint onset used by the mapper and the player's picking hand.
    const group=pitches.map((pitch,i)=>({pitch,id:'score'+id+'-'+i,
      velocity:Array.isArray(velocity)?velocity[i]:velocity,pin:pins?.[i]}))
    if(bend)group[0].bend=bend
    if(harmonic)group[0].harmonic=harmonic
    events.push({at:at(start),type:'on',notes:group})
    for(const note of group)events.push({at:Math.min(frames-1,at(start+len)),type:'off',id:note.id})
  }
  return {name,bpm,bars,frames,events:events.sort((a,b)=>a.at-b.at||Number(a.type==='on')-Number(b.type==='on'))}
}

// Switchback. One guitar part, in eighth-note units. The B-D-E pickup
// returns as a bass figure, in octaves and finally with a raised third.
const tour={
  name:'Switchback',bars:64,spaceLimit:40,
  // [bar, BPM], with fractional bars for pickups and cadences. Bar 65
  // is the end of the final chord. Keep the bass pocket mostly steady.
  tempo:[
    [1,94],[3,101],[4.75,95],[6,101],[8,103],[9,107],
    [12,107],[14,110],[20,110],[23.75,115],[25,108],[27,109],
    [29,99],[32,96],[32.75,89],[34,95],[37,91],[39,92],
    [41,106],[44.5,114],[46,111],[48,107],[49,98],[51,102],
    [52.5,99],[54,109],[56,112],[57,105],[59,102],[61,96],
    [62.5,101],[63.5,94],[64,76],[65,76]
  ],
  // Four bars each. Title, preset, trim, Space and optional patch edits.
  sections:[
    ['First light','Across the Neck',.8,{room:'Dry',amount:0},{width:42}],
    ['Fingerstyle','Nylon Parlor',1,{room:'Studio',amount:22}],
    ['Low road','Pick Bass',1,{room:'Dry',amount:0}],
    ['Backbeat','Clipped Funk',1,{room:'Booth',amount:12}],
    ['Low gear','Dry Pulse',1,{room:'Booth',amount:8}],
    ['Lift','Hammered Dulcimer',1,{room:'Studio',amount:18}],
    ['Refrain','Six Currents',.7,{room:'Studio',amount:24}],
    ['Wide open','String Choir',.76,{room:'Small Hall',amount:28}],
    ['Afterimage','Touch Carousel',1,{room:'Booth',amount:14}],
    ['Undertow','Harmonic Ladder',.57,{room:'Studio',amount:20}],
    ['Seven steps','Broken Chimes',1,{room:'Booth',amount:12}],
    ['Glass run','Glass Tide',.74,{room:'Studio',amount:19}],
    ['Reprise','Concert Harp',.91,{room:'Studio',amount:26}],
    ['High road','Wide Brush',.88,{room:'Booth',amount:16}],
    ['Last refrain','String Choir',.76,{room:'Large Hall',amount:38}],
    ['Home','Across the Neck',.8,{room:'Booth',amount:12},{width:42}]
  ]
}
// Integrate a smooth tempo curve once on the editor thread. Each sixteenth
// uses its midpoint tempo. Round only absolute event positions to frames.
function tourClock({bars,tempo}){
  const times=[0],bpms=[]
  let segment=0
  for(let i=0;i<bars*16;i++){
    const bar=1+(i+.5)/16
    while(bar>=tempo[segment+1][0])segment++
    const [start,a]=tempo[segment],[end,b]=tempo[segment+1]
    const t=(bar-start)/(end-start)
    const bpm=a+(b-a)*t*t*(3-2*t)
    bpms.push(bpm)
    times.push(times[i]+15/bpm)
  }
  const duration=times.at(-1)
  function seconds(eighth){
    const step=eighth*2,i=Math.floor(step)
    return i>=bpms.length?duration:times[i]+(step-i)*15/bpms[i]
  }
  // Invert the audio clock for the readout. A seek can land anywhere.
  function position(elapsed){
    let lo=0,hi=bpms.length
    while(hi-lo>1){
      const mid=(lo+hi)>>1
      if(times[mid]<=elapsed)lo=mid
      else hi=mid
    }
    const step=lo+(elapsed-times[lo])*bpms[lo]/15
    return {bar:1+Math.floor(lo/16),bpm:Math.round(bpms[lo]),eighth:step/2}
  }
  return {duration,seconds,position}
}
const tourTime=tourClock(tour)
function sectionPatch(i,patch){
  return {...patch,...tour.sections[i][4]}
}
function tourNotes(){
  const notes=[]
  // Each gesture is [offset, length, pitch or voicing, pick velocity].
  function bar(n,...gestures){
    for(const [at,len,pitch,v=.8,pins] of gestures)
      notes.push([(n-1)*8+at,len,[].concat(pitch),v,pins])
  }
  // Use open G, D and Dsus2 here so the hook falls under the same hand.
  const em=[40,47,52,55,59,66],c=[48,52,55,59,64],g=[43,47,50,55,62,67]
  const d=[50,57,62,66],am=[45,52,55,60,64],b7=[47,51,57,59,66]
  const a=[45,52,57,61,64],ds=[50,57,62,64]
  function hook(n,chord,top,answer,pins){
    bar(n,[0,3.1,chord,.88,pins],[3.5,.43,top-5,.65],[4,.87,top-2,.78],
      [5,1.35,top,.95],[6.5,.45,top+2,.68],[7,top===76?.52:.83,answer,.81])
  }
  // Let the first question hang, then move the bass underneath the answer.
  hook(1,em,64,64)
  bar(2,[0,3.6,c,.78],[4,1.6,[55,62],.73],[6,1.7,[52,59],.64])
  hook(3,g,64,67)
  bar(4,[0,2.7,ds,.84],[3,.75,66,.77],[4,2.3,b7,.84],[6.5,.47,59],[7,.7,63,.73])
  for(const [at,...gesture] of fingerstyle())notes.push([32+at,...gesture])
  // Call and response between a low pedal riff and clipped upper chords.
  for(const [i,root] of [40,43,45,47].entries()){
    const fill=[[47,50,52],[50,52,55],[52,55,57],[54,51,42]][i]
    bar(9+i,[0,1.3,root,.95],[1.5,.38,root,.56],[2,.73,root+12,.8],
      [3,.55,root+7,.68],[4,.88,root,.96],[5.5,.45,fill[0],.74],
      [6,.82,fill[1],.94],[7,i===3?.45:.78,fill[2],.81])
  }
  for(const [i,[root,chop,reply]] of [
    [40,[55,59,64],[57,62,64]],[45,[55,61,64],[57,61,66]],
    [48,[55,59,64],[55,60,64]],[47,[57,63,66],[57,60,66]]
  ].entries()){
    bar(13+i,[0,.72,[root,root+12],.95],[1.5,.36,chop,.59],[2,.65,chop,.87],
      [3.5,.39,root,.6],[4,.63,root+7,.95],[5,.48,reply,.73],
      [6,.43,chop,.9],[i%2?6.5:7.5,.36,i%2?reply:root,.54])
  }
  for(const [i,root] of [40,40,43,45].entries()){
    const five=[root,root+7,root+12]
    bar(17+i,[0,1.1,five,.98],[1.5,.4,root,.69],[2,.45,root,.87],[2.5,.35,root,.6],
      [3,1.28,[root+3,root+10],.91],[4.5,.4,root,.65],[5,.7,five,.88],
      [6,.45,root+7],[6.5,.38,root+10,.65],[7,.68,i===3?51:root+12,.93])
  }
  // Reserve upcoming melody strings. Stop a note just before the
  // same string is needed again, even when the previous fret was open.
  function roll(n,pitches,strings,accent=1){
    const pulse=[.9,.56,.7,.84,.65,.58,.81,.59]
    pitches.forEach((pitch,i)=>{
      const next=strings.indexOf(strings[i],i+1)
      const end=Math.min(i+(i===0?5.7:2.65),next<0?7.78:next-.1)
      bar(n,[i,end-i,pitch,pulse[i]*accent,[6-strings[i]]])
    })
  }
  // Cmaj7 at III, D at V, B at VII.
  roll(21,[48,55,64,59,67,64,62,59],[5,4,2,3,1,2,2,3],.92)
  roll(22,[50,57,66,62,69,66,64,62],[5,4,2,3,1,2,2,3],.95)
  roll(23,[47,54,59,63,71,66,69,63],[6,5,4,3,1,2,2,3])
  bar(24,[0,2.5,[47,57,63,66]],[3,.46,66],[3.5,.42,67],[4,.8,69,.95],[5,.85,71],[6,1.3,75,.94])
  // Relative major. The suspended top voice resolves on the second brush.
  function refrain(n,high){
    const answers=[[59,62,67],[57,62,67],[55,59,67],[55,62,64]]
    const highAnswers=[[59,62,69],[57,62,69],[59,64,67],[55,60,67]]
    for(const [i,chord] of [g,d,em,c].entries()){
      const reply=answers[i]
      bar(n+i,[0,2.75,chord,.92],[3,.8,reply,.67],[4,1.4,chord,.85],
        [5.5,.45,chord[0],.6],[6,1.65,high?highAnswers[i]:reply,.83])
    }
  }
  refrain(25,false)
  bar(29,[0,7.8,g,.74])
  bar(30,[0,3.8,ds,.66],[4,3.8,d,.77])
  bar(31,[0,7.8,am,.81])
  bar(32,[0,3.35,b7,.77],[3.5,.44,59,.56],[4,.83,62,.61],[5,2.62,[40,52,59,64],.72])
  // Thin down to delayed harmonics, then stretch the motif over two bars.
  for(const [i,line] of [[59,62,64,66],[67,64,62,59],[57,60,64,67],[66,63,59,54]].entries())
    line.forEach((pitch,j)=>bar(33+i,[2*j,1.84,pitch,[.99,.83,.95,.89][j]]))
  bar(37,[0,7.8,[40,47,59],.7])
  bar(38,[0,7.8,[48,55,62],.68])
  bar(39,[0,7.8,[45,52,64],.72])
  bar(40,[0,5.75,[47,54,63],.76],[6,1.68,[47,57,66],.72])
  // Seven-note cells walk across the bar line. Regroup on beat three of bar 44.
  const cell=[40,59,66,55,62,64,47]
  for(let i=0;i<28;i++)bar(41+Math.floor(i/8),[i%8,.86,cell[i%7]+[0,3,5,0][Math.floor(i/7)],i%7?.76:.99])
  // Climb the D string into the next octave shape.
  bar(44,[4,.65,55,.88,[2]],[5,.64,57,.8,[2]],[6,.68,59,.8,[2]],[7,.56,63,.87,[3]])
  for(const [i,line] of [[64,67,71,74,76],[62,66,69,72,74],[60,64,67,71,72],[59,63,66,69,71]].entries()){
    // Walk one octave shape down XII, X, VIII, VII. Release it before
    // reaching back for the pickup on the high E.
    bar(45+i,[0,3.22,[line[0]-12,line[0]],.82,[0,2]],[1.5,.4,line[1],.63,[3]],
      [2,1.7,line[2],.74,[4]],[3.5,.45,line[3],.71,[5]],[4,2.7,line[4],.89,[5]],
      [i===3?7:6,.7,line[i===3?1:2],.66,[i===3?3:4]])
  }
  // The opening answer returns an octave higher. Keep the hand up
  // the neck for the harp, then let the open B cover the shift home.
  hook(49,[40,59,64,66,71],76,76)
  roll(50,[48,55,64,67,71,67,64,62],[6,5,3,2,1,2,3,3])
  hook(51,[55,59,62,67],76,79,[1,2,3,4])
  bar(52,[0,3.42,[45,64,67,72,76],.8,[1,2,3,4,5]],
    [4,2.39,[47,57,63,66],.93,[0,2,3,4]],[6.5,.42,59,.8,[4]],[7,.76,63,.8,[4]])
  refrain(53,true)
  bar(57,[0,7.85,c,.79])
  bar(58,[0,3.75,am,.72],[4,3.82,a,.77])
  bar(59,[0,7.8,[40,47,52,55,59,64],.83])
  bar(60,[0,3.8,[47,52,57,59,66],.7],[4,3.53,b7,.84])
  hook(61,em,64,64)
  bar(62,[0,3.3,c,.79],[3.5,.43,59,.63],[4,1.65,[50,57,62,66],.78],[6,1.77,[52,59,64,67],.8])
  bar(63,[0,2.8,a,.8],[3,.8,57,.64],[4,1.6,b7,.84],[6,.65,59,.61],[7,.73,63,.68])
  bar(64,[0,7.2,[40,47,52,56,59,66],.79])
  return notes
}
function tourSequence(rate,section=0){
  const {name,bars,sections}=tour
  const at=eighth=>Math.round(tourTime.seconds(eighth)*rate)
  const song=scoreEvents([name,tour.tempo[0][1],bars,tour.notes?tour.notes():tourNotes()],rate,at)
  const factory=factorySounds()
  const cues=sections.map(([,sound,trim,space],i)=>({
    at:at(i*32),type:'patch',part:i,trim,space,value:sectionPatch(i,factory.find(x=>x.patch.name===sound).patch)
  }))
  // A cue precedes its first attack, on the audio clock even in background tabs.
  song.events=[...cues,...song.events].sort((a,b)=>a.at-b.at)
  song.start=cues[section].at
  song.spaceLimit=tour.spaceLimit
  song.once=true
  return song
}
function workletEntry(){
  const {Instrument}=sixStringModel()
  class Strings extends AudioWorkletProcessor{
    constructor(options){
      super()
      this.engine=new Instrument(sampleRate,options.processorOptions)
      this.until=0
      this.port.onmessage=({data})=>this.engine.message(data)
    }
    process(inputs,outputs){
      const out=outputs[0][0]
      this.engine.render(out,outputs[0][1])
      this.until-=out.length
      if(this.until<=0){
        this.port.postMessage(this.engine.snapshot())
        this.until+=sampleRate/(this.engine.target.economy?15:30)
      }
      return true
    }
  }
  registerProcessor('six-strings',Strings)
}
// Browser adapter. Only this part of the editor needs Web Audio.
function browserBackend(observer){
  let ctx,node,ready,monitor,listening=false,space
  async function init(patch){
    ctx=new AudioContext({latencyHint:'interactive'})
    const resume=ctx.resume()
    const code=sixStringModel.toString()+'\n('+workletEntry.toString()+')()'
    // A standalone file has an opaque origin in Chrome. A self-contained
    // data module also works when there is no local HTTP server.
    await ctx.audioWorklet.addModule('data:text/javascript;charset=utf-8,'+encodeURIComponent(code))
    node=new AudioWorkletNode(ctx,'six-strings',{numberOfInputs:0,numberOfOutputs:1,outputChannelCount:[2],processorOptions:patch})
    if(space)node.port.postMessage(space)
    monitor=ctx.createGain()
    monitor.gain.value=listening?0:1
    node.connect(monitor).connect(ctx.destination)
    node.port.onmessage=e=>observer(e.data)
    node.onprocessorerror=()=>observer({error:'Audio stopped. Reload the page.'})
    await resume
  }
  return {
    space(room,amount){
      space={type:'space',room,amount}
      node?.port.postMessage(space)
    },
    guide(active){
      listening=active
      if(monitor)monitor.gain.setTargetAtTime(active?0:1,ctx.currentTime,.009)
    },
    async send(message,patch){
      if(!ready&&['stop','off','patch','resetWheels'].includes(message.type))return
      ready??=init(patch)
      await ready
      if(ctx.state==='suspended')await ctx.resume()
      if(message.type==='start')message.song=message.part===undefined?
        sequence(message.index,ctx.sampleRate):tourSequence(ctx.sampleRate,message.part)
      node.port.postMessage(message)
    }
  }
}

// Factory voicings reuse the original 13 patches as starting points. Keep
// descriptions and bank labels out of the worklet's parameter messages.
function factorySounds(){
  const sounds=[]
  const sine=(amount,speed)=>({enabled:true,amount,speed})
  const descriptions=[
    'A bright pluck that gradually sings a third harmonic.',
    'Short, round bass with the pick near the middle.',
    'A small hard hammer on a stiff string.',
    'Soft strikes with a steady fundamental.',
    'Hold a note as its fifth partial comes forward.',
    'A ringing strike with a sustained octave.',
    'A tiny tap that grows into feedback.',
    'A quick midpoint touch leaves the even harmonics ringing. Pick position, edge and touch delay drift with each pluck.',
    'Fast feedback from a nearly silent strike.',
    'A drifting pick and fingertip on a sustained string.',
    'Fibre strings share a wooden soundboard.',
    'A hard strike against a small plastic body.',
    'Six wires driving a thin metal plate.'
  ]
  presets.forEach((patch,i)=>sounds.push({bank:'Originals',patch,about:descriptions[i]}))
  const shared=(substance,size,thickness,coupling,bodyMix,spread=60)=>
    ({body:'Shared',substance,size,thickness,coupling,bodyMix,spread})
  const brush=(gap,balance)=>({gather:30,timing:'Whole chord',gap,balance})
  const touch=(delay,duration,point,amount)=>({damper:'Timed touch',delay,duration,point,amount})
  let bank='Traditional'
  function sound(name,parent,about,settings){
    const base=presets.find(p=>p.name===parent)
    if(!base)throw Error('Unknown base sound '+parent)
    const patch={...base,...settings,name}
    if(settings.stiffness!=null||settings.loss!=null)patch.material='Custom'
    sounds.push({bank,patch,about})
  }
  sound('Nylon Parlor','Cedar Table','Soft fingertips brush a small cedar body. Try alternating chords.',
    {...brush(20,0),position:31,edge:19,loss:58,ring:62,force:84,sideModes:3,width:34,pressure:11,intonation:13,bodyMix:33,coupling:34})
  sound('Steel String','Wire Bloom','A crisp downstroke and a lighter return over warm wood.',
    {...shared(0,51,3.8,32,22),...brush(17,-26),path:'Off',feed:0,edge:74,position:16,ring:69,sideModes:13,intonation:18,pressure:19})
  sound('Concert Harp','Cedar Table','Wide, rolling chords with long, clear tails.',
    {...brush(36,0),stroke:'Down',edge:36,loss:38,ring:92,position:28,width:94,sideModes:5,coupling:29,bodyMix:26})
  sound('Hammered Dulcimer','Copper Key','Closely beating metal strings under a hard mallet.',
    {...shared(0,44,3.2,35,23),path:'Off',feed:0,sideModes:75,spacing:42,ring:78,edge:95,position:12,loss:18,width:76})
  sound('Thumb Piano','Poly Keys','A bright tine over a compact wooden box.',
    {...shared(0,27,4.8,62,52),source:'Pluck',force:97,position:13,edge:82,stiffness:69,ring:55,sideModes:24})
  sound('Pizzicato','Rubber Core','A deep pull stopped just after the attack.',
    {...shared(0,53,3.6,36,29),position:26,force:101,ring:62,damper:'Hold',delay:95,point:39,amount:24,width:58})

  bank='Bass & rhythm'
  sound('Flatwound','Rubber Core','A round, centred bass with a long low end.',
    {octave:-1,ring:71,position:40,loss:94,edge:12,width:0,force:92,sideModes:0})
  sound('Pick Bass','Wire Bloom','A firm pick near the bridge with alternating accents.',
    {octave:-1,path:'Off',feed:0,position:11,edge:93,ring:58,balance:-38,force:103,loss:47,width:9,sideModes:6})
  sound('Dry Pulse','Rubber Core','A soft pick on fibre strings. A short, round low note leaves space between strokes.',
    {damper:'Hold',amount:39,point:12,delay:0,position:40,edge:8,force:85,balance:-12,ring:37,sideModes:0,width:22})
  sound('Clipped Funk','Poly Keys','Fast alternating sweeps cut off dead after 112 ms.',
    {...brush(8,-48),force:91,position:8,damper:'Full stop',delay:112,width:71,bodyMix:30})
  sound('Woodblock','Rubber Core','A short knock with a boxy wooden answer.',
    {...shared(0,24,7.8,78,72),source:'Strike',edge:92,position:17,ring:22,force:103,width:62})
  sound('Octave Engine','Copper Key','The low note blooms into a pulsing octave.',
    {focus:2,position:24,ring:78,edge:60,width:14,feed:98,mods:{feed:sine(39,2.6),edge:sine(60,.47)}})

  bank='Long tones'
  sound('Slow Bow','Feather Tap','A quiet start, gradual swell and very slow pitch movement.',
    {force:3,build:.7,swell:77,focus:1,edge:8,ring:90,width:64,pressure:18,mods:{pressure:sine(20,4.7),width:sine(44,.12)}})
  sound('String Choir','Long Grain','Soft attacks open into a wide chorus. Each string beats at its own pace as the depth swells.',
    {force:77,ring:96,feed:96,sideModes:148,spacing:40,upperBeats:'Slow',loss:40,intonation:36,width:93,
      mods:{focus:sine(23,.18),spacing:{...sine(19,.29),mode:'Mix'},sideModes:sine(32,.27)}})
  sound('Glass Organ','Silver Arc','Sustained glass with a slowly shifting harmonic centre.',
    {path:'Hold',focus:2,ring:98,feed:100,edge:36,position:23,sideModes:8,mods:{focus:sine(32,.13)}})
  sound('Singing Rail','Quick Swell','A nearly silent tap turns into a bright fourth harmonic.',
    {focus:4,swell:87,force:4,build:1.7,ring:95,position:13,sideModes:64,spacing:31})
  sound('Evening Bells','Silver Sheet','A large hanging plate rings between sparse notes.',
    {size:75,thickness:4.8,coupling:54,bodyMix:79,spread:90,ring:91,force:82,edge:90,sideModes:43})

  bank='In motion'
  sound('Touch Carousel','Harmonic Touch','The guide’s moving fingertip lands 100 ms after each pluck.',
    {...touch(100,90,38,52),position:25,ring:90,force:77,edge:64,sideModes:0,mods:{point:sine(61,.26)}})
  sound('Pendulum','Wire Bloom','Each note starts at a different pick position and stereo angle.',
    {path:'Off',feed:0,position:25,width:33,ring:73,mods:{position:sine(93,.37),pan:sine(61,.21),edge:sine(49,.53)}})
  sound('Tide Pool','Cedar Table','A wooden body slowly changes size as the mounts drift apart.',
    {size:55,coupling:62,bodyMix:73,spread:50,mods:{size:sine(58,.09),spread:sine(96,.16),thickness:sine(21,.13),bodyMix:sine(45,.24)}})
  sound('Harmonic Ladder','Quick Swell','Hold a chord as feedback wanders through the partials.',
    {focus:4,build:2,force:13,swell:75,ring:91,position:14,mods:{focus:sine(85,.15),swell:sine(34,.33),feed:sine(15,.23)}})
  sound('Loose Clock','Wire Bloom','The strum stretches and the accent changes hands.',
    {...brush(20,0),ring:54,path:'Off',feed:0,mods:{gap:sine(87,.17),balance:sine(74,.31),position:sine(53,.41),width:sine(78,.12)}})
  sound('Everything Moves','Wire Bloom','All 29 modulation lanes in motion. Try long chords, then a fast loop.',
    {...shared(50,52,4,48,39,50),...brush(16,0),...touch(175,82,45,22),path:'Feedback',feed:89,swell:66,build:1.4,
      focus:3,pressure:15,intonation:16,position:25,sideModes:78,ring:76,force:54,
      mods:{volume:sine(12,.4),pan:sine(33,.11),width:sine(65,.17),balance:sine(42,.39),gap:sine(56,.23),
        amount:sine(33,.21),point:sine(81,.31),delay:sine(6,.18),duration:sine(6,.27),
        force:sine(36,.47),position:sine(80,.37),ring:sine(30,.09),feed:sine(20,.32),sideModes:sine(70,.22),
        edge:sine(59,.7),pressure:sine(25,3.7),stiffness:sine(38,.19),intonation:sine(24,.12),
        loss:sine(56,.08),focus:sine(55,.14),swell:sine(35,.34),build:sine(40,.26),spacing:sine(77,.16),
        substance:sine(92,.06),size:sine(35,.13),thickness:sine(27,.1),spread:sine(92,.29),coupling:sine(57,.24),bodyMix:sine(60,.2)}})

  bank='Strange objects'
  sound('Tin Roof','Silver Sheet','Six tiny metal sheets answer short strikes independently.',
    {body:'Separate',size:24,thickness:1.8,spread:94,bodyMix:84,coupling:83,ring:46,force:94})
  sound('Rubber Cathedral','Long Grain','A deep elastic attack inside a huge, shifting plastic body.',
    {...shared(50,86,2.1,65,54),ring:94,force:88,feed:98,mods:{thickness:sine(21,.34),point:sine(48,.2)},damper:'Hold',amount:8,point:47})
  sound('Broken Chimes','Porcelain','A stiff strike with Smooth upper beats, cut into irregular lengths.',
    {damper:'Full stop',delay:260,position:8,ring:91,sideModes:194,spacing:175,upperBeats:'Smooth',mods:{delay:sine(10,.61),pan:sine(43,.52)}})
  sound('Glass Insects','Silver Arc','Short glass chirps that jump across the stereo field.',
    {...touch(42,68,31,60),position:9,edge:97,sideModes:148,spacing:189,ring:46,feed:0,path:'Off',mods:{point:sine(43,.63),pan:sine(75,.73)}})
  sound('Bent Antenna','Feather Tap','A growing whistle pulled sideways by a flexing metal plate.',
    {...shared(97,40,3,38,39),focus:5,force:12,build:2.3,position:11,ring:88,sideModes:130,mods:{thickness:sine(34,.28),focus:sine(37,.32)}})

  bank='Workshop'
  const dry={path:'Off',feed:0,sideModes:0,width:0,ring:84,position:18}
  sound('Bare Wire','Wire Bloom','Reference pluck. No body, side modes, sustain drive or stereo spread.',dry)
  sound('Side Pairs','Wire Bloom','Compare Bare Wire. Slow keeps the high pairs gently pulsing.',
    {...dry,sideModes:152,spacing:52,upperBeats:'Slow'})
  sound('Third Node','Wire Bloom','The fingertip leaves the third harmonic above a clean attack.',
    {...dry,...touch(156,182,100/3,51)})
  sound('One Bridge','Wire Bloom','All strings drive one spot on the same metal body.',
    {...dry,...shared(100,48,4,74,66,0)})
  sound('Six Bridges','Wire Bloom','Compare One Bridge. Each string now has its own identical plate.',
    {...dry,...shared(100,48,4,74,66,0),body:'Separate'})
  sound('Across the Neck','Wire Bloom','A wide downstroke crosses the stereo field from bass to treble.',
    {...dry,...brush(38,0),stroke:'Down',width:100})

  bank=sideDemo
  const pairs={...dry,sideModes:200,spacing:100,edge:87,loss:20}
  // The first three share every setting except the upper beat curve.
  sound('Wire · Original','Wire Bloom','Listen to the quick shimmer above the first high E.',pairs)
  sound('Wire · Smooth','Wire Bloom','The same pluck. The fastest pairs ease back while the low beats stay put.',
    {...pairs,upperBeats:'Smooth'})
  sound('Wire · Slow','Wire Bloom','The same pluck with a slower pulse at the top of the chord.',
    {...pairs,upperBeats:'Slow'})
  sound('Close Unison','Copper Key','Tightly spaced partners drift apart after a bright hammer strike.',
    {...pairs,position:13,spacing:14,ring:94,upperBeats:'Slow'})
  sound('Wide Brush','Wire Bloom','A broad downstroke with wide pairs below and a softer shimmer above.',
    {...pairs,...brush(33,0),stroke:'Down',width:96,position:12,spacing:185,upperBeats:'Smooth'})
  sound('Glass Tide','Porcelain','A glass strike swells into a slow sweep of the spacing. Let it ring.',
    {...pairs,ring:96,spacing:105,upperBeats:'Slow',width:68,mods:{spacing:sine(96,.16)}})
  sound('Spinning Wire','Wire Bloom','A quicker sweep rocks the upper pairs back and forth on sustained notes.',
    {...pairs,spacing:105,upperBeats:'Smooth',width:58,mods:{spacing:sine(96,1.4)}})
  sound('Six Currents','Wire Bloom','Alternating gaps give each string its own pulse. Try Open voicings.',
    {...pairs,...brush(24,0),width:72,upperBeats:'Smooth',spacing:105,
      mods:{spacing:{enabled:true,mode:'Mix',amount:70,speed:.5}}})
  if(typeof voiceFactory==='function')voiceFactory(sounds)
  return sounds
}

// The first suggestion for the opening phrase seeds a fresh editor.
// Subsequent phrase changes only update the suggestions.
const openingPhrase='Open voicings'
const loopSounds={
  [openingPhrase]:['Across the Neck','Concert Harp','String Choir'],
  'String crossing':['Nylon Parlor','Touch Carousel','Tin Roof'],
  'Bass steps':['Flatwound','Thumb Piano','Glass Insects'],
  'Held single':['Bare Wire','Harmonic Ladder','Bent Antenna'],
  'Same pitch':['Nylon Parlor','Side Pairs','Tide Pool'],
  'Seven against four':['Hammered Dulcimer','Dry Pulse','Broken Chimes'],
  'Re-pick':['Bare Wire','Copper Key','String Choir'],
  'Fingerstyle':['Nylon Parlor','One Bridge','Tin Roof'],
  [sideDemo]:['Wire · Original','Wire · Smooth','Wire · Slow']
}

// Store only playable settings. Output level, loop and keyboard belong to
// the player. A bank file is data, so validate it before loading any patch.
function presetStore(){
  const factory=factorySounds()
  // A tab can reopen with a retired factory sound in either A/B or Return.
  // Keep explicit player edits while moving the baseline to the new sound.
  function restoreRhythm(p){
    if(p?.name!=='Palm Heel')return p
    const old={...presets[0],path:'Off',feed:0,damper:'Hold',amount:44,point:9,delay:32,
      position:22,force:90,balance:-24,ring:59,width:22,name:p.name}
    const next=structuredClone(factory.find(s=>s.patch.name==='Dry Pulse').patch)
    for(const key of Object.keys(p))if(JSON.stringify(p[key])!==JSON.stringify(old[key]))next[key]=p[key]
    return next
  }
  const {ranges,spreadKeys,patterns}=sixStringModel()
  const choices={source:['Strike','Pluck'],material:[...Object.keys(materials),'Custom'],
    path:['Off','Hold','Climb','Feedback'],damping:['Normal','Held only','Fretted only'],
    damper:['Manual','Hold','Timed touch','Full stop'],body:['Off','Shared','Separate'],
    gather:[0,5,30],timing:['First key','Whole chord'],stroke:['Alternate','Down','Up','Economy'],bypassSide:[true,false],
    octave:[-2,-1,0],upperBeats:['Original','Smooth','Slow'],whammy:[true,false]}
  const key='six-string-theory.user-bank.v1'
  const valid=(n,min,max)=>Number.isFinite(n)&&n>=min&&n<=max
  function normalize(raw){
    const patch={}
    for(const field of Object.keys(presets[0])){
      const value=raw[field]===undefined?pitchDefaults[field]:raw[field]
      if(field==='upperBeats'&&value===undefined)patch.upperBeats='Original'
      else if(field==='octave'&&value===undefined)patch.octave=0
      else if(field==='name'){
        if(typeof value!=='string'||!value.trim()||value.length>48||/[\x00-\x1f]/.test(value))throw Error('Enter a name of 1 to 48 characters.')
        patch.name=value.trim()
      }else if(field==='mods'){
        if(!value||typeof value!=='object'||Array.isArray(value))throw Error('Invalid modulation settings.')
        patch.mods={}
        for(const [k,m] of Object.entries(value)){
          if(!Object.hasOwn(ranges,k)||typeof m?.enabled!=='boolean'||!valid(m.amount,0,100)||!valid(m.speed,.02,10))
            throw Error('Invalid modulation settings.')
          patch.mods[k]={enabled:m.enabled,amount:m.amount,speed:m.speed}
          if(m.mode!==undefined&&m.mode!=='LFO'){
            if(!spreadKeys.includes(k)||typeof m.mode!=='string'||!Object.hasOwn(patterns,m.mode))
              throw Error('Invalid string spread.')
            patch.mods[k].mode=m.mode
          }
        }
      }else if(choices[field]?choices[field].includes(value):valid(value,...(pitchLimits[field]||ranges[field])))patch[field]=value
      else throw Error('Invalid setting for '+field+'.')
    }
    for(const [id,label,home,menu] of outputEffects){
      if(raw[id]!==undefined){
        if(!valid(raw[id],0,menu?menu.length-1:100)||(menu&&!Number.isInteger(raw[id])))throw Error('Invalid '+label+'.')
        patch[id]=raw[id]
      }else if(typeof voiceFactory==='function')patch[id]=home
    }
    if(raw.pickup!==undefined){
      if(!Number.isInteger(raw.pickup)||!valid(raw.pickup,0,6))throw Error('Invalid pickup.')
      patch.pickup=raw.pickup
    }
    if(raw.amp!==undefined){
      if(!valid(raw.amp,0,10))throw Error('Invalid amp gain.')
      patch.amp=raw.amp
    }
    if(raw.tone!==undefined){
      if(!valid(raw.tone,0,10))throw Error('Invalid tone.')
      patch.tone=raw.tone
    }
    if(raw.palmMute!==undefined){
      if(!valid(raw.palmMute,0,100))throw Error('Invalid palm mute.')
      patch.palmMute=raw.palmMute
    }
    if(raw.contactSounds!==undefined){
      if(![0,1,2].includes(raw.contactSounds))throw Error('Invalid contact sounds.')
      patch.contactSounds=raw.contactSounds
    }
    if(raw.space!==undefined){
      const {room,amount}=raw.space??{}
      if(!['Dry','Booth','Studio','Small Hall','Large Hall'].includes(room)||!valid(amount,0,100))
        throw Error('Invalid room or amount.')
      patch.space={room,amount}
    }
    // Populate pre-combo user banks on import, including the baseline used
    // by the edited indicator. Project parameters still override this slot.
    if(typeof voiceFactory==='function'){
      patch.pickup??=0
      patch.tone??=5
      patch.amp??=0
      patch.palmMute??=0
      patch.contactSounds??=2
      patch.space??={room:'Dry',amount:0}
    }
    if([5,30].includes(raw.lastGather))patch.lastGather=raw.lastGather
    return patch
  }
  const sameName=(a,b)=>a.toLowerCase()===b.toLowerCase()
  function encode(patches){return JSON.stringify({format:key,patches},null,2)}
  function decode(text){
    const data=JSON.parse(text)
    if(data?.format!==key||!Array.isArray(data.patches))throw Error('Choose a Six String Theory bank file.')
    const patches=data.patches.map(normalize)
    const names=new Set(factory.map(x=>x.patch.name.toLowerCase()))
    for(const p of patches){
      if(names.has(p.name.toLowerCase()))throw Error('Duplicate preset name in bank.')
      names.add(p.name.toLowerCase())
    }
    return patches
  }
  function read(storage){
    const raw=storage.getItem(key)
    return raw===null?[]:decode(raw)
  }
  function write(storage,previous,next){
    if(encode(read(storage))!==encode(previous))throw Error('My sounds changed in another tab. Refresh before saving.')
    const clean=decode(encode(next))
    storage.setItem(key,encode(clean))
    return clean
  }
  function merge(existing,incoming){
    const result=existing.slice()
    for(const patch of incoming){
      const match=result.find(p=>sameName(p.name,patch.name))
      if(!match)result.push(patch)
      else if(JSON.stringify(match)!==JSON.stringify(patch)){
        let n=2,name
        do{
          const suffix=' ('+(n++)+')'
          name=patch.name.slice(0,48-suffix.length)+suffix
        }while(result.some(p=>sameName(p.name,name))||factory.some(x=>sameName(x.patch.name,name)))
        result.push({...patch,name})
      }
    }
    return result
  }
  return {factory,normalize,sameName,encode,decode,read,write,merge,restoreRhythm}
}
