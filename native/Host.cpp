#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include "Bridge.h"
#include "PitchChecks.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <numeric>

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
    start.index=9;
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
    for (int index:{0,45,35}) for (int eco:{0,1}) for (int frames:{64,128,256,512}) {
        constexpr double rate=48000;
        plugin.releaseResources();
        sound.setValueNotifyingHost(index/54.f);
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
    check(sound.getNumSteps()==55,"Factory size");
    for (int i=0;i<55;++i) for (int eco:{0,1}) {
        plugin.releaseResources();
        sound.setValueNotifyingHost(i/54.f);
        quality.setValueNotifyingHost(float(eco));
        plugin.prepareToPlay(48000,128);
        AudioBuffer<float> buffer(2,128);
        MidiBuffer midi;
        for (int b=0;b<375;++b) {
            midi.clear();
            buffer.clear();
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
    if (argc==3 && String(argv[2])=="--pitch") {
        bool ok=pitchcheck::run(plugin,parameter(plugin,"MPE (1-48 semitones)"),parameter(plugin,"Quality"));
        plugin.releaseResources();
        return ok?0:1;
    }
    if (argc==2) { tourChecks(); hostChecks(plugin); }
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
        bridgeChecks();
        // Skip the wrapper's synthetic MIDI CC and bypass parameters.
        const char* names[]={"Sound","Quality","Output (%)","Ring offset","Pick position offset",
                             "Feed offset","Width offset","Side modes offset","Touch string",
                             "Touch point offset","MPE (1-48 semitones)"};
        for (auto name:names) {
            auto& p=parameter(plugin,name);
            p.setValueNotifyingHost(p.getNumSteps()==2?1.f:p.getNumSteps()==55?35.f/54:.65f);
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
                  String("Fresh instance recall ")+name);
        fresh->releaseResources();
    }
    if (argc==4 && String(argv[2])=="--audit") audit(plugin,argv[3]);
    if (argc>=3 && String(argv[2])=="--bench") benchmark(plugin,argc>3?argv[3]:nullptr);
    plugin.releaseResources();
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<std::endl;
    return 1;
}
