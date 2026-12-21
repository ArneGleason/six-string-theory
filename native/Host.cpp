#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include "Bridge.h"
#include "PitchChecks.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <numeric>
#include <thread>

using namespace juce;
static void check(bool ok,const String& message) {
    if (!ok) throw std::runtime_error(message.toStdString());
}
static AudioProcessorParameter& parameter(AudioPluginInstance& plugin,String name) {
    for (auto* p:plugin.getParameters()) if (p->getName(128)==name) return *p;
    // Keep the render probe usable with the previous review bundle.
    if (name=="MPE (1-48 semitones)") return parameter(plugin,"MPE (48 semitones)");
    throw std::runtime_error("Missing parameter "+name.toStdString());
}

// Host Sound automation alone loads compiled presets. An editor selection
// and a restored editor snapshot both go through editCommand instead.
static void editorPresetChecks() {
    sst::Engine e;
    sst::Bridge bridge;
    e.startTrack(0,-1,1);
    auto audible=[&] {
        float left[128],right[128];
        float peak=0;
        // Changing Sound releases held notes. Allow for the next chord at 88 BPM.
        for (int n=0;n<3*375;++n) {
            e.render(left,right,128);
            for (float sample:left) {
                check(std::isfinite(sample),"Invalid sample after editor recall");
                peak=std::max(peak,std::abs(sample));
            }
        }
        return peak>.001f;
    };
    check(audible(),"Silent opening loop");
    for (int index:{1,0}) {
        auto& sound=sst::sounds[index];
        auto* data=new DynamicObject;
        var patch(data);
        for (auto& f:sst::fields) {
            double value=sound.patch.*f.key;
            data->setProperty(f.name,f.choices[0]?var(f.choices[int(value)]):var(value));
        }
        // Exercise both an empty list and one real modulation.
        data->setProperty("mods",JSON::parse(index?R"({})":R"({"ring":{"enabled":true,"amount":5,"speed":1}})"));
        auto edit=sst::editCommand(index,patch,{});
        if (!index) check(edit.sound.mods[0].key==&sst::Patch::ring,"Lost real modulation");
        bridge.post(edit);
        e.configure({index});
        bridge.consume(e);
        check(e.patch(0).volume==e.controls.level,"Editor preset muted the output");
        check(edit.sound.mods[index?0:1].key==nullptr,"Missing modulation terminator");
        check(audible(),"Silent loop after editor preset change");
    }
    e.stopTrack();
    e.silence();
    e.midi(0x90,52,108);
    check(audible(),"Silent MIDI after editor preset change");
}

static void bridgeChecks() {
    sst::Engine e;
    sst::Bridge b;
    sst::Edit edit;
    edit.sound=sst::sounds[0];
    edit.index=0;
    sst::Command note;
    note.kind=sst::Command::on;
    note.note={57,17,.8,3};
    b.post(note);
    for (int i=0;i<1000;++i) {
        edit.sound.patch.force=i*.1;
        b.post(edit);
    }
    b.consume(e);
    check(e.size==1 && e.selected().patch.force==999*.1,"Suspended drag lost a note or edit");
    e.configure({1});
    b.consume(e);
    e.configure({0});
    b.consume(e);
    check(e.selected().patch.force==999*.1,"Sound automation discarded the edit");
    b.post(note);
    b.post(edit,true);
    b.consume(e);
    check(!e.size && !e.track,"Stale notes after restore");
    for (int i=0;i<150;++i) b.post(note);
    b.consume(e);
    check(!e.size && !e.wait,"Overflow stuck note");

    edit.sound.patch.damper=2;
    edit.sound.patch.delay=150;
    edit.sound.patch.duration=50;
    edit.sound.mods[0]={&sst::Patch::duration,1,1000,5,1,0};
    edit.apply(e);
    e.on({40,1,.9,0});
    float l[128],r[128];
    e.render(l,r,128);
    auto& voice=e.voices[0];
    double duration=voice.end-voice.start;
    check(voice.contact==0 && voice.start==7200,"Initial touch timing");
    edit.sound.patch.delay=0;
    edit.sound.patch.duration=300;
    edit.apply(e);
    e.render(l,r,128);
    check(voice.start==0 && voice.end==duration && voice.contact>0,"Manual and latched timing");
    edit.sound.patch.damping=2;
    edit.apply(e);
    check(voice.release>=0,"Fretted-only edit left open string held");
}

