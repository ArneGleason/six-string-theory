// Loaded by the VST editor and the native score compiler. The browser
// instrument has no magnetic readout or performance interpreter.
function voiceFactory(sounds){
  const find=name=>sounds.find(entry=>entry.patch.name===name)
  // Only voice instruments whose identity benefits from this readout.
  // Leave the workshop references, tuned percussion and side-mode tests flat.
  const colours={
    'Nylon Parlor':[0,3.9], 'Steel String':[0,5.8], 'Concert Harp':[0,4.6],
    'Hammered Dulcimer':[0,5.5], 'Pizzicato':[0,3.6],
    'Flatwound':[6,2.9], 'Pick Bass':[5,6.6], 'Dry Pulse':[0,3.8],
    'Clipped Funk':[2,7.1], 'Octave Engine':[4,5.8],
    'Slow Bow':[0,4.1], 'String Choir':[0,4.4], 'Evening Bells':[0,5.6]
  }
  for(const [name,[pickup,tone]] of Object.entries(colours)){
    // Some factory patches are also the source for other presets.
    const entry=find(name)
    entry.patch={...entry.patch,pickup,tone}
  }
  const base=find('Bare Wire')
  function electric(name,about,settings){
    // Editor variations share an existing Sound slot, as user patches do.
    // Extending the stepped host list would retune old automation lanes.
    sounds.push({bank:'Electric',baseIndex:sounds.indexOf(base),about,
      patch:{...base.patch,sideModes:10,pressure:17,intonation:14,width:16,...settings,name}})
  }
  electric('Porch Light','Single-coil neck. Let the high strings ring over a moving thumb.',
    {pickup:3,tone:5.7,position:22,force:77,edge:47,ring:69,loss:42,stroke:'Economy',width:38})
  electric('Cut Wire','A slanted bridge single coil for short chord answers and open-string runs.',
    {pickup:1,tone:6.2,position:14,force:88,edge:80,ring:62,loss:31,balance:-23,gather:5,gap:7})
  electric('Iron Heel','Bridge humbucker with a firm downstroke. Try Tight Chug for palm-muted repeats.',
    {pickup:4,tone:6.5,position:15,force:114,edge:85,ring:67,loss:30,balance:-17,stroke:'Down',sideModes:7})
  electric('After Hours','Warm neck humbucker with light sustain. Try Legato or Fusion for the high answers.',
    {pickup:6,tone:4.2,position:19,edge:58,ring:84,loss:33,path:'Hold',feed:53,focus:1,
      stroke:'Economy',sideModes:13,spacing:38,vibDepth:28})

  // Amp gain, palm pressure (%), contact level, room, wet mix (%).
  // Leave space for the player's own damping on sustained and picked sounds.
  const finish={
    'Wire Bloom':       [0,  0,2,'Studio',14],
    'Rubber Core':      [0, 15,1,'Booth',7],
    'Porcelain':        [0,  0,1,'Small Hall',19],
    'Long Grain':       [0,  0,1,'Studio',18],
    'Silver Arc':       [0,  0,1,'Large Hall',24],
    'Copper Key':       [0,  0,1,'Small Hall',16],
    'Feather Tap':      [0,  0,0,'Small Hall',21],
    'Harmonic Touch':   [0,  0,1,'Studio',20],
    'Quick Swell':      [0,  0,0,'Studio',16],
    'Moving Touch':     [0,  0,1,'Small Hall',18],
    'Cedar Table':      [0,  0,1,'Booth',15],
    'Poly Keys':        [0,  0,1,'Booth',8],
    'Silver Sheet':     [0,  0,1,'Small Hall',17],

    'Nylon Parlor':     [0,  0,1,'Booth',17],
    'Steel String':     [0,  0,2,'Studio',20],
    'Concert Harp':     [0,  0,0,'Large Hall',31],
    'Hammered Dulcimer':[0,  0,1,'Small Hall',20],
    'Thumb Piano':      [0,  0,1,'Booth',14],
    'Pizzicato':        [0,  0,1,'Small Hall',15],

    'Flatwound':        [1,  0,1,'Booth',6],
    'Pick Bass':        [1.8,5,2,'Studio',9],
    'Dry Pulse':        [0, 32,1,'Dry',0],
    'Clipped Funk':     [2.6,12,2,'Booth',11],
    'Woodblock':        [0,  0,1,'Booth',9],
    'Octave Engine':    [3.2,0,1,'Booth',10],

    'Slow Bow':         [0,  0,0,'Small Hall',26],
    'String Choir':     [0,  0,0,'Large Hall',30],
    'Glass Organ':      [0,  0,0,'Large Hall',27],
    'Singing Rail':     [0,  0,0,'Small Hall',24],
    'Evening Bells':    [0,  0,1,'Large Hall',32],

    'Touch Carousel':   [0,  0,1,'Studio',13],
    'Pendulum':         [0,  0,1,'Studio',11],
    'Tide Pool':        [0,  0,1,'Small Hall',22],
    'Harmonic Ladder':  [0,  0,0,'Small Hall',19],
    'Loose Clock':      [0,  6,2,'Booth',12],
    'Everything Moves': [0,  0,1,'Studio',9],

    'Tin Roof':         [0,  0,1,'Booth',13],
    'Rubber Cathedral': [0,  0,1,'Large Hall',34],
    'Broken Chimes':    [0,  0,1,'Small Hall',21],
    'Glass Insects':    [0,  0,1,'Studio',12],
    'Bent Antenna':     [0,  0,0,'Small Hall',23],

    'Porch Light':      [1.6,0,1,'Studio',18],
    'Cut Wire':         [3.8,6,2,'Booth',12],
    'Iron Heel':        [7.2,14,2,'Booth',9],
    'After Hours':      [4.6,0,1,'Small Hall',22]
  }
  for(const entry of sounds){
    // Matched, uncoloured references keep the comparisons meaningful.
    const reference=entry.bank==='Workshop'||entry.bank==='Side modes'
    const [amp,palmMute,contactSounds,room,amount]=reference?[0,0,2,'Dry',0]:finish[entry.patch.name]
    entry.patch={pickup:0,tone:5,...entry.patch,amp,palmMute,contactSounds,space:{room,amount}}
  }
}

