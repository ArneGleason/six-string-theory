// One pointer owns a dial until release, cancellation or focus loss.
// Use screen-space deltas so a resize or a change of precision can't
// reinterpret the distance already travelled.
function bindDialDrag(dial,min,max,read,turn,begin=()=>{},end=()=>{}){
  let drag=null
  function finish(e){
    if(!drag||(e.pointerId!=null&&e.pointerId!==drag.id))return
    const {id}=drag
    drag=null
    window.removeEventListener('blur',finish)
    if(dial.hasPointerCapture(id))dial.releasePointerCapture(id)
    dial.classList.remove('turning')
    end()
  }
  dial.onpointerdown=e=>{
    if(e.button!==0||drag)return
    e.preventDefault()
    dial.focus({preventScroll:true})
    dial.setPointerCapture(e.pointerId)
    drag={id:e.pointerId,y:e.clientY,value:read()}
    dial.classList.add('turning')
    window.addEventListener('blur',finish)
    begin()
  }
  dial.onpointermove=e=>{
    if(!drag||e.pointerId!==drag.id)return
    const delta=drag.y-e.clientY
    if(!delta)return
    drag.y=e.clientY
    drag.value=Math.max(min,Math.min(max,drag.value+delta*(max-min)/(e.shiftKey?640:144)))
    turn(drag.value)
  }
  dial.onpointerup=dial.onpointercancel=dial.onlostpointercapture=dial.onblur=finish
  dial.ondragstart=()=>false
}
