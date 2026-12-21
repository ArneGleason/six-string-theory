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
    sounds.push({bank:'Electric',about,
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

  electric('Angle Iron','Clean neck single coil with slowly shifting upper partials. Try either Crosscut line.',
    {pickup:3,tone:6.6,position:16,force:73,edge:71,ring:43,loss:42,balance:-3,width:16,
      sideModes:168,spacing:62,upperBeats:'Slow',pressure:42,
      mods:{spacing:{enabled:true,amount:41,speed:.17},pressure:{enabled:true,amount:74,speed:.23}}})
  electric('Signal Flare','A driven bridge pickup with a broad sweep. Hold two notes for Split Bend.',
    {pickup:4,tone:3.7,position:19,force:86,edge:66,ring:83,loss:31,path:'Hold',feed:56,focus:1,width:34})
  electric('Endless Line','Dark neck humbucker and a long singing fundamental. Join notes for Glissando.',
    {pickup:6,tone:2.6,position:25,force:74,edge:45,ring:94,loss:24,path:'Hold',feed:74,focus:1,stroke:'Economy'})

  for(const entry of sounds){
    if(entry.bank==='Bass & rhythm')entry.bank=['Flatwound','Pick Bass'].includes(entry.patch.name)?'Bass':'Rhythm'
  }
  function bass(name,parent,about,settings){
    sounds.push({bank:'Bass',about,
      patch:{...find(parent).patch,...settings,name}})
  }
  bass('Upright','Flatwound','Pizzicato over the fingerboard. A big shared wooden body answers the pluck.',
    {pickup:0,tone:4.5,position:33,force:112,edge:46,ring:50,loss:81,stiffness:20,pressure:16,
      intonation:12,sideModes:9,spacing:44,body:'Shared',substance:0,size:66,thickness:5.7,
      coupling:53,bodyMix:56,spread:38,width:8,stroke:'Down'})
  bass('P Bass Drive','Pick Bass','A P-style growl with a firm centre. Dig in to push the combo into breakup.',
    {pickup:5,tone:5.9,position:19,force:110,edge:72,ring:65,loss:55,stiffness:34,
      pressure:11,sideModes:3,width:0,balance:-15})

  // One stable order for the editor, the host Sound lane and the score compiler.
  // Keep the other banks in their original order between Bass and Originals.
  const rank={Electric:0,Bass:1,Originals:3}
  sounds.sort((a,b)=>(rank[a.bank]??2)-(rank[b.bank]??2))

  // Amp, palm %, contact, room, room %, then optional [preset, amount %].
  // Use the menu names here so moving a recipe never changes its meaning.
  const finish={
    // Originals. Let the partials move through a slow sweep or echo.
    'Wire Bloom':       [0,  0,2,'Studio',14,     ['Slow Drift',27],['Dotted 1/8 Stereo',16]],
    'Rubber Core':      [0, 15,1,'Booth',7],
    'Porcelain':        [0,  0,1,'Small Hall',19, null,['Clean 1/8',14]],
    'Long Grain':       [0,  0,1,'Studio',18,     ['Wide Stereo',23]],
    'Silver Arc':       [0,  0,1,'Large Hall',24, null,['Tape 1/4',19]],
    'Copper Key':       [0,  0,1,'Small Hall',16, null,['Digital Slap',11]],
    'Feather Tap':      [0,  0,0,'Small Hall',21, ['Slow Drift',18],['Tape 1/4',23]],
    'Harmonic Touch':   [0,  0,1,'Studio',20,     null,['Dotted 1/8 Mono',19]],
    'Quick Swell':      [0,  0,0,'Studio',16,     ['Classic Four',32],['Clean 1/8',17]],
    'Moving Touch':     [0,  0,1,'Small Hall',18, null,['Quarter Triplet',21]],
    'Cedar Table':      [0,  0,1,'Booth',15],
    'Poly Keys':        [0,  0,1,'Booth',8,       ['Classic Four',39]],
    'Silver Sheet':     [0,  0,1,'Small Hall',17, ['Wide Stereo',26]],

    // Acoustic instruments keep their own attacks and the room's early reflections.
    'Nylon Parlor':     [0,  0,1,'Booth',17],
    'Steel String':     [0,  0,2,'Studio',20],
    'Concert Harp':     [0,  0,0,'Large Hall',31],
    'Hammered Dulcimer':[0,  0,1,'Small Hall',20],
    'Thumb Piano':      [0,  0,1,'Booth',14,      null,['Dotted 1/8 Stereo',18]],
    'Pizzicato':        [0,  0,1,'Small Hall',15],

    // Keep bass transients centred. More movement on the upper rhythmic voices.
    'Flatwound':        [1,  0,1,'Booth',6],
    'Pick Bass':        [1.8,5,2,'Studio',9],
    'Upright':          [0,  0,1,'Studio',15],
    'P Bass Drive':     [8.2,0,1,'Dry',0],
    'Dry Pulse':        [0, 32,1,'Dry',0],
    'Clipped Funk':     [2.6,12,2,'Booth',11,     ['Funk Sweep',49]],
    'Woodblock':        [0,  0,1,'Booth',9,       null,['Digital Slap',15]],
    'Octave Engine':    [3.2,0,1,'Booth',10,      ['Classic Four',26]],

    'Slow Bow':         [0,  0,0,'Small Hall',26, ['Slow Drift',21]],
    'String Choir':     [0,  0,0,'Large Hall',30, ['Wide Stereo',19]],
    'Glass Organ':      [0,  0,0,'Large Hall',27, ['Classic Four',42]],
    'Singing Rail':     [0,  0,0,'Small Hall',24, null,['Tape 1/4',34]],
    'Evening Bells':    [0,  0,1,'Large Hall',32, null,['Quarter Triplet',13]],

    'Touch Carousel':   [0,  0,1,'Studio',13,     ['Funk Sweep',28],['Clean 1/8',18]],
    'Pendulum':         [0,  0,1,'Studio',11,     null,['Dotted 1/8 Mono',30]],
    'Tide Pool':        [0,  0,1,'Small Hall',22, ['Wide Stereo',31],['Tape 1/4',25]],
    'Harmonic Ladder':  [0,  0,0,'Small Hall',19, null,['Dotted 1/8 Stereo',27]],
    'Loose Clock':      [0,  6,2,'Booth',12,      null,['Quarter Triplet',24]],
    'Everything Moves': [0,  0,1,'Studio',9],

    'Tin Roof':         [0,  0,1,'Booth',13,      null,['Clean 1/8',21]],
    'Rubber Cathedral': [0,  0,1,'Large Hall',34, ['Slow Drift',34]],
    'Broken Chimes':    [0,  0,1,'Small Hall',21, null,['Quarter Triplet',32]],
    'Glass Insects':    [0,  0,1,'Studio',12,     null,['Dotted 1/8 Stereo',35]],
    'Bent Antenna':     [0,  0,0,'Small Hall',23, ['Classic Four',53],['Tape 1/4',22]],

    // Country slap, post-punk syncopation, dry chug and a smoky fusion lead.
    'Porch Light':      [1.6,0,1,'Studio',18,     null,['Digital Slap',17]],
    'Cut Wire':         [3.8,6,2,'Booth',12,      null,['Dotted 1/8 Stereo',34]],
    'Iron Heel':        [7.2,14,2,'Booth',9],
    'After Hours':      [4.6,0,1,'Small Hall',22, ['Slow Drift',22],['Tape 1/4',25]],
    'Angle Iron':       [.6,0,1,'Studio',14],
    'Signal Flare':     [7.6,0,1,'Studio',16,     ['Classic Four',31],['Dotted 1/8 Mono',20]],
    'Endless Line':     [8.4,0,1,'Small Hall',24, ['Wide Stereo',18],['Tape 1/4',38]]
  }
  for(const entry of sounds){
    // Matched, uncoloured references keep the comparisons meaningful.
    const reference=entry.bank==='Workshop'||entry.bank==='Side modes'
    const [amp,palmMute,contactSounds,room,amount,phase,delay]=reference?[0,0,2,'Dry',0]:finish[entry.patch.name]
    entry.patch={pickup:0,tone:5,...entry.patch,amp,palmMute,contactSounds,space:{room,amount}}
    for(const [id,label,home,menu] of outputEffects){
      const choice=id.startsWith('phase')?phase:delay
      const value=!choice?home:menu?menu.indexOf(choice[0]):choice[1]
      if(!(value>=0&&value<(menu?.length??101)))throw Error(entry.patch.name+' '+label)
      entry.patch[id]=value
    }
  }
}

// VST scores use eighth-note units. Leave the diagnostic loops, the
// pinned fingerstyle arrangement and the browser scores intact.
// Em(add9), Dadd9/F# and Cadd9/E move the bass E–F#–E, then B7sus4 to B7(b9).
const openGrips=[
  [40,47,52,55,59,66],[42,45,50,57,62,64],[40,48,52,55,62,64],
  [47,54,57,59,64],[47,51,57,60,66]
]
// B-flat minor. Let the ninth ring and answer it over G-flat and D-flat.
const crossing=[
  46,53,61,72,65,61,56,65, 42,49,58,65,60,58,53,60,
  41,49,56,63,65,61,56,63, 44,51,58,66,61,58,60,51
]
for(const [name,,,notes] of scores){
  if(name==='Bass steps')notes.forEach((note,i)=>{
    note[3]=[.93,.62,.79,.67,.87,.61,.82,.74][i%8]
    note[1]=[1.75,.86,1.42,.73][i%4]
  })
  if(name==='String crossing')notes.forEach((note,i)=>{
    note[2]=[crossing[i]]
    note[3]=[.91,.62,.77,.95,.68,.58,.81,.61][i%8]
  })
  if(name==='Open voicings')notes.forEach((note,i)=>{
    note[2]=openGrips[i]
    note[3]=[.86,.71,.9,.76,.83][i]
  })
}
// Square scores exercise the same player logic as host MIDI.
const playerLoops={}
function playerLoop(name,bpm,notes,player,mode,choices){
  scores.push([name,bpm,4,notes])
  playerLoops[name]={player,mode}
  loopSounds[name]=choices
}
// F-sharp Phrygian. The flat second keeps pulling back to the low F-sharp.
playerLoop('Tight Chug',112,[[42,43],[43,42],[47,45],[45,43]].flatMap(([root,turn],i)=>[
  [8*i,5.94,[root,root+7,root+12],.96],
  [8*i+6,.47,[root],.79],[8*i+6.5,.47,[root],.61],[8*i+7,.84,[turn],.92]
]),1,1,['Iron Heel','Cut Wire','Pick Bass'])
// A6, D9/F#, A6/E, E9. Keep the top two strings close as the thumb walks.
playerLoop('Travis Roll',98,[[45,52,57,61,66],[42,45,50,57,60,64],[40,45,52,57,61,66],[40,47,50,56,59,66]]
  .map((grip,i)=>[8*i,7.75,grip,[.7,.58,.76,.66][i]]),3,1,['Porch Light','Steel String','Nylon Parlor'])
// C-sharp minor. Lean on the ninth and use B-sharp to turn home.
// Let the selected player choose strings, just like a single-note MIDI line.
playerLoop('Legato',92,[
  [[73,75,73,71,73],[1,.5,.5,1,3.8]],
  [[71,73,71,68,71,73],[1,.5,.5,1,.5,3.5]],
  [[75,76,75,73,75,76,80],[.5,.5,1,1,.5,.5,3.75]],
  [[76,78,76,75,73,72,73],[1,.5,.5,1,.5,.5,3]]
].flatMap(([line,durations],i)=>{
  let at=8*i
  return line.map((pitch,j)=>{
    const note=[at,durations[j],[pitch],j===0?.9:j===line.length-1?.86:.74]
    at+=durations[j]
    return note
  })
}),4,2,['After Hours','Porch Light','Bare Wire'])
// F Lydian. Reach for the major seventh and the raised fourth.
playerLoop('Fusion',104,[[65,69,76],[67,71,79],[69,72,83],[67,71,76]].flatMap(([a,b,c],i)=>{
  const line=i===3?[a,b,c,b,a,b,a,65]:i===1?[a,b,c,b,a,c,b,a]:[a,b,c,b,a,b,c,b,a,b,c,b,a]
  return line.map((pitch,j)=>[8*i+j*.5,j===line.length-1?(i===3?3.75:7.7-j*.5):.5,[pitch],j%4?.78:.9])
}),6,1,['After Hours','Iron Heel','Cut Wire'])
// Two independent Crosscut scores. The player supplies the seven picked
// eighths. In E-flat Dorian move only one voice per bar, even at the wrap.
function crosscutLine(name,grips,offset){
  playerLoop(name,120,grips.map((grip,i)=>[8*i+offset,8-(i===3?offset:0),grip,.75]),
    7,0,['Angle Iron','Porch Light','Steel String'])
}
crosscutLine('Crosscut A',[[51,56,61],[51,56,60],[51,54,60],[51,54,61]],0)
playerLoop('Split Bend',96,[
  [0,3.75,[64,70],.95],[4,1.4,[64,67],.69],[6,1.75,[64,69],.8],
  [8,5.5,[65,71],.88],[14,1.6,[62,68],.68],
  [16,2.75,[64,70],.91],[19,1.6,[64,69],.72],[21,2.8,[67,73],.96],
  [24,3.6,[66,72],.75],[28,3.8,[64,69],.93]
].map(note=>[...note,[4,5]]),7,1,['Signal Flare','After Hours','Porch Light'])
playerLoop('Glissando',84,[
  [0,1,69],[1,2,76],[3,1,75],[4,3.4,71],
  [8,1,67],[9,1,70],[10,2,77],[12,3.5,76],
  [16,1,69],[17,1,76],[18,1,75],[19,2,80],[21,2.6,78],
  [24,1,76],[25,1,73],[26,2,71],[28,3.8,69]
].map(([t,len,key])=>[t,len,[key],t%8?.72:.86,[5]]),7,2,['Endless Line','After Hours','Signal Flare'])
// Append B to preserve saved loop indices. Start between A's attacks.
crosscutLine('Crosscut B',[[58,61,65,72],[58,63,65,72],[58,63,66,72],[58,61,66,72]],.5)
Object.assign(loopSounds,{
  'Open voicings':['Porch Light','Across the Neck','String Choir'],
  'String crossing':['Cut Wire','Steel String','Touch Carousel'],
  'Bass steps':['Flatwound','Upright','P Bass Drive'],
  'Held single':['Bare Wire','After Hours','Harmonic Ladder'],
  'Same pitch':['Porch Light','Side Pairs','Tide Pool'],
  'Seven against four':['Clipped Funk','Hammered Dulcimer','Broken Chimes'],
  'Re-pick':['Bare Wire','Iron Heel','Cut Wire'],
  'Fingerstyle':['Nylon Parlor','Porch Light','Concert Harp']
})

// Append scores so existing projects keep their numeric phrase IDs. The two
// menus use loopBanks for display order. Chord starts are in eighth notes.
const chordNames={'Open voicings':['Em(add9)','Dadd9/F♯','Cadd9/E','B7sus4','B7(♭9)']}
function progression(name,bpm,bars,choices,changes){
  const notes=changes.map(([start,,grip],i)=>{
    const end=changes[i+1]?.[0]??bars*8
    return [start,end-start,grip,.78]
  })
  scores.push([name,bpm,bars,notes])
  chordNames[name]=changes.map(([,chord])=>chord)
  loopSounds[name]=choices
}
// Only simultaneous note blocks. No pins, player, fills or strumming here.
progression('Garage rock',136,2,['Cut Wire','Iron Heel','Bare Wire'],[
  [0,'A5',[45,52,57]], [8,'G5',[43,50,55]], [12,'D5',[50,57,62]]
])
// Let the bass walk down under open treble strings, then turn back to G.
progression('Country turn',108,4,['Steel String','Porch Light','Across the Neck'],[
  [0,'G',[43,47,50,55,59,67]], [8,'D/F♯',[42,45,50,57,62,66]],
  [16,'Em',[40,47,52,55,59,64]], [24,'C',[48,52,55,60,64]], [28,'D7',[50,57,60,66]]
])
// The top E stays put while C falls a semitone to B.
progression('Dorian funk',102,2,['Clipped Funk','Porch Light','Bare Wire'],[
  [0,'Dm9',[50,53,60,64]], [8,'G13',[43,53,59,64]]
])
// Six bars of floating top notes over a descending bass.
progression('Night drift',72,6,['Angle Iron','String Choir','Glass Tide'],[
  [0,'F♯m(add9)',[42,49,57,61,68]], [8,'Dmaj9',[50,54,61,64]],
  [16,'Amaj7/C♯',[49,52,56,61,64]], [24,'Cmaj7(♯11)',[48,52,59,66]],
  [32,'Bm11',[47,54,57,62,64]], [40,'C♯7(♭9)',[49,53,59,62,68]]
])
// B-flat turnaround, then D–D-flat–C in the bass before the final dominant.
progression('Bossa nova',122,8,['Nylon Parlor','After Hours','Porch Light'],[
  [0,'B♭maj7',[46,57,62,65]], [8,'G7(♭9)',[43,53,59,62,68]],
  [16,'Cm9',[48,51,58,62]], [24,'F13',[41,51,57,62]],
  [32,'Dm7',[50,57,60,65]], [40,'D♭9(♯11)',[49,53,59,63,67]],
  [48,'Cm9',[48,51,58,62]], [56,'F7(♭9)',[41,51,57,60,66]]
])

// Bass patches transpose down an octave. Write in the guitar register.
scores.push(['Disco octaves',118,2,[
  [0,1.5,[45],.93],[1.5,.45,[57],.68],[2,.8,[45],.79],[3,.7,[57],.88],
  [4,1.4,[45],.92],[5.5,.4,[52],.65],[6,.8,[55],.8],[7,.7,[57],.73],
  [8,1.5,[50],.96],[9.5,.45,[62],.63],[10,.8,[50],.8],[11,.7,[60],.85],
  [12,1.4,[43],.92],[13.5,.4,[55],.68],[14,.85,[43],.75],[15,.8,[44],.7]
]],['Walking fourths',146,4,
  [46,50,53,52, 51,55,58,49, 48,51,55,44, 41,45,48,47]
    .map((key,i)=>[2*i,1.86,[key],[.84,.75,.82,.69][i%4]])])
loopSounds['Disco octaves']=['Pick Bass','Flatwound','P Bass Drive']
loopSounds['Walking fourths']=['Upright','Flatwound','Pick Bass']

const loopBanks={
  'Chords':['Garage rock','Country turn','Open voicings','Dorian funk','Night drift','Bossa nova'],
  'Melodies':['String crossing','Fingerstyle','Seven against four'],
  'Bass lines':['Bass steps','Disco octaves','Walking fourths'],
  'Player studies':['Tight Chug','Travis Roll','Legato','Fusion','Crosscut A','Crosscut B','Split Bend','Glissando'],
  'Utility':['Held single','Same pitch','Re-pick',sideDemo]
}
function loopBar([name,,bars,notes],progress){
  const pos=Math.min(Math.max(progress,0),1)*bars
  const bar='Bar '+Math.min(bars,1+Math.floor(pos))
  if(!chordNames[name])return bar
  const change=notes.findLastIndex(([at])=>at<=pos*8)
  return bar+' · '+chordNames[name][change]
}

// One More Turn. The opening E, G and A pass from guitar to bass and
// return in the reprise and coda. A section is four bars long.
// Keep one pulse through the band changes. The last four bars ease home.
tour.name='Full Tour'
tour.tempo=[[1,112],[61,112],[63,105],[64,86],[65,72]]
Object.assign(tourTime,tourClock(tour))
const scene=(title,sound,player,mode,amp,trim,room,amount,patch={},groove=1)=>
  [title,sound,trim,{room,amount},{palmMute:0,contactSounds:2,phasePreset:0,delayPreset:0,...patch,amp,space:{room,amount}},player,mode,groove]
tour.sections=[
  scene('Dead Stop','Cut Wire',1,0,3.8,0.79,'Studio',17,{tone:5.2,delayPreset:4,delayAmount:12}),
  scene('Bass reply','Pick Bass',2,2,1.8,1.36,'Studio',10,{},0.5),
  scene('Pocket','Clipped Funk',5,0,2.6,1.12,'Booth',11,{phasePreset:3,phaseAmount:58,
    position:12,edge:64}),
  scene('Upstrokes','Porch Light',5,2,2.1,0.71,'Studio',18,{delayPreset:3,delayAmount:8},0.5),
  scene('Back porch','Steel String',3,1,0,0.87,'Studio',20,{tone:4.5},0.5),
  scene('Double stops','Porch Light',0,0,1.9,.54,'Studio',16,{tone:6.1,position:16,edge:68,gather:0,gap:0,stroke:'Down',balance:0,ring:64,delayPreset:1,delayAmount:19}),
  scene('Open road','Iron Heel',0,0,5.8,.54,'Small Hall',25,{tone:5.1,ring:86,loss:28,stroke:'Down',gap:8,gather:6,width:43,delayPreset:4,delayAmount:23}),
  scene('The answer','After Hours',4,1,5.7,0.69,'Studio',26,{delayPreset:4,delayAmount:33},0.5),
  scene('Cut time','Iron Heel',1,1,9.1,1.67,'Studio',13,{
    pickup:1,tone:7.7,edge:91,position:10,sideModes:43,pressure:36,ring:68,loss:27}),
  scene('Two hands','After Hours',6,2,6.3,0.68,'Studio',19,{delayPreset:2,delayAmount:8}),
  scene('Half light','Cut Wire',4,2,3.9,.58,'Studio',18,{pickup:2,tone:4.7,position:20,balance:-6,edge:56,force:79,ring:68,phasePreset:1,phaseAmount:25,delayPreset:2,delayAmount:11}),
  scene('Glass bridge','Glass Tide',3,2,0,.65,'Small Hall',23,{
    body:'Shared',substance:0,size:55,thickness:3.6,coupling:44,bodyMix:32,
    edge:66,position:23,ring:84,loss:31,sideModes:165,stiffness:68,width:55},.5),
  scene('Bent reply','Signal Flare',7,1,7.6,.56,'Studio',16,{phasePreset:2,phaseAmount:31,delayPreset:3,delayAmount:20}),
  scene('All down','Iron Heel',1,2,7.5,.76,'Studio',15,{
    source:'Strike',tone:7.6,position:12,force:105,edge:87,ring:61,loss:29,palmMute:8,width:29,
    sideModes:67,spacing:79,pressure:48,intonation:38}),
  scene('One more turn','Cut Wire',1,0,4.6,0.87,'Studio',18,{tone:5.2,delayPreset:4,delayAmount:12},0.5),
  scene('Lights out','Porch Light',0,0,0,0.80,'Small Hall',22,{tone:4.5,gather:4,gap:13,stroke:'Down',contactSounds:1,sideModes:5,pressure:10})
]
// Short listening cues for the section selector. Keep them separate
// from patches so a saved sound never carries a demo instruction.
tour.listen=[
  ['Blues rock','Two low E jabs leave space for the sixths. Listen for the wide bend in bar 2 and the gentler answer in bar 4.'],
  ['Pick bass','The bass borrows the guitar’s E–G–A figure. Quiet repeated notes lead into the octave jumps.'],
  ['Sixteenth funk','Listen for the high chords answering the low string. The quiet scratches fall between louder stabs, then the chords walk down in half steps.'],
  ['Reggae','Short upstrokes answer a quieter downbeat. The high voice changes while the rhythm holds steady.'],
  ['Travis picking','Follow the thumb under the tune. The inside strings sit back and the high notes climb.'],
  ['Country soul','Two strings snap together. Follow the sixths up the neck, then listen for the top A staying put as the lower note moves in half steps.'],
  ['Arena rock','Listen for the short low pickup, then three rising octaves. The second climb starts higher over ringing open strings.'],
  ['Melodic rock','Listen for the soft approach to each sustained high note and the downward run into the low E.'],
  ['Palm-muted metal','Listen for the low E gallop and the B♭–A answer. In the second bar that answer comes a sixteenth later.'],
  ['Two-hand tapping','The first two notes are a pick and a hammer. In the last bar the tapping doubles in speed for three beats before landing on F♯.'],
  ['Fusion','Follow the quick climbs, the sudden drops to a lower string and the run of six notes in one beat.'],
  ['Ambient folk','Follow the high B over the changing bass. The roll opens up in the second bar for a low E and a quiet answer on the next string down.'],
  ['Art rock','One string stays put while its partner bends. The second bend is half as wide as the first.'],
  ['Punk','Listen for the downstrokes brushing two strings, then digging into the whole chord. The Driver makes all 62 strokes from just twelve held chords.'],
  ['Blues-rock reprise','The two low E jabs return. This time the answer climbs up the neck before falling back to E.'],
  ['Slow coda','The pulse fades. Listen for three touch harmonics over an open E, with the last F♯ left hanging.']
]
tour.notes=()=>{
  const notes=[]
  // A velocity list follows the pitches from low to high, before the player's
  // own accents. All other events use a single velocity for the whole grip.
  // Durations are eighths. Touching notes on a pinned string let the
  // interpreter choose between another pick, a hammer, a pull or a tap.
  function bar(n,...events){
    for(const [beat,len,pitches,v=.86,pin,bend,harmonic] of events){
      const keys=[].concat(pitches)
      if(Array.isArray(v)&&v.length!==keys.length)throw Error('Missing string velocity in bar '+n)
      notes.push([8*(n-1)+beat,len,keys,v,Array.isArray(pin)||pin===undefined?pin:keys.map(()=>pin),bend,harmonic])
    }
  }
  const power=r=>[r,r+7,r+12]
  const g=[43,47,50,55,59,67],d=[50,57,62,66]
  // Dead Stop. Only the two marked single notes bend. Give the held
  // answers room to sing while the low stabs and sixths stay clipped.
  const e5=power(40),a5=power(45),g5=power(43)
  bar(1,[0,.67,40,.98],[1,.37,40,.58],[1.5,.65,g5,.84],[2.5,1.2,a5,.99],
    [5,.64,[54,62],.76],[6,1.52,[56,64],.94])
  bar(2,[0,.74,40,.97],[1,.38,40,.57],[1.5,.66,g5,.85],[2.5,1.18,a5,.97],
    [4.5,.43,50,.67],[5,2.77,51,.92,1,'wide'])
  bar(3,[0,.67,40,.98],[1,.37,40,.58],[1.5,.65,g5,.84],[2.5,1.2,a5,.99],
    [5,.64,[57,66],.78],[6,1.5,[59,67],.96])
  bar(4,[0,1.41,power(50),.89],[1.5,.57,a5,.88],[2.5,2.22,e5,.97],
    [5,.45,43,.68],[5.5,.45,45,.81],[6,1.79,46,.91,0,'gentle'])
  // Pick bass. Leave the holes from Dead Stop in the first answer,
  // then walk through the octave. The repeated low notes are ghosts.
  bar(5,[0,1.25,40,.96],[1.5,.5,43,.57],[2,1.28,45,.86],[3.5,.36,40,.39],
    [4,1.68,52,.9],[6,.5,50,.63],[6.5,.5,52,.76],[7,.68,42,.51])
  bar(6,[0,.86,43,.88],[1,.36,43,.38],[1.5,.5,46,.56],[2,1.7,47,.81],
    [4,1.15,50,.72],[5.5,.48,43,.42],[6,1.22,55,.9],[7.5,.39,44,.55])
  bar(7,[0,1.25,45,.93],[1.5,.5,48,.56],[2,1.24,50,.81],[3.5,.36,45,.36],
    [4,.76,57,.86],[5,.5,55,.55],[5.5,1.17,52,.77],[7,.8,46,.6])
  bar(8,[0,1.58,47,.99],[2,.68,54,.69],[3,.4,47,.43],[3.5,1.14,57,.84],
    [5,.46,54,.67],[5.5,.5,52,.55],[6,1.04,51,.83],[7.5,.38,51,.48])

  // Keep the pocket on the first half of each bar. Answer the bass
  // with chromatic chord stabs and clipped, much quieter scratches.
  const e9=[40,56,62,66],a13=[45,55,61,66],b9=[47,57,63,66]
  const snap=[3,4,5]
  bar(9,[0,3.89,e9,[.91,.64,.77,.85]],[4,.42,40,.9],
    [5,.29,[61,65,68],[.42,.48,.52],snap],[5.5,.73,[62,66,69],[.74,.84,.89],snap],
    [6.5,.22,[62,66,69],.24,snap],[7,.44,50,.5],[7.5,.41,52,.86])
  bar(10,[0,2.88,a13,[.77,.56,.71,.81]],[3,.38,45,.46],[4,.46,52,.88],
    [4.5,.43,55,.59],[5.5,.4,57,.91],[6,.24,[61,66,69],.27,snap],
    [6.5,.79,[61,67,71],[.61,.73,.87],snap])
  bar(11,[0,3.89,e9,[.98,.72,.81,.91]],[4,.42,40,.91],[4.5,.31,43,.42],
    [5,.36,44,.75],[5.5,.66,[62,66,71],[.66,.73,.94],snap],
    [6.5,.26,[62,66,69],.29,snap],[7,.46,[62,66,68],[.54,.63,.78],snap])
  bar(12,[0,2.9,b9,[.86,.67,.72,.87]],[3,.64,[63,69,73],[.63,.72,.9],snap],
    [4,.26,[63,69,73],.23,snap],[4.5,.44,[62,68,72],.62,snap],
    [5,.66,[61,67,71],.82,snap],[6,.32,47,.72],[6.5,.35,50,.52],[7,.44,51,.84])

  // Reggae. The player supplies the short upstrokes. Vary the top
  // line and leave a free beat for a quiet pickup into the thumb roll.
  const bm7=[47,54,57,62,66],g6=[43,50,59,62,64],d6=[50,57,59,66],a7=[45,52,55,61,64]
  bar(13,[0,3.92,bm7,[.82,.51,.6,.69,.81]],[4,3.74,bm7,[.66,.43,.55,.59,.69]])
  bar(14,[0,3.92,g6,[.87,.54,.59,.75,.83]],[4,2.72,[43,55,59,62],[.68,.46,.54,.65]],[7,.42,50,.56])
  bar(15,[0,3.92,d6,[.93,.65,.74,.9]],[4,3.74,[50,57,62,69],[.73,.5,.59,.68]])
  bar(16,[0,3.91,a7,[.84,.56,.65,.76,.81]],[4,1.87,d,[.71,.42,.55,.66]],
    [6.5,.46,50,.41],[7,.74,54,.6])

  // Travis country. A steady thumb, recessed inner strings, a melody
  // that climbs over them, then a falling answer on the high E string.
  const cAdd9=[48,52,55,62,67],gb=[47,50,55,59,67],d7=[50,57,60,66]
  bar(17,[0,5.91,g,[.72,.46,.56,.46,.59,.76]],[6,.5,67,.7,5],[6.5,.5,69,.5,5],[7,.85,67,.61,5])
  bar(18,[0,5.91,cAdd9,[.74,.49,.56,.57,.79]],[6,.5,64,.72,5],[6.5,.5,67,.51,5],[7,.81,69,.69,5])
  bar(19,[0,3.9,gb,[.8,.47,.57,.62,.84]],[4,1.91,[45,52,55,60,64],[.65,.42,.49,.44,.69]],
    [6,.5,71,.8,5],[6.5,.5,69,.53,5],[7,.89,67,.67,5])
  bar(20,[0,5.88,d7,[.79,.58,.59,.82]],[6,.5,66,.69,5],[6.5,.5,67,.48,5],[7,.81,69,.71,5])

  // Pin each pair to two strings. With As written and zero spread the
  // two pitches start together and neither string gets an extra stroke.
  function pair(n,t,len,lo,hi,accent,strings=[3,5]){
    bar(n,[t,len,[lo,hi],[accent*.91,accent],strings])
  }
  // G and C answers in sixths, with a bass pickup between the phrases.
  pair(21,0,.67,59,67,.89)
  pair(21,1,.4,60,69,.55)
  pair(21,1.5,1.87,62,71,.97)
  pair(21,4,.65,62,71,.82)
  pair(21,5,.43,61,70,.57)
  pair(21,5.5,1.25,60,69,.81)
  pair(21,7,.72,59,67,.73)
  bar(22,[0,.62,48,.75,1])
  pair(22,1,1.31,64,72,.91)
  pair(22,2.5,.47,62,71,.68)
  pair(22,3,1.64,60,69,.84)
  pair(22,5,.42,62,66,.61,[4,5])
  pair(22,5.5,1.63,60,64,.89,[4,5])
  // Hold a common high A in the ear while the harmony changes underneath.
  pair(23,0,.69,61,69,.95)
  pair(23,1,.39,61,69,.59)
  pair(23,1.5,1.86,62,69,.89)
  pair(23,4,.73,61,69,.83)
  pair(23,5,.48,60,69,.7)
  pair(23,5.5,1.94,59,69,.83)
  bar(24,[0,.6,50,.81,2])
  pair(24,1,.48,57,66,.69)
  pair(24,1.5,.5,59,67,.82)
  pair(24,2,1.59,60,69,.96)
  pair(24,4,.82,59,67,.8)
  pair(24,5,.49,57,66,.62)
  pair(24,5.5,.49,57,65,.65)
  pair(24,6,1.45,57,64,.9)

  // A wide strum, a pushed answer and a high octave refrain. The low
  // strings can keep ringing under the answer without a generated chop.
  const anthem=[45,52,57,59,64],liftD=[50,57,62,64,69],liftG=[43,50,55,62,67]
  const octave=(t,k,v,len)=>[t,len,[k,k+12],[v*.82,v],[3,5]]
  bar(25,[0,2.45,anthem,[1,.91,.79,.82,.94]],[2.5,.45,45,.52,1],[3,.81,a5,.92],
    [4.5,.92,[43,50],[.97,.83],[0,2]],octave(5,59,.79,.48),octave(5.5,62,.95,.77),octave(6.5,64,1,1.42))
  bar(26,[0,2.65,liftD,[1,.84,.8,.76,.97]],[3,.89,d,.87],
    [4.5,1.31,[45,52,57,62,64],[.95,.85,.62,.91,.8]],[6,1.74,[45,52,57,61,64],.91])
  bar(27,[0,2.4,liftG,[.98,.88,.81,.75,.94]],[2.5,.46,43,.52,0],[3,.81,power(43),.92],
    [4.5,3.28,[45,50],[.76,.98],[1,2]],octave(5,62,.79,.47),octave(5.5,64,.94,.83),octave(6.5,66,1,1.42))
  bar(28,[0,2.67,[45,52,57,64,69],[1,.91,.78,.8,.94]],
    [3,.73,a5,.9],[4,.42,45,.65],[4.5,.89,power(47),.99],
    [5.5,1.94,[40,47,52,59,64],[1,.93,.84,.77,.91]])

  // Singing lead. The opening sixths have become single notes. Give the
  // long destinations weight, feather the little connected notes between.
  bar(29,[0,1.34,64,.86,5],[1.5,.5,67,.57,5],[2,2.56,69,.94,5],
    [5,.5,67,.6,5],[5.5,.5,66,.47,5],[6,1.86,71,.87,5])
  bar(30,[.5,.93,64,.68,5],[1.5,.5,67,.49,5],[2,3.38,69,.86,5],
    [5.5,.5,72,.64,5],[6,1.86,71,.74,5])
  bar(31,[0,.94,67,.92,5],[1,.5,69,.58,5],[1.5,.5,71,.65,5],[2,2.86,74,.99,5],
    [5,.5,72,.62,5],[5.5,.5,71,.51,5],[6,1.84,76,.96,5])
  bar(32,[.5,.88,74,.74,5],[1.5,.5,71,.54,5],[2,2.25,69,.87,5],
    [4.5,.5,69,.63,5],[5,.5,67,.51,5],[5.5,.5,66,.46,5],[6,1.4,64,.82,5])

  // Cut time. The low E gallop answers the higher fifths. Shift
  // the answer by a sixteenth in bar 34 and cut the last E short.
  const chug=[40,47],hit=[0,1],upper=[1,2,3]
  // Hold for one beat and let Tight Chug play the two quick returns.
  const gallop=(n,t)=>bar(n,[t,2,chug,.94,hit])
  gallop(33,0)
  bar(33,[2,.84,power(46),.96,upper],[3,.39,a5,.78,upper])
  gallop(33,4)
  bar(33,[6,.93,g5,.98],[7,.44,[41,48],.87,hit])
  gallop(34,0)
  bar(34,[2,.38,40,.65,0],[2.5,.83,power(46),1,upper],[3.5,.42,a5,.82,upper],
    [4.5,.78,chug,.91,hit],[5.5,.4,40,.62,0],[6,1.36,power(52),[1,.93,.8],upper])
  gallop(35,0)
  bar(35,[2,.84,power(46),.98,upper],[3,.39,a5,.77,upper])
  gallop(35,4)
  bar(35,[6,.43,power(48),.98,upper],[6.5,.38,power(47),.78,upper],[7,.7,[43,50],.95,hit])
  bar(36,[0,1.27,a5,.97],[1.5,.41,chug,.7,hit],[2,.42,40,.54,0],
    [2.5,.84,g5,.98],[3.5,.42,chug,.77,hit],[4,.43,40,.65,0],
    [4.5,.92,[41,48],.92,hit],[6,.94,e5,1])

  // Keep the first interval within three frets for a left-hand hammer.
  // The Metal player reserves its tapping hand for the long reach.
  const taps=[[67,69,76],[69,72,81],[71,74,79]]
  const touch=[.92,.65,.76,.49,.61,.54,.69,.48,.74,.8,.55,.61,.64,.45,.54]
  for(const [i,[a,b,t]] of taps.entries()){
    const line=[a,b,t,b,a,b,t,b,a,t,b,a,t,b,a]
    const lift=[1,.91,1.07][i]
    line.forEach((pitch,j)=>bar(37+i,[.5*j,j===line.length-1 ? .72 : .5,pitch,touch[j]*lift,5]))
  }
  // Double the subdivision for three beats. Keep the left hand at
  // frets 2 and 5 while the right climbs and falls, then let F# ring.
  for(const [i,high] of [78,78,81,81,79,76].entries()){
    bar(40,[i,.25,66,i===0 ? .89 : .56,5],[i+.25,.25,69,.63,5],
      [i+.5,.25,high,i%2 ? .73 : .86,5],[i+.75,.25,69,.49,5])
  }
  bar(40,[6,1.72,66,.81,5])

  // Short legato groups in E Dorian. Start each group with a pick,
  // then let adjacent notes share the fretboard string for slurs.
  function run(n,start,step,...line){
    line.forEach(([key,string,v,len],j)=>bar(n,[start+j*step,len??step,key,v,string]))
  }
  run(41,0,.5,[54,2,.9],[55,2,.54],[57,2,.73],[59,3,.85],[62,3,.62],[61,3,.52],[59,3,.57],[66,4,.99,1.22])
  run(41,5.5,.5,[52,1,.85],[55,2,.69],[57,2,.52],[58,2,.56],[59,2,.76,.42])
  run(42,0,.5,[71,5,.97],[69,5,.63],[67,5,.52],[66,4,.77],[64,4,.52],[62,4,.51],[61,3,.84,1.42])
  bar(42,[5,.7,49,.84,1])
  run(42,6,1/3,[57,2,.91],[59,2,.52],[60,2,.56],[61,2,.69],[64,3,.82],[66,3,.54])
  run(43,0,.5,[67,3,.72],[71,4,.88],[73,4,.65],[74,4,.78],[76,5,.95,1.35])
  run(43,4,.5,[58,2,.91,.42],[64,3,.67],[67,3,.7],[66,3,.51],[64,3,.56],[62,3,.65],[59,2,.86,.9])
  run(44,0,.5,[63,3,.92],[66,3,.7],[69,4,.87],[72,5,.73],[71,5,.58],[69,5,.53],[66,4,.85],[64,4,.48])
  run(44,4,.5,[63,4,.66],[59,3,.81,.83])
  run(44,6,.5,[67,4,.77],[69,4,.51],[71,4,.71,.89])

  // Glass bridge. Break the cascade with a thumb on the open bass
  // strings. Sustain the top B over the small inner-voice answers.
  bar(45,[0,7.73,[48,52,55,62,64,71],[.85,.39,.5,.47,.57,.74]])
  bar(46,[0,3.89,[47,50,55,59,66,71],[.81,.41,.47,.44,.55,.74]],
    [4,3.78,40,.74,0],[4.5,3.26,71,.68,5],[5.5,.5,66,.57,4],[6,1.64,64,.48,4],[7,.78,50,.48,2])
  bar(47,[0,3.9,[45,52,60,64,71],[.91,.45,.52,.51,.79],[1,2,3,4,5]],
    [4,3.73,[45,52,55,60,66,71],[.81,.43,.5,.49,.61,.8]])
  bar(48,[0,3.91,[47,54,57,64,66,71],[.8,.49,.53,.61,.64,.8]],
    [4,3.75,[47,54,57,63,67,71],[.82,.54,.59,.64,.71,.85]])

  // The top string's velocity decides the interval in Split Bend. The
  // second bar is a half step. Let the other three take the full step.
  for(const [i,[base,top]] of [[64,69],[64,70],[69,76],[63,68]].entries()){
    bar(49+i,[0,3.89,[base,top],[[.69,.91],[.53,.78],[.73,.99],[.58,.88]][i],[4,5]],
      [4,1.48,[64,64,69,66][i],[.74,.55,.84,.67][i]],[5.5,.5,67,.49],[6,1.7,[69,67,64,63][i],[.79,.68,.88,.73][i]])
  }

  // All down. Plain barre chords on the grid. The Driver supplies
  // the pulse, pick depth, accents and release of every stroke.
  const punkA=[45,52,57,61,64],punkD=[50,57,62,66],punkE=[52,59,64,68]
  function down(n,...chords){
    let start=0
    for(const [keys,len] of chords){
      bar(n,[start,len,keys,.94,keys===punkA?[0,1,2,3,4]:[1,2,3,4]])
      start+=len
    }
  }
  down(53,[punkA,4],[punkD,2],[punkE,2])
  down(54,[punkA,3],[punkD,1],[punkE,4])
  down(55,[punkA,4],[punkD,2],[punkE,2])
  down(56,[punkD,2],[punkA,2],[punkE,3])
  bar(57,[0,.67,40,.99],[1,.37,40,.52],[1.5,.65,g5,.91],[2.5,1.2,a5,1],
    [5,.64,[57,66],[.58,.74]],[6,1.52,[59,67],[.76,.98]])
  bar(58,[0,1.72,g5,.94],[2,.68,57,.56],[3,.43,55,.71],
    [4,1.64,e5,.91],[6,.46,59,.54],[6.5,.44,62,.73],[7,.76,64,.99])
  bar(59,[0,1.2,40,1],[1.5,.46,55,.59],[2,1.38,57,.9],
    [4,1.84,power(48),.82],[6,1.73,power(50),.98])
  bar(60,[0,2.41,e5,.98],[3,.42,64,.64],[3.5,1.24,62,.82],
    [5,.72,59,.58],[6,1.12,40,.79])

  // A low E for a pedal, then touch open D and G at the midpoint
  // and B at a third of its length. The last bell is F sharp.
  bar(61,[0,1.39,40,.75],[1.5,.48,43,.4],[2,1.8,45,.6],[4,3.82,40,.64,0],
    [5,2.75,52,.36,2],[6,1.86,[55,59,64],[.35,.4,.56],[3,4,5]])
  bar(62,[0,3.87,48,.65,1],[1,2.72,52,.39,2],[2,1.88,[55,59,64],[.37,.4,.55],[3,4,5]],
    [4,1.4,[55,62],[.41,.6]],[5.5,.48,59,.34],[6,1.86,[55,64],[.46,.66]])
  bar(63,[0,3.81,45,.59,1],[1,2.8,52,.36,2],[2,1.86,[57,60,64],[.37,.43,.51],[3,4,5]],
    [4,2.75,[47,54,57,64],[.51,.37,.43,.52]],[7,8.26,40,.5,0])
  bar(64,[0,7.26,50,.72,2,undefined,2],[1.5,5.76,55,.61,3,undefined,2],
    [3.5,3.76,59,.8,4,undefined,3])
  return notes
}