// Keep the diagnostic loops exact. Give the musical loops a played accent
// pattern and let the bass breathe before each new downbeat.
for(const [name,,,notes] of scores){
  if(name==='Bass steps')notes.forEach((note,i)=>{
    note[3]=[.93,.62,.79,.67,.87,.61,.82,.74][i%8]
    note[1]=[1.75,.86,1.42,.73][i%4]
  })
  if(name==='String crossing')notes.forEach((note,i)=>{
    note[3]=[.91,.62,.77,.95,.68,.58,.81,.61][i%8]
  })
  if(name==='Open voicings')notes.forEach((note,i)=>{note[3]=[.86,.71,.9,.76,.83][i]})
}
// Four new square scores exercise the same player logic as host MIDI.
const playerLoops={}
function playerLoop(name,bpm,notes,player,mode,choices){
  scores.push([name,bpm,4,notes])
  playerLoops[name]={player,mode}
  loopSounds[name]=choices
}
playerLoop('Tight Chug',112,[40,43,45,47].flatMap((root,i)=>[
  [8*i,5.94,[root,root+7,root+12],.96],
  [8*i+6,.47,[root],.79],[8*i+6.5,.47,[root],.61],[8*i+7,.84,[i===3?42:root+3],.92]
]),1,1,['Iron Heel','Cut Wire','Pick Bass'])
playerLoop('Travis Roll',98,[[40,47,52,55,59,64],[48,52,55,59,64],[43,47,50,55,59,67],[47,51,57,59,66]]
  .map((grip,i)=>[8*i,7.75,grip,[.7,.58,.76,.66][i]]),3,1,['Porch Light','Steel String','Nylon Parlor'])
// Two short questions, a longer answer and a descending resolution.
// Pin to the high E so a pressure change can carry into the next pitch.
playerLoop('Legato',92,[
  [[69,71,69,67,69],[1,.5,.5,1,3.8]],
  [[67,69,67,64,67,69],[1,.5,.5,1,.5,3.5]],
  [[71,74,71,69,71,74,76],[.5,.5,1,1,.5,.5,3.75]],
  [[69,71,69,66,69,66,64],[1,.5,.5,1,.5,.5,3]]
].flatMap(([line,durations],i)=>{
  let at=8*i
  return line.map((pitch,j)=>{
    const note=[at,durations[j],[pitch],j===0?.9:j===line.length-1?.86:.74,[5]]
    at+=durations[j]
    return note
  })
}),4,2,['After Hours','Porch Light','Bare Wire'])
playerLoop('Fusion',104,[[67,70,79],[69,72,81],[71,74,83],[66,69,78]].flatMap(([a,b,c],i)=>{
  const line=i===3?[a,b,c,b,a,b,a,64]:i===1?[a,b,c,b,a,c,b,a]:[a,b,c,b,a,b,c,b,a,b,c,b,a]
  return line.map((pitch,j)=>[8*i+j*.5,j===line.length-1?(i===3?3.75:7.7-j*.5):.5,[pitch],j%4?.78:.9,[5]])
}),6,1,['After Hours','Iron Heel','Cut Wire'])
Object.assign(loopSounds,{
  'Open voicings':['Across the Neck','Porch Light','String Choir'],
  'String crossing':['Cut Wire','Steel String','Touch Carousel'],
  'Bass steps':['Flatwound','Pick Bass','Dry Pulse'],
  'Held single':['Bare Wire','After Hours','Harmonic Ladder'],
  'Same pitch':['Porch Light','Side Pairs','Tide Pool'],
  'Seven against four':['Clipped Funk','Hammered Dulcimer','Broken Chimes'],
  'Re-pick':['Bare Wire','Iron Heel','Cut Wire'],
  'Fingerstyle':['Nylon Parlor','Porch Light','Concert Harp']
})

