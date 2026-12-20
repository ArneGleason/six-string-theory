// Compile the existing factory, including its derived sounds, into immutable data.
import {readFileSync, writeFileSync} from 'node:fs'
const code = ['engine','perform','lessons'].map(n =>
  readFileSync(new URL('../src/'+n+'.js', import.meta.url),'utf8')).join('\n')
const extra=readFileSync(new URL('repertoire.js',import.meta.url),'utf8')
const {factory,ranges,tour,scores,sequence,tourSequence,chapters,playerLoops} = Function(code+'\n'+extra+';return {tour,playerLoops,chapters:theoryLessons(),scores,sequence,tourSequence,factory:presetStore().factory,ranges:sixStringModel().ranges}')()
const choices = {
  source:['Pluck','Strike'], path:['Off','Hold','Climb','Feedback'],
  upperBeats:['Original','Smooth','Slow'], damping:['Normal','Held only','Fretted only'],
  damper:['Manual','Hold','Timed touch','Full stop'], body:['Off','Shared','Separate'],
  stroke:['Alternate','Down','Up','Economy']
}
const keys = [...Object.keys(ranges),'octave','gather','bendUp','bendDown','bendSpread','vibRate','vibDepth',...Object.keys(choices)]
const limits={...ranges,octave:[-2,0],gather:[0,30],bendUp:[0,24],bendDown:[0,36],
  bendSpread:[0,100],vibRate:[.5,12],vibDepth:[0,200]}
const fields=keys.map(k=>{
  const choicesForKey=choices[k]||[]
  const [lo,hi]=limits[k]??[0,choicesForKey.length-1]
  return '{"'+k+'",&Patch::'+k+','+lo+','+hi+','+JSON.stringify(choicesForKey).replace('[','{').replace(']','}')+'}'
})
const rooms=['Dry','Booth','Studio','Small Hall','Large Hall']
function row({bank,patch:p}){
  const values = keys.map(k=>{
    const v = choices[k] ? choices[k].indexOf(p[k]) : k==='volume'?75:p[k]
    if(!Number.isFinite(v) || (choices[k] && v<0)) throw Error(p.name+' '+k)
    return v
  })
  const mods = Object.entries(p.mods).filter(([,m])=>m.enabled && m.amount>0).map(([k,m])=>{
    if(!ranges[k]) throw Error(k)
    const mode = ['Straight','Invert','Mix'].indexOf(m.mode)+1
    return '{&Patch::'+k+','+[...ranges[k],m.amount,m.speed??0,mode].join(',')+'}'
  })
  return '{'+[JSON.stringify(bank),JSON.stringify(p.name),'{'+values.join(',')+'}', '{'+mods.join(',')+'}',p.pickup??0,p.tone??5,p.amp??0,p.palmMute??0,p.contactSounds??2,rooms.indexOf(p.space?.room??'Dry'),p.space?.amount??0].join(',')+'}'
}
// Export time in seconds, keeping the score independent of the host rate.
const scale=1e9
const cues=[],sections=[],tables=[]
const songs=[...scores.map((_,i)=>sequence(i,scale)),tourSequence(scale)]
// Guide chapters reuse the browser's five-second scenes and note pins.
let part=16
for(const [,scenes] of chapters){
  const events=[]
  let serial=0
  scenes.forEach((scene,i)=>{
    const patch={...factory[0].patch,path:'Off',feed:0,ring:90,width:0,sideModes:0,...scene.patch}
    events.push({type:'patch',part:part++,at:i*5*scale,value:patch,trim:.7,space:{room:'Dry',amount:0}})
    for(const [start,duration,pitches,pin] of scene.score){
      const notes=[].concat(pitches).map(pitch=>({pitch,pin,velocity:.83,id:serial++}))
      events.push({type:'on',at:(5*i+start)*scale,notes})
      for(const n of notes)events.push({type:'off',at:(5*i+start+duration)*scale,id:n.id})
    }
  })
  songs.push({events:events.sort((a,b)=>a.at-b.at),frames:scenes.length*5*scale})
}
const tracks=songs.map((song,index)=>{
  const ids=new Map(),events=[]
  for(const e of song.events){
    const time=e.at/scale
    if(e.type==='patch'){
      const [, , , , ,player=0,mode=0]=index===scores.length?tour.sections[e.part]:[]
      if(index===scores.length)sections.push(events.length)
      const room=rooms.indexOf(e.space.room)
      cues.push('{'+[row({bank:'Tour',patch:e.value}),e.trim,room,e.space.amount*.01,player,mode].join(',')+'}')
      events.push([time,e.part,0,0,0,-1])
    }else if(e.type==='on'){
      e.notes.forEach((note,i)=>{
        const id=100000+ids.size
        ids.set(note.id,{key:note.pitch,id})
        events.push([time,-1,note.pitch,id,note.velocity,note.pin??-1,Number(i===e.notes.length-1)])
      })
    }else{
      const {key,id}=ids.get(e.id)
      events.push([time,-1,key,id,0,-1])
    }
  }
  tables.push('inline constexpr Event score'+index+'[]={'+events.map(e=>'{'+e.join(',')+'}').join(',\n')+'};')
  const loop=playerLoops[song.name]
  return '{score'+index+','+[events.length,song.frames/scale,loop?.player??0,loop?.mode??0,song.bpm??0].join(',')+'}'
})
writeFileSync(process.argv[2],`#pragma once
namespace sst {
struct Patch { double ${keys.join(', ')}; };
struct Mod { double Patch::*key; double low, high, depth, speed; int pattern; };
struct Sound { const char *bank, *name; Patch patch; Mod mods[${keys.length+1}]; int pickup=0; double tone=5,amp=0,palmMute=0; int contactSounds=2,room=0; double wet=0; };
struct Field { const char* name; double Patch::*key; double low,high; const char* choices[5]; };
inline constexpr Field fields[] = {
${fields.join(',\n')}
};
inline constexpr Sound sounds[] = {
${factory.filter(s=>s.baseIndex===undefined).map(row).join(',\n')}
};
inline constexpr Sound variations[] = {
${factory.filter(s=>s.baseIndex!==undefined).map(row).join(',\n')}
};
struct Event { double time; int part,key,id; double velocity; int pin; bool last=false; };
inline constexpr int tourIndex=${scores.length};
struct Track { const Event* events; int length; double duration; int player=0,mode=0; double bpm=0; };
struct Cue { Sound sound; double trim; int room; double wet; int player,mode; };
${tables.join('\n')}
inline constexpr Track tracks[]={${tracks.join(',')}};
inline constexpr Cue cues[]={${cues.join(',\n')}};
inline constexpr int sections[]={${sections.join(',')}};
}
`)