static void tourChecks() {
    sst::Engine e;
    sst::Space room;
    room.prepare(48000);
    room.set(2,.6);
    e.space=&room;
    sst::Bridge bridge;
    sst::Command start;
    start.kind=sst::Command::start;
    start.index=sst::tourIndex;
    start.section=0;
    start.run=4;
    bridge.post(start);
    sst::Edit edit;
    edit.sound=sst::cues[0].sound;
    edit.sound.patch.force=0;
    edit.section=0;
    edit.run=4;
    edit.room=4;
    edit.amount=.85;
    auto original=e.selected().patch.force;
    bridge.post(edit);
    bridge.consume(e);
    check(e.part==0 && e.selected().patch.force==0 && e.trim==sst::cues[0].trim,"Same-block tour edit");
    check(room.next==4 && room.amount==.4,"Tour room limit");
    float l[128],r[128];
    bool attacked=false;
    for (int block=0;block<1000 && !attacked;++block) {
        e.render(l,r,128);
        for (const auto& voice:e.voices) if (voice.live()) {
            attacked=true;
            check(voice.force==0,"First tour attack missed edit");
        }
    }
    check(attacked,"No first tour attack");
    sst::Edit player;
    player.index=e.controls.sound;
    player.sound=e.customIndex>=0?e.custom:sst::sounds[player.index];
    player.room=2;
    player.amount=.6;
    player.range=7;
    bridge.post(player);
    bridge.consume(e);
    for (int block=0;e.part==0 && block<6000;++block) e.render(l,r,128);
    check(e.memberRange==7,"Tour lost controller range");
    check(e.part==1 && e.selected().patch.force==sst::cues[1].sound.patch.force,"Scene boundary");
    bridge.post(edit);
    bridge.consume(e);
    check(room.next==sst::cues[1].room && e.selected().patch.force!=0,"Stale section edit");
    start.run=5;
    bridge.post(start);
    bridge.post(edit);
    bridge.consume(e);
    e.render(l,r,128);
    check(e.selected().patch.force!=0,"Stale run edit");
    bridge.post(sst::Command{});
    bridge.consume(e);
    check(e.selected().patch.force==original && e.trim==1 && room.room==2 && room.amount==.6,
          "Temporary edits escaped the tour");
}

static void hostChecks(AudioPluginInstance& plugin) {
    for (int rate:{44100,48000,96000}) {
        plugin.releaseResources();
        plugin.prepareToPlay(rate,512);
        AudioBuffer<float> buffer(2,512);
        MidiBuffer midi;
        auto render=[&](int frames){
            buffer.setSize(2,frames,false,false,true);
            buffer.clear();
            plugin.processBlock(buffer,midi);
            midi.clear();
            for (int c=0;c<2;++c) for (int n=0;n<frames;++n)
                check(std::isfinite(buffer.getSample(c,n)) && std::abs(buffer.getSample(c,n))<.95f,"Host bounds");
            return buffer.getMagnitude(0,frames);
        };
        midi.addEvent(MidiMessage::noteOn(1,57,uint8(100)),0);
        check(render(127)>.001f,"Note on after prepare");
        midi.addEvent(MidiMessage::controllerEvent(1,64,127),0);
        midi.addEvent(MidiMessage::noteOff(1,57),1);
        for (int frames=0;frames<rate;frames+=640) { render(1); render(127); render(512); }
        check(render(256)>.001f,"Host CC64 did not hold");
        midi.addEvent(MidiMessage::controllerEvent(1,64,0),0);
        for (int frames=0;frames<rate/2;frames+=512) render(512);
        check(render(127)==0,"Host CC64 did not release");
        midi.addEvent(MidiMessage::noteOn(1,57,uint8(100)),0);
        render(128);
        midi.addEvent(MidiMessage::controllerEvent(1,120,0),0);
        check(render(128)==0,"Host CC120 did not silence");
    }
    plugin.releaseResources();
    plugin.prepareToPlay(48000,128);
}