// One More Turn. The low E, G, A pickup and the late D–E answer keep
// coming back in different registers. A section is four bars long.
// Keep one pulse through the band changes. The last four bars ease home.
tour.name='One More Turn'
tour.tempo=[[1,112],[61,112],[63,105],[64,86],[65,72]]
Object.assign(tourTime,tourClock(tour))
const scene=(title,sound,player,mode,amp,trim,room,amount,patch={})=>
  [title,sound,trim,{room,amount},{palmMute:0,contactSounds:2,...patch,amp,space:{room,amount}},player,mode]
tour.sections=[
  scene('The pickup','Cut Wire',1,0,3.8,0.79,'Booth',12),
  scene('Bass reply','Pick Bass',2,2,1.8,1.26,'Studio',9),
  scene('Pocket','Clipped Funk',5,0,2.6,1.02,'Booth',11),
  scene('Upstrokes','Porch Light',5,2,2.1,0.75,'Studio',18),
  scene('Back porch','Steel String',3,1,0,1.17,'Studio',20),
  scene('Double stops','Porch Light',3,0,3.1,0.57,'Small Hall',15),
  scene('Open road','Iron Heel',1,0,5.1,0.63,'Booth',14),
  scene('The answer','After Hours',4,1,5.7,0.69,'Studio',26),
  scene('Cut time','Iron Heel',1,1,8.4,1.26,'Booth',9),
  scene('Two hands','After Hours',6,2,7.1,0.72,'Studio',19),
  scene('Half light','After Hours',4,2,4.6,0.6,'Small Hall',24,{tone:5.6}),
  scene('Glass bridge','Glass Tide',3,2,0,0.56,'Small Hall',26),
  scene('Six strings','Six Currents',3,0,0,0.9,'Studio',21),
  scene('All down','Iron Heel',1,2,6.3,0.66,'Booth',11),
  scene('One more turn','Cut Wire',1,0,4.6,0.8,'Studio',18),
  scene('Lights out','Porch Light',0,0,2.3,0.72,'Small Hall',26,{tone:4.1,gather:30,gap:18})
]
tour.notes=()=>{
  const notes=[]
  // Durations are eighths. Touching notes on a pinned string let the
  // interpreter choose between another pick, a hammer, a pull or a tap.
  function bar(n,...events){
    for(const [beat,len,pitches,v=.86,pin] of events){
      const keys=[].concat(pitches)
      notes.push([8*(n-1)+beat,len,keys,v,pin===undefined?undefined:keys.map(()=>pin)])
    }
  }
  const power=r=>[r,r+7,r+12]
  const em=[40,47,52,55,59,64],c=[48,52,55,59,64],g=[43,47,50,55,59,67],d=[50,57,62,66]
  const am=[45,52,55,60,64],b7=[47,51,57,59,66]
  function riff(n,high=false){
    const k=high?12:0
    bar(n,[0,.83,40,.98],[1.5,.46,43+k,.71],[2,1.26,45+k,.95],[3.5,.37,40,.58],
      [4,1.3,power(40),.94],[6.5,.47,50+k,.67],[7,.86,52+k,.92])
    bar(n+1,[0,1.72,power(43),.96],[2,.68,45+k,.71],[3,.43,43+k,.83],
      [4,1.64,power(40),.89],[6,.46,47,.6],[6.5,.44,50,.76],[7,.76,52,.99])
    bar(n+2,[0,1.2,40,.99],[1.5,.46,43+k,.67],[2,1.38,45+k,.93],
      [4,1.84,power(48),.82],[6,1.73,power(50),.94])
    bar(n+3,[0,2.71,power(40),.98],[3,.42,52+k,.63],[3.5,1.28,50+k,.88],
      [5,.72,47+k,.77],[6,1.12,40,.98],[7.5,.39,47,.56])
  }
  riff(1)
  for(const [i,r] of [40,43,45,47].entries()){
    bar(5+i,[0,1.3,r,.97],[1.5,.5,r+3,.72],[2,1.2,r+5,.88],[3.5,.38,r,.6],
      [4,1.6,r+12,.91],[6,.5,r+10,.68],[6.5,.5,r+12,.81],[7,.77,[42,44,46,51][i],.74])
  }
  const pocket=[[40,55,59,62,66],[45,55,61,64,69],[48,55,59,64,67],[47,57,63,66,71]]
  for(const [i,ch] of pocket.entries()){
    bar(9+i,[0,3.89,ch,.89],[4,.42,ch[0],.91],[5.5,1.32,ch.slice(1),.76],
      [7,.44,i===3?51:ch[0]+10,.77],[7.5,.41,i===3?52:ch[0]+12,.94])
    bar(13+i,[0,3.92,ch,.85],[4,3.75,i===3?b7:ch,.76])
  }
  for(const [i,ch] of [em,c,g,d].entries()){
    bar(17+i,[0,5.95,ch,.76],[6,.5,[64,64,67,66][i],.81],[6.5,.5,[67,67,69,67][i],.72],
      [7,.82,[69,67,67,66][i],.88])
    bar(21+i,[0,3.91,ch,.83],[4,1.4,[[59,67],[55,64],[59,67],[57,66]][i],.91],
      [5.5,.5,[67,64,67,66][i],.66],[6,1.69,[69,67,71,64][i],.93])
  }
  const chords=[em,c,g,d]
  for(const [i,ch] of chords.entries())
    bar(25+i,[0,5.9,ch,.87],[6,.48,55,.76],[6.5,.5,57,.87],[7,.8,[59,60,62,66][i],.93])
  // The answer starts late in bar two and pushes ahead in bar three.
  for(const [i,root] of [64,64,67,66].entries()){
    const lift=[0,.5,0,.5][i]
    bar(29+i,[lift,1.43-lift,root,.89,5],[1.5,.5,root+[3,3,2,1][i],.69,5],
      [2,i===1?3.42:2.42,root+5,.91,5])
    if(i===1)bar(30,[5.5,.5,72,.71,5],[6,1.84,71,.88,5])
    else if(i===3)bar(32,[4.5,.5,69,.71,5],[5,.5,67,.68,5],[5.5,.5,66,.76,5],[6,1.41,64,.96,5])
    else bar(29+i,[5,.46,root+3,.71,5],[5.5,.48,root+2,.66,5],[6,1.87,i===0?71:74,.9,5])
  }
  for(const [i,r] of [40,40,43,45].entries()){
    bar(33+i,[0,i===1?2.78:3.82,power(r),.98],[4,1.37,power(r+3),.88],[5.5,1.26,power(r+5),.98])
    if(i===1)bar(34,[3,.42,52,.85])
    if(i%2===0)bar(33+i,[7,.4,r,.81],[7.5,.37,r,.66])
    else bar(33+i,[7,.61,[r+12,r+19],.89])
  }
  for(const [i,[a,b,t]] of [[67,71,79],[69,72,81],[67,71,78],[66,69,78]].entries()){
    const line=i===3?[a,b,t,b,a,b,t,b,a]:[a,b,t,b,a,b,t,b,a,t,b,a,t,b,a]
    line.forEach((pitch,j)=>bar(37+i,[.5*j,j===line.length-1?7.72-.5*j:.5,pitch,j%4?.76:.88,5]))
  }
  for(const [i,[a,b,t]] of [[67,69,71],[69,71,72],[71,74,76],[66,67,69]].entries()){
    bar(41+i,[0,1,a,.88,5],[1,.5,b,.72,5],[1.5,.5,a,.78,5],[2,1,b,.76,5],
      [3,2.73,t,.92,5],[6,.5,b,.74,5],[6.5,1.26,a,.82,5])
  }
  for(const [i,ch] of [em,c,am,b7].entries()){
    bar(45+i,[0,7.73,ch,.75])
    bar(49+i,[0,3.89,ch,.81],[4,1.48,[64,64,69,66][i],.93],[5.5,.5,67,.72],[6,1.7,[69,67,64,63][i],.83])
  }
  for(const [i,r] of [40,48,43,50].entries())
    bar(53+i,[0,[5.8,4.76,5.8,3.83][i],power(r),.86],
      [i===1?5.5:6,i===1?2.34:1.8,power([43,50,45,47][i]),.92])
  riff(57,true)
  bar(61,[0,1.35,40,.9],[1.5,.48,43,.65],[2,1.7,45,.88],[4,3.7,em,.74])
  bar(62,[0,3.55,c,.77],[4,1.35,[55,62],.71],[5.5,.46,59,.58],[6,1.6,[55,64],.83])
  bar(63,[0,2.75,am,.76],[3,.47,50,.7],[3.5,1.88,b7,.84],[6.5,.5,62,.71],[7,.94,64,.89])
  bar(64,[0,7.33,[40,47,52,56,59,66],.81])
  return notes
}
