// 128-frame stereo captures from the VST3 smoke host, in benchmark order.
import {readFileSync} from 'node:fs'
const names=['Wire Bloom','Six Bridges','Everything Moves']
const size=48000*10*2
function read(file) {
  const data=readFileSync(file)
  if(data.length!==size*6*4) throw Error('Expected six ten-second stereo renders')
  return new Float32Array(data.buffer,data.byteOffset,size*6)
}
function compare(label,a,b) {
  let peak=0, energy=0, ref=0, changed=0
  for(let i=0;i<a.length;i++){
    const d=Math.abs(a[i]-b[i])
    if(!Number.isFinite(d)) throw Error('Invalid sample')
    if(d) changed++
    energy+=d*d
    ref+=a[i]*a[i]
    peak=Math.max(d,peak)
  }
  console.log(label,{changed,peak,rms:Math.sqrt(energy/a.length),relativeDB:10*Math.log10(energy/ref)})
}
const before=read(process.argv[2]),after=read(process.argv[3])
for(let i=0;i<6;i++){
  const block=data=>data.subarray(i*size,(i+1)*size)
  const name=names[i>>1]
  compare(name+(i%2?' Economy':' Full'),block(before),block(after))
  if(i%2) compare(name+' Full vs Economy',after.subarray((i-1)*size,i*size),block(after))
}