static void benchmark(AudioPluginInstance& plugin,const char* capture) {
    using Clock=std::chrono::steady_clock;
    std::ofstream audio;
    if (capture) audio.open(capture,std::ios::binary);
    auto& sound=parameter(plugin,"Sound");
    auto& quality=parameter(plugin,"Quality");
    std::cout<<"sound,quality,rate,frames,mean_us,p99_us,max_us,mean_percent,overruns\n";
    for (auto name:{"Originals / Wire Bloom","Workshop / Six Bridges","In motion / Everything Moves"}) for (int eco:{0,1}) for (int frames:{64,128,256,512}) {
        constexpr double rate=48000;
        plugin.releaseResources();
        sound.setValueNotifyingHost(sound.getValueForText(name));
        quality.setValueNotifyingHost(float(eco));
        plugin.prepareToPlay(rate,frames);
        AudioBuffer<float> buffer(2,frames);
        MidiBuffer midi;
        midi.ensureSize(1024);
        std::vector<double> times;
        const int blocks=480000/frames;
        times.reserve(blocks);
        double peak=0;
        for (int b=-int(48000/frames);b<blocks;++b) {
            midi.clear();
            buffer.clear();
            if (b%(24064/frames)==0 || b==-int(48000/frames)) {
                for (int k:{40,47,52,56,59,64}) {
                    midi.addEvent(MidiMessage::noteOff(1,k),0);
                    midi.addEvent(MidiMessage::noteOn(1,k,uint8(100)),1);
                }
            }
            auto start=Clock::now();
            plugin.processBlock(buffer,midi);
            auto end=Clock::now();
            if (b<0) continue;
            times.push_back(std::chrono::duration<double,std::micro>(end-start).count());
            for (int c=0;c<2;++c) {
                const float* data=buffer.getReadPointer(c);
                if (capture && frames==128) audio.write(reinterpret_cast<const char*>(data),frames*sizeof(float));
                for (int i=0;i<frames;++i) {
                    if (!std::isfinite(data[i]) || std::abs(data[i])>.95f) throw std::runtime_error("Invalid audio");
                    peak=std::max(peak,std::abs(double(data[i])));
                }
            }
        }
        check(peak>.001,"Silent benchmark");
        std::sort(times.begin(),times.end());
        double mean=std::accumulate(times.begin(),times.end(),0.)/blocks;
        double deadline=frames*1e6/rate;
        std::cout<<sound.getCurrentValueAsText()<<","<<quality.getCurrentValueAsText()<<","<<rate<<","<<frames
                 <<","<<mean<<","<<times[blocks*99/100]<<","<<times.back()<<","<<100*mean/deadline<<","
                 <<(times.end()-std::upper_bound(times.begin(),times.end(),deadline))<<std::endl;
    }
    if (capture) check(audio.good(),"Capture write failed");
}

// Render the same E major chord used by parity.mjs, including note-offs.
static void audit(AudioPluginInstance& plugin,const char* file) {
    std::ofstream audio(file,std::ios::binary);
    auto& sound=parameter(plugin,"Sound");
    auto& quality=parameter(plugin,"Quality");
    check(sound.getNumSteps()==sst::soundCount,"Factory size");
    auto& contacts=parameter(plugin,"Contact Sounds");
    for (int i=0;i<sst::soundCount;++i) for (int eco:{0,1}) {
        plugin.releaseResources();
        sound.setValueNotifyingHost(float(i)/(sst::soundCount-1));
        // Browser parity uses the unamplified string model with no effects.
        parameter(plugin,"Phaser").setValueNotifyingHost(0);
        parameter(plugin,"Delay").setValueNotifyingHost(0);
        parameter(plugin,"Room Type").setValueNotifyingHost(0);
        parameter(plugin,"Palm Mute").setValueNotifyingHost(0);
        parameter(plugin,"Pickup").setValueNotifyingHost(0);
        parameter(plugin,"Tone").setValueNotifyingHost(.5f);
        parameter(plugin,"Amp Gain").setValueNotifyingHost(0);
        quality.setValueNotifyingHost(float(eco));
        plugin.prepareToPlay(48000,128);
        AudioBuffer<float> buffer(2,128);
        MidiBuffer midi;
        for (int b=0;b<375;++b) {
            midi.clear();
            buffer.clear();
            // Match the browser's original pick attack and collision-free release.
            if (!b || b==282) contacts.setValueNotifyingHost(b?0.f:1.f);
            if (!b || b==282) for (int k:{40,47,52,56,59,64})
                midi.addEvent(b?MidiMessage::noteOff(1,k):MidiMessage::noteOn(1,k,uint8(100)),0);
            plugin.processBlock(buffer,midi);
            for (int c=0;c<2;++c)
                audio.write(reinterpret_cast<const char*>(buffer.getReadPointer(c)),128*sizeof(float));
        }
        std::cout<<sound.getCurrentValueAsText().toStdString()<<"\n";
    }
    check(audio.good(),"Audit output failed");
}

