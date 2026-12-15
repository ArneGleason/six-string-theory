// Optional macOS probe. Track only WebKit helpers that appear after launch.
// Their identity is inferred by time, so run with other applications idle.
import {execFileSync,spawn} from 'node:child_process'
import {createInterface} from 'node:readline'
import {performance} from 'node:perf_hooks'
function helpers(){
  const rows=execFileSync('/bin/ps',['-axo','pid=,time=,rss=,comm='],{encoding:'utf8'})
  const result=new Map()
  for(const line of rows.split('\n')){
    const match=line.match(/^\s*(\d+)\s+([\d.:]+)\s+(\d+)\s+.*WebKit\.framework.*com\.apple\.WebKit\.(\w+)$/)
    if(!match)continue
    const [,pid,clock,rss,name]=match
    const cpu=clock.split(':').reduce((sum,n)=>60*sum+(+n),0)
    result.set(pid,[name,cpu,rss/1024])
  }
  return result
}
const existing=helpers(),start=performance.now()
const probe=spawn(process.argv[2],[process.argv[3]],{stdio:['ignore','pipe','inherit']})
let phase
const lines=createInterface({input:probe.stdout})
lines.on('line',line=>{
  const now=performance.now()
  console.log(((now-start)/1000).toFixed(2),line)
  if(!line.startsWith('begin ')&&!line.includes('CPU %'))return
  const added=new Map([...helpers()].filter(([pid])=>!existing.has(pid)))
  if(line.startsWith('begin ')){
    phase={now,added}
    return
  }
  if(phase.added.size!==added.size||[...added.keys()].some(pid=>!phase.added.has(pid))){
    console.log('Helper set changed during measurement')
    return
  }
  let total=0
  for(const [pid,[name,cpu,rss]] of added){
    const percent=1e5*(cpu-phase.added.get(pid)[1])/(now-phase.now)
    total+=percent
    console.log(' ',name,'CPU %',percent.toFixed(2),'RSS MiB',rss.toFixed(1))
  }
  console.log('  Helpers CPU %',total.toFixed(2))
})
probe.on('close',code=>{process.exitCode=code??1})
