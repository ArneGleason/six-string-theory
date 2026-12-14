import {readFileSync} from 'node:fs'
import {cpus} from 'node:os'
import {performance} from 'node:perf_hooks'
import assert from 'node:assert/strict'

const read=n=>readFileSync(new URL('../src/'+n+'.js',import.meta.url),'utf8')
const engine=read('engine'),perform=read('perform')
const load=src=>Function(src+'\n'+perform+'\nreturn {Instrument:sixStringModel().Instrument,factory:factorySounds(),sequence,scores}')()
const next=load(engine)
const file=process.env.SIX_REFERENCE??new URL('../test/fixtures/engine-0143.js',import.meta.url)
const base=load(readFileSync(file,'utf8'))
const patch=name=>next.factory.find(x=>x.patch.name===name).patch
const testCases=[
  ['Idle','Bare Wire',-1],['Single','Wire Bloom',3],['Six dry','Bare Wire',0],
  ['Picking','Touch Carousel',1],['Shared','Silver Sheet',0],['Separate','Tin Roof',0],
  ['All mods','Everything Moves',0]
]
function performanceTest(){
  const rate=48000,size=128,rounds=9
  console.log(process.version,cpus()[0].model,'48 kHz stereo, 128 frames. Median ms per second of audio.')
  const cases=[['0143',base,false],['Full',next,false],['Economy',next,true]]
  console.log('Workload     0143     Full     Econ    Full saving   Extra saving')
  for(const [label,name,index] of testCases){
    const options=cases.map(([,model,economy])=>{
      const song=index<0?null:model.sequence(index,rate)
      const l=new Float32Array(size),r=new Float32Array(size)
      return ()=>{
        const s=new model.Instrument(rate,{...patch(name),economy})
        if(song)s.message({type:'start',song})
        const start=performance.now()
        for(let i=0;i<rate;i+=size)s.render(l,r)
        return performance.now()-start
      }
    })
    const samples=options.map(()=>[])
    for(let rep=-3;rep<rounds;rep++)for(let i=0;i<options.length;i++){
      const k=(i+rep+options.length)%options.length
      const ms=options[k]()
      if(rep>=0)samples[k].push(ms)
    }
    const result=samples.map(a=>a.sort((x,y)=>x-y)[Math.floor(rounds/2)])
    const [old,full,eco]=result
    console.log(label.padEnd(10),...result.map(n=>n.toFixed(2).padStart(7)),Math.round(100*(1-full/old))+'%',Math.round(100*(1-eco/full))+'%')
  }
}
function verify(){
  let frames=0
  for(const rate of [44100,48000,96000]){
    const size=128
    for(const {patch:p} of next.factory){
      // The reference predates beat curves, string spread and octave shift.
      const mods=Object.fromEntries(Object.entries(p.mods).filter(([,m])=>!m.mode))
      const models=[base,next].map(m=>new m.Instrument(rate,{...p,mods,octave:0,upperBeats:'Original'}))
      const outputs=models.map(()=>[new Float32Array(size),new Float32Array(size)])
      const both=message=>models.forEach(s=>s.message(structuredClone(message)))
      // Compare fresh attacks and sustained notes to 0143. Leave the
      // high string free for the late release check. Replacing a ringing
      // string now intentionally differs and has dedicated waveform tests.
      const song=next.sequence(0,rate)
      song.events[0].notes.pop()
      both({type:'start',song})
      for(let i=0;i<Math.ceil(rate*1.3/size);i++){
        if(i===79)both({type:'patch',value:{pan:30,spacing:177,position:23,stiffness:75,loss:17,pressure:28,body:'Shared',coupling:67}})
        if(i===150)both({type:'patch',value:{touching:true,point:50,sideModes:150,body:'Separate'}})
        if(i===178)both({type:'patch',value:{touching:false,body:'Off'}})
        if(i===217)both({type:'on',notes:[{pitch:64,pin:5,id:300,velocity:.9}]})
        if(i===236)both({type:'off',id:300})
        if(i===264)both({type:'stop'})
        models.forEach((s,j)=>s.render(...outputs[j]))
        for(let ch=0;ch<2;ch++){
          const a=outputs[0][ch],b=outputs[1][ch]
          if(!Buffer.from(a.buffer).equals(Buffer.from(b.buffer))){
            const j=a.findIndex((x,k)=>!Object.is(x,b[k]))
            assert.fail([p.name,rate,i,ch,j,a[j],b[j]].join(' '))
          }
        }
        frames+=size
      }
    }
  }
  console.log('Fresh attacks and sustain in Full at written pitch with Original upper beats and spread off match 0143 on both channels for '+frames+' stereo frames across '+next.factory.length+' sounds at 44.1, 48 and 96 kHz.')
}
if(process.argv.includes('--verify'))verify()
else performanceTest()