struct TestClock final : AudioPlayHead {
    int64 samples=0;
    double bpm=100;
    bool playing=true, looping=false;
    Optional<PositionInfo> getPosition() const override {
        PositionInfo p;
        double beat=samples*bpm/(60*48000);
        if (looping) {
            beat=16+std::fmod(beat,4.);
            p.setIsLooping(true);
            p.setLoopPoints(LoopPoints{16,20});
        }
        p.setTimeInSamples(samples);
        p.setBpm(bpm);
        p.setTimeSignature(TimeSignature{4,4});
        p.setPpqPosition(beat);
        p.setPpqPositionOfLastBarStart(4*std::floor(beat/4));
        p.setIsPlaying(playing);
        return p;
    }
};

static void loopEntryChecks(AudioPluginInstance& plugin) {
    auto& sound=parameter(plugin,"Sound");
    auto& player=parameter(plugin,"Player");
    auto& mode=parameter(plugin,"Player Mode");
    float original=sound.getValue();
    TestClock clock;
    plugin.setPlayHead(&clock);
    auto roll=[&](int block,double bpm,bool looping,bool late,bool attackFirst) {
        plugin.releaseResources();
        plugin.prepareToPlay(48000,block);
        sound.setValueNotifyingHost(sound.getValueForText("Workshop / Bare Wire"));
        parameter(plugin,"Room Type").setValueNotifyingHost(0);
        player.setValueNotifyingHost(3.f/7);
        mode.setValueNotifyingHost(.5f);
        clock.bpm=bpm;
        clock.looping=looping;
        AudioBuffer<float> audio(2,block);
        MidiBuffer midi;
        const double bar=48000.*60*4/bpm;
        double energy[4][4]={};
        for (int t=0;t<4*bar;t+=block) {
            clock.samples=t;
            clock.playing=t>0 || !late;
            audio.clear();
            midi.clear();
            for (int pass=0;pass<4;++pass) {
                int offset=int(pass*bar)-t;
                if (offset<0 || offset>=block) continue;
                for (int k:{48,52,55}) {
                    if (pass && !attackFirst) midi.addEvent(MidiMessage::noteOff(1,k),offset);
                    midi.addEvent(MidiMessage::noteOn(1,k,uint8(96)),offset);
                    if (pass && attackFirst) midi.addEvent(MidiMessage::noteOff(1,k),offset);
                }
            }
            plugin.processBlock(audio,midi);
            if (!t) check(audio.getMagnitude(0,2)>.000001f && plugin.getLatencySamples()==0,"Delayed downbeat");
            for (int i=0;i<block && t+i<4*bar;++i) {
                int beat=int((t+i)*4/bar);
                double x=audio.getSample(0,i);
                energy[beat/4][beat%4]+=x*x;
            }
        }
        for (auto& pass:energy) for (double beat:pass)
            check(beat>1,"Travis Roll lost a beat at playback start or loop wrap");
        clock.playing=false;
        midi.clear();
        for (int t=0;t<48000;t+=block) plugin.processBlock(audio,midi);
        check(audio.getMagnitude(0,block)==0,"Player continued after stop");
    };
    roll(512,120,true,false,false); // Alternating interior and block-aligned wraps.
    roll(512,123,true,false,false); // Host truncates fractional sample offsets.
    roll(128,120,false,true,false); // First chord precedes the play flag.
    roll(128,120,false,false,true); // Retriggers with a continuous host clock.
    roll(512,120,true,true,true);
    // Crosscut must follow the same phrase through both in-block and
    // between-block wraps. Compare the first pitch of each bar with an
    // uninterrupted host timeline, using the same repeated MIDI chords.
    auto crosses=[&](bool looping) {
        plugin.releaseResources();
        plugin.prepareToPlay(48000,512);
        player.setValueNotifyingHost(1);
        mode.setValueNotifyingHost(0);
        clock.bpm=120;
        clock.looping=looping;
        clock.playing=true;
        AudioBuffer<float> audio(2,512);
        MidiBuffer midi;
        std::vector<double> attacks;
        constexpr int bar=96000;
        for (int t=0;t<8*bar;t+=512) {
            clock.samples=t;
            audio.clear();
            midi.clear();
            int offset=(bar-t%bar)%bar;
            if (offset<512) for (int key:{48,52,55,60}) {
                if (t) midi.addEvent(MidiMessage::noteOff(1,key),offset);
                midi.addEvent(MidiMessage::noteOn(1,key,uint8(96)),offset);
            }
            plugin.processBlock(audio,midi);
            if (t%bar==1024 || t%bar==1280) {
                // Count positive crossings well after the previous note's attack.
                int count=0;
                for (int k=1;k<512;++k)
                    if (audio.getSample(0,k-1)<0 && audio.getSample(0,k)>=0) ++count;
                attacks.push_back(count);
            }
        }
        return attacks;
    };
    auto straight=crosses(false);
    check(straight.size()==8 && straight==crosses(true),"Crosscut changed at VST loop boundary");
    plugin.setPlayHead(nullptr);
    sound.setValueNotifyingHost(original);
    parameter(plugin,"Room Type").setValueNotifyingHost(0);
    player.setValueNotifyingHost(0);
    mode.setValueNotifyingHost(0);
    plugin.releaseResources();
    plugin.prepareToPlay(48000,128);
}

