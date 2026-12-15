#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include "Bridge.h"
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
                             "Touch point offset","MPE (48 semitones)"};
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
