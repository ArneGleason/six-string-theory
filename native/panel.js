// Keep the panel and its pinned footer at the same scale. Only the panel
// scrolls, so controls remain reachable even in short host windows.
let instrumentScale=1
function setupPanel(){
  const surface=$('instrument'),face=surface.querySelector('main'),footer=surface.querySelector('footer')
  const viewport=$('panelScroll'),bounds=$('panelBounds'),scale=$('editorScale')
  const rail=$('panelRail'),thumb=$('panelThumb'),cues=$('scrollCues')
  let limit=0,travel=0,drag=null,remainder=0
  function updateScroll(){
    const top=Math.max(0,Math.min(limit,viewport.scrollTop))
    cues.classList.toggle('above',top>.5)
    cues.classList.toggle('below',limit-top>.5)
    rail.setAttribute('aria-valuenow',Math.round(top))
    thumb.style.transform='translateY('+(limit?top*travel/limit:0)+'px)'
  }
  function finish(e){
    if(!drag||(e.pointerId!=null&&drag.id!==e.pointerId))return
    const {id}=drag
    drag=null
    if(rail.hasPointerCapture(id))rail.releasePointerCapture(id)
    rail.classList.remove('dragging')
    window.removeEventListener('blur',finish)
  }
  function layout(){
    if(!surface.clientWidth)return
    instrumentScale=surface.clientWidth/face.offsetWidth
    face.style.transform=footer.style.transform='scale('+instrumentScale+')'
    const foot=footer.getBoundingClientRect().height
    surface.style.setProperty('--foot',Math.round(foot)+'px')
    bounds.style.height=(Math.ceil(face.getBoundingClientRect().height+foot)-Math.round(foot))+'px'
    footer.style.setProperty('--controller-height',Math.max(180,viewport.clientHeight/instrumentScale-8)+'px')
    scale.options[0].textContent=Math.round(instrumentScale*100)+'%'
    scale.selectedIndex=0
    const height=viewport.clientHeight
    limit=Math.max(0,viewport.scrollHeight-height)
    // Leave a visible trough even if only a sliver of content is hidden.
    const length=limit?Math.max(40,Math.min(height*.87,height*height/(height+limit))):height
    travel=height-length
    if(drag)finish({})
    rail.hidden=!limit
    rail.setAttribute('aria-valuemax',limit)
    thumb.style.height=length+'px'
    updateScroll()
    repaintEditor()
  }
  scale.onchange=()=>{
    const height=(face.getBoundingClientRect().height+footer.getBoundingClientRect().height)/instrumentScale
    if(scale.selectedIndex)sendNative({type:'editorSize',percent:+scale.value,height})
    scale.selectedIndex=0
  }
  viewport.addEventListener('scroll',updateScroll,{passive:true})
  // Reveal an explicitly opened drawer without following live parameters.
  face.addEventListener('click',e=>{
    const button=e.target.closest('button[aria-expanded=true]')
    if(!button)return
    const drawer=button.matches('.modButton')?$('modPanel'):button.closest('.macroActions')?$('details'):null
    if(!drawer||drawer.hidden)return
    layout()
    const excess=drawer.getBoundingClientRect().bottom-viewport.getBoundingClientRect().bottom
    if(excess>0)viewport.scrollTop+=Math.ceil(excess)+20
  })
  surface.addEventListener('dragstart',e=>e.preventDefault())
  // Route trackpad and wheel input over the entire instrument, including
  // sliders and the footer. The controller popover has its own scroll area.
  surface.addEventListener('wheel',e=>{
    if(!limit||!e.deltaY||e.ctrlKey||e.target.closest('#pitchPanel'))return
    if(!e.cancelable&&viewport.contains(e.target))return
    e.preventDefault()
    if(drag||surface.querySelector('.turning,input[type=range]:active'))return
    const unit=e.deltaMode===1?16:e.deltaMode===2?viewport.clientHeight:1
    const next=Math.max(0,Math.min(limit,viewport.scrollTop+e.deltaY*unit+remainder))
    viewport.scrollTop=next
    // Some WebViews round each scroll to a device pixel.
    remainder=next-viewport.scrollTop
  },{passive:false})
  const page=()=>Math.round(viewport.clientHeight*.85)
  rail.onpointerdown=e=>{
    if(e.button!==0||drag||!limit)return
    e.preventDefault()
    rail.focus({preventScroll:true})
    const {top,bottom}=thumb.getBoundingClientRect()
    if(e.clientY<top||e.clientY>bottom){
      viewport.scrollTop+=e.clientY<top?-page():page()
      return
    }
    rail.setPointerCapture(e.pointerId)
    drag={id:e.pointerId,y:e.clientY,start:viewport.scrollTop}
    rail.classList.add('dragging')
    window.addEventListener('blur',finish)
  }
  rail.onpointermove=e=>{
    if(drag&&drag.id===e.pointerId)viewport.scrollTop=drag.start+(e.clientY-drag.y)*limit/travel
  }
  rail.onpointerup=rail.onpointercancel=rail.onlostpointercapture=rail.onblur=finish
  rail.onkeydown=e=>{
    const top=viewport.scrollTop
    const targets={ArrowUp:top-32,ArrowDown:top+32,PageUp:top-page(),PageDown:top+page(),Home:0,End:limit}
    if(!Object.hasOwn(targets,e.key))return
    e.preventDefault()
    viewport.scrollTop=targets[e.key]
  }
  const size=new ResizeObserver(layout)
  for(const el of [surface,face,footer])size.observe(el)
  layout()
}

// Use the display frame's note events, never the preview drawing or the
// remaining string energy. A short hold keeps a single sample visible.
function pulseLight(element,hold){
  clearTimeout(element.lightTimer)
  element.classList.add('lit')
  element.lightTimer=setTimeout(()=>element.classList.remove('lit'),hold)
}
function showActivity({inputHit,auditionHit,playerHit}){
  if(inputHit||auditionHit){
    const lamp=$('activity')
    // Live input wins when the user plays along with a loop.
    lamp.classList.toggle('audition',!inputHit)
    pulseLight(lamp,65)
  }
  if(playerHit)pulseLight($('playerStrip'),50)
}