static void touchChecks(AudioPluginInstance& plugin) {
    auto& palm=parameter(plugin,"Palm Mute");
    auto& contacts=parameter(plugin,"Contact Sounds");
    auto& sound=parameter(plugin,"Sound");
    check(palm.isAutomatable() && palm.getValue()==0,"Palm Mute metadata");
    check(contacts.isAutomatable() && contacts.getValue()==.5f && contacts.getNumSteps()==3 &&
          contacts.getValueForText("Half")==.5f && contacts.getCurrentValueAsText()=="Half","Contact Sounds choices");
    auto original=sound.getValue();
    sound.setValueNotifyingHost(sound.getValueForText("Traditional / Steel String"));
    parameter(plugin,"Room Type").setValueNotifyingHost(0);
    auto play=[&](int muteBlock,float contact,float attack=0) {
        plugin.releaseResources();
        plugin.prepareToPlay(48000,128);
        palm.setValueNotifyingHost(0);
        contacts.setValueNotifyingHost(attack);
        AudioBuffer<float> audio(2,128);
        MidiBuffer midi;
        std::vector<float> samples;
        midi.addEvent(MidiMessage::noteOn(1,43,uint8(110)),0);
        for (int b=0;b<140;++b) {
            if (b==muteBlock) palm.setValueNotifyingHost(1);
            if (b==100) {
                contacts.setValueNotifyingHost(contact);
                midi.addEvent(MidiMessage::noteOff(1,43),0);
            }
            audio.clear();
            plugin.processBlock(audio,midi);
            midi.clear();
            auto* data=audio.getReadPointer(0);
            samples.insert(samples.end(),data,data+128);
        }
        return samples;
    };
    auto dry=play(-1,0),held=play(30,0),muted=play(0,0),lifted=play(-1,1);
    auto full=play(-1,1,1),half=play(-1,1,.5f);
    // Steel String gathers chords for 30 ms before the first pick.
    check(!std::equal(full.begin(),full.begin()+20*128,lifted.begin()),"Missing pick contact");
    check(std::equal(full.begin()+20*128,full.end(),lifted.begin()+20*128),"Attack changed sustain or release");
    check(half!=full && half!=lifted,"Missing half contact");
    auto energy=[](const auto& x) {
        auto start=x.begin()+80*128;
        return std::inner_product(start,start+20*128,start,0.);
    };
    check(std::equal(dry.begin(),dry.begin()+30*128,held.begin()),"Premature palm automation");
    check(energy(muted)<energy(held) && energy(held)<.1*energy(dry),"Held note palm damping");
    check(std::equal(dry.begin(),dry.begin()+100*128,lifted.begin()) && dry!=lifted,"Fret Lift at release");
    sound.setValueNotifyingHost(original);
    plugin.releaseResources();
    plugin.prepareToPlay(48000,128);
}

static void playerChecks(AudioPluginInstance& plugin) {
    auto& player=parameter(plugin,"Player");
    check(player.isAutomatable() && player.getNumSteps()==8 && player.getValue()==0,"Player metadata");
    auto& mode=parameter(plugin,"Player Mode");
    check(mode.isAutomatable() && mode.getNumSteps()==3 && mode.getValue()==0,"Mode metadata");
    TestClock clock;
    plugin.setPlayHead(&clock);
    AudioBuffer<float> audio(2,128);
    MidiBuffer midi;
    for (double bpm:{100.,150.}) {
        plugin.releaseResources();
        plugin.prepareToPlay(48000,128);
        player.setValueNotifyingHost(1.f/7);
        clock.bpm=bpm;
        clock.samples=int64(48000*30/bpm);
        midi.addEvent(MidiMessage::noteOn(1,64,uint8(100)),0);
        int first=-1;
        for (int b=0;b<24;++b) {
            audio.clear();
            plugin.processBlock(audio,midi);
            midi.clear();
            for (int j=0;j<128 && first<0;++j)
                if (std::abs(audio.getSample(0,j))>1e-6) first=b*128+j;
            clock.samples+=128;
        }
        check(std::abs(first-48000*60*.06/bpm)<=2,"Host tempo or offbeat displacement");
        player.setValueNotifyingHost(3.f/7);
        plugin.processBlock(audio,midi);
        check(audio.getMagnitude(0,128)>.001f,"Player switch silenced ringing note");
        midi.addEvent(MidiMessage::noteOff(1,64),0);
        for (int b=0;b<180;++b) {
            clock.samples+=128;
            plugin.processBlock(audio,midi);
            midi.clear();
        }
        check(audio.getMagnitude(0,128)==0,"Note survived release across player change");
    }
    plugin.setPlayHead(nullptr);
    player.setValueNotifyingHost(0);
    plugin.releaseResources();
    plugin.prepareToPlay(48000,128);
}

// Offline listening fixture. Give each player the same piano roll and sound.
static void playerStudy(AudioPluginInstance& plugin,const char* input,const char* output) {
    MidiFile score;
    FileInputStream stream(File::getCurrentWorkingDirectory().getChildFile(input));
    check(score.readFrom(stream) && score.getNumTracks()==1,"Expected a single MIDI track");
    score.convertTimestampTicksToSeconds();
    auto& track=*score.getTrack(0);
    TestClock clock;
    plugin.setPlayHead(&clock);
    auto& sound=parameter(plugin,"Sound");
    sound.setValueNotifyingHost(sound.getValueForText("Traditional / Steel String"));
    check(sound.getCurrentValueAsText().contains("Steel String"),"Study sound");
    auto& player=parameter(plugin,"Player");
    std::ofstream file(output,std::ios::binary);
    auto& mode=parameter(plugin,"Player Mode");
    for (int i=0;i<player.getNumSteps();++i) for (int slot=0;slot<(i?3:1);++slot) {
        plugin.releaseResources();
        plugin.prepareToPlay(48000,128);
        player.setValueNotifyingHost(float(i)/(player.getNumSteps()-1));
        mode.setValueNotifyingHost(slot*.5f);
        int cursor=0;
        AudioBuffer<float> audio(2,128);
        MidiBuffer midi;
        double energy=0;
        for (clock.samples=0;clock.samples<480000;clock.samples+=128) {
            while (cursor<track.getNumEvents()) {
                auto m=track.getEventPointer(cursor)->message;
                int at=int(std::round(m.getTimeStamp()*48000)-clock.samples);
                if (at>=128) break;
                if (m.isNoteOnOrOff()) midi.addEvent(m,at);
                ++cursor;
            }
            audio.clear();
            plugin.processBlock(audio,midi);
            midi.clear();
            float stereo[256];
            for (int j=0;j<256;++j) {
                stereo[j]=audio.getSample(j%2,j/2);
                energy+=stereo[j]*stereo[j];
            }
            file.write(reinterpret_cast<const char*>(stereo),sizeof stereo);
        }
        std::cout<<player.getCurrentValueAsText()<<" / "<<sst::styles[i][slot].name<<" RMS "<<std::sqrt(energy/960000)<<std::endl;
        check(std::isfinite(energy) && energy>1 && file.good(),"Study render");
    }
    plugin.setPlayHead(nullptr);
}

int main(int argc,char** argv) try {
    check(argc>=2,"Pass a VST3 bundle path");
    ScopedJuceInitialiser_GUI init;
    VST3PluginFormatHeadless format;
    OwnedArray<PluginDescription> types;
    format.findAllTypesForFile(types,File::getCurrentWorkingDirectory().getChildFile(argv[1]).getFullPathName());
    check(types.size()==1 && types[0]->isInstrument,"Expected one VST3 instrument");
    String error;
    auto instance=format.createInstanceFromDescription(*types[0],48000,128,error);
    check(instance!=nullptr,error);
    auto& plugin=*instance;
    plugin.prepareToPlay(48000,128);
    check(parameter(plugin,"Sound").getCurrentValueAsText()=="Electric / Porch Light","Opening preset");
    check(parameter(plugin,"Pickup").getValue()==.5f && std::abs(parameter(plugin,"Amp Gain").getValue()-.16f)<1e-5f &&
          std::abs(parameter(plugin,"Tone").getValue()-.57f)<1e-5f && parameter(plugin,"Contact Sounds").getValue()==.5f &&
          parameter(plugin,"Delay").getCurrentValueAsText()=="Digital Slap","Opening chain");
    // Measure pedal, pitch and release without repeats or reflections.
    parameter(plugin,"Phaser").setValueNotifyingHost(0);
    parameter(plugin,"Delay").setValueNotifyingHost(0);
    parameter(plugin,"Room Type").setValueNotifyingHost(0);
    if (argc==3 && String(argv[2])=="--pitch") {
        bool ok=pitchcheck::run(plugin,parameter(plugin,"MPE (1-48 semitones)"),parameter(plugin,"Quality"));
        plugin.releaseResources();
        return ok?0:1;
    }
    if (argc==5 && String(argv[2])=="--players") {
        playerStudy(plugin,argv[3],argv[4]);
        plugin.releaseResources();
        return 0;
    }
    if (argc==2) { tourChecks(); hostChecks(plugin); playerChecks(plugin); touchChecks(plugin); loopEntryChecks(plugin); }
    parameter(plugin,"Room Type").setValueNotifyingHost(0);
    parameter(plugin,"Phaser").setValueNotifyingHost(0);
    parameter(plugin,"Delay").setValueNotifyingHost(0);
    check(plugin.getTotalNumOutputChannels()==2 && plugin.acceptsMidi(),"Invalid buses");
    AudioBuffer<float> buffer(2,128);
    MidiBuffer midi;
    buffer.clear();
    midi.addEvent(MidiMessage::noteOn(1,57,uint8(100)),37);
    plugin.processBlock(buffer,midi);
    check(buffer.getMagnitude(0,37)==0 && buffer.getMagnitude(37,91)>.001f,"Note timing");
    midi.clear();
    midi.addEvent(MidiMessage::noteOff(1,57),0);
    for (int i=0;i<150;++i) {
        buffer.clear();
        plugin.processBlock(buffer,midi);
        midi.clear();
    }
    check(buffer.getMagnitude(0,128)==0,"Release");
    auto& quality=parameter(plugin,"Quality");
    auto& sound=parameter(plugin,"Sound");
    quality.setValueNotifyingHost(1);
    sound.setValueNotifyingHost(1);
    plugin.processBlock(buffer,midi);
    MemoryBlock state;
    plugin.getStateInformation(state);
    quality.setValueNotifyingHost(0);
    sound.setValueNotifyingHost(0);
    plugin.processBlock(buffer,midi);
    plugin.setStateInformation(state.getData(),int(state.getSize()));
    check(quality.getValue()==1 && sound.getValue()==1,"State recall");
    if (argc==2) {
        editorPresetChecks();
        bridgeChecks();
        auto& pickup=parameter(plugin,"Pickup");
        check(pickup.isAutomatable() && pickup.getNumSteps()==std::size(sst::pickups) && pickup.getValue()==0,"Pickup metadata");
        for (auto& model:sst::pickups) {
            pickup.setValueNotifyingHost(pickup.getValueForText(model.name));
            check(pickup.getCurrentValueAsText()==model.name,"Pickup label");
        }
        auto& amp=parameter(plugin,"Amp Gain");
        check(amp.isAutomatable() && amp.getValue()==0 && amp.getValueForText("5")==.5f,"Amp Gain metadata");
        auto& tone=parameter(plugin,"Tone");
        check(tone.isAutomatable() && tone.getValue()==.5f && tone.getValueForText("5")==.5f,"Tone metadata");
        // Skip the wrapper's synthetic MIDI CC and bypass parameters.
        const char* names[]={"Sound","Quality","Output (%)","Ring offset","Pick position offset",
                             "Feed offset","Width offset","Side modes offset","Touch string",
                             "Touch point offset","MPE (1-48 semitones)","Player","Palm Mute","Contact Sounds","Player Mode","Tone","Pickup","Amp Gain","Room Type","Room Amount",
                             "Phaser","Phaser Amount","Delay","Delay Amount","Preset Load","Fret Grind","Groove"};
        auto& groove=parameter(plugin,"Groove");
        check(groove.isAutomatable() && groove.getNumSteps()==3 && groove.getValue()==1 &&
              groove.getValueForText("Half")==.5f && groove.getValueForText("Off")==0.f,"Groove metadata");
        auto& grind=parameter(plugin,"Fret Grind");
        check(grind.isAutomatable() && grind.getNumSteps()==3 && grind.getDefaultValue()==1 && grind.getValue()==1 &&
              grind.getValueForText("Half")==.5f && grind.getValueForText("Full")==1.f,"Fret Grind metadata");
        for (auto name:names) {
            auto& p=parameter(plugin,name);
            p.setValueNotifyingHost(p.getNumSteps()==8?5.f/7:p.getNumSteps()==2?1.f:p.getNumSteps()==sst::soundCount?35.f/(sst::soundCount-1):p.getNumSteps()==7?4.f/6:p.getNumSteps()==5?.75f:p.getNumSteps()==3?.5f:.65f);
        }
        plugin.processBlock(buffer,midi);
        plugin.getStateInformation(state);
        auto fresh=format.createInstanceFromDescription(*types[0],48000,128,error);
        check(fresh!=nullptr,error);
        fresh->setStateInformation(state.getData(),int(state.getSize()));
        fresh->prepareToPlay(48000,128);
        fresh->processBlock(buffer,midi);
        for (auto name:names)
            check(std::abs(parameter(*fresh,name).getValue()-parameter(plugin,name).getValue())<1e-5f,
                  String("Fresh instance recall ")+name+" "+String(parameter(*fresh,name).getValue(),8)+" vs "+String(parameter(plugin,name).getValue(),8));
        // No editor is open. Host Sound changes must recall the complete
        // voicing without affecting the independent parameters above.
        auto& scope=parameter(plugin,"Preset Load");
        check(scope.getNumSteps()==3 && scope.getValue()==.5f,"Load scope state");
        scope.setValueNotifyingHost(0);
        std::vector<float> independent;
        for (auto name:names) independent.push_back(parameter(plugin,name).getValue());
        for (int index=0;index<sst::soundCount;++index) {
            sound.setValueNotifyingHost(float(index)/(sst::soundCount-1));
            std::thread([&]{ plugin.processBlock(buffer,midi); }).join();
            MemoryBlock selected;
            plugin.getStateInformation(selected);
            fresh->setStateInformation(selected.getData(),int(selected.getSize()));
            auto expected=sst::voiceValues(sst::sounds[index]);
            for (size_t j=0;j<expected.size();++j) {
                auto label=names[sst::voiceIndices[j]];
                auto value=parameter(*fresh,label).getValue();
                check(std::abs(parameter(plugin,label).getValue()-value)<1e-5,
                      String(sst::sounds[index].name)+" stale host control "+label);
                check(std::abs(value-expected[j])<1e-5,
                      String(sst::sounds[index].name)+" recall "+label+" "+String(value)+" vs "+String(expected[j]));
            }
            for (int j:{1,2,3,4,5,6,7,8,9,10,11,14,sst::grindIndex,sst::grooveIndex})
                check(std::abs(parameter(plugin,names[j]).getValue()-independent[j])<1e-5f,
                      String("Changed independent control ")+names[j]);
        }
        // Check the two partial scopes with independent references.
        for (int load:{2,1}) {
            scope.setValueNotifyingHost(load*.5f);
            parameter(plugin,"Amp Gain").setValueNotifyingHost(.63f);
            parameter(plugin,"Phaser").setValueNotifyingHost(.25f);
            parameter(plugin,"Delay").setValueNotifyingHost(1.f);
            parameter(plugin,"Room Type").setValueNotifyingHost(.75f);
            // Commit the existing rig first. A direct Amp automation event
            // in the same host block as Sound would override the new preset.
            std::thread([&]{ plugin.processBlock(buffer,midi); }).join();
            for (int index:{22,14,24,0}) {
                auto expected=sst::voiceValues(sst::sounds[index]);
                for (size_t j=load==1?5:2;j<expected.size();++j)
                    expected[j]=parameter(plugin,names[sst::voiceIndices[j]]).getValue();
                sound.setValueNotifyingHost(float(index)/(sst::soundCount-1));
                std::thread([&]{ plugin.processBlock(buffer,midi); }).join();
                for (size_t j=0;j<expected.size();++j) {
                    auto label=names[sst::voiceIndices[j]];
                    check(std::abs(parameter(plugin,label).getValue()-expected[j])<1e-5f,
                          String("Partial preset recall ")+String(load)+" slot "+String(index)+" "+label+" wanted "+String(expected[j])+" got "+String(parameter(plugin,label).getValue()));
                }
            }
        }
        fresh->releaseResources();
    }
    if (argc==4 && String(argv[2])=="--audit") {
        audit(plugin,argv[3]);
    }
    if (argc>=3 && String(argv[2])=="--bench") benchmark(plugin,argc>3?argv[3]:nullptr);
    plugin.releaseResources();
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<std::endl;
    return 1;
}
