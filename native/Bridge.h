#pragma once
#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include "Engine.h"

namespace sst {
struct Command {
    enum Kind { guide, start, on, off, stop, bend, vibrato, cue, reset, close, tourSettings } kind=stop;
    int index=0,section=-1,run=0;
    unsigned generation=0;
    Note note;
    double value=0;
    bool click=true;
    double groove=.5;
    void apply(Engine& e) const {
        switch (kind) {
        case guide: e.startGuide(index,value); break;
        case start:
            if (index==tourIndex) e.tourOptions(click,groove);
            e.startTrack(index,section,run);
            break;
        case tourSettings:
            if (e.touring() && run==e.run) e.tourOptions(click,groove);
            break;
        case on: e.on(note); break;
        case off: e.off(note.key,note.channel); break;
        case stop: e.stopTrack(); e.silence(); break;
        case bend: e.wheels[0]=value; e.editorPitch=true; break;
        case vibrato: e.wheel=value; e.editorMod=true; break;
        case cue: e.cue=index; break;
        case reset: e.midi(0xb0,121,0); break;
        case close:
            e.stopTrack();
            if (e.editorPitch) e.wheels[0]=0;
            if (e.editorMod) e.wheel=0;
            e.editorPitch=e.editorMod=false;
            e.manual=false;
            for (auto& a:e.voices) if (a.note.channel>16) a.off();
            for (auto& event:e.pending) if (event.note.channel>16) event={};
            for (int i=e.size-1;i>=0;--i)
                if (e.group[i].channel>16) e.off(e.group[i].key,e.group[i].channel);
            break;
        }
    }
};

struct Edit {
    int index=-1, section=-1, run=0;
    unsigned generation=0;
    Sound sound{};
    bool whammy=true, bypass=false, manual=false;
    double range=48,amount=0;
    int room=0;
    void apply(Engine& e) const {
        if (section>=0) {
            if (e.run!=run || e.part!=section || section>=16) return;
            e.patchChanging(sound.patch);
            e.scene=sound;
            e.sceneWhammy=whammy;
            e.sceneBypass=bypass;
            e.sceneManual=manual;
            e.setSpace(room,std::min(.4,amount));
        } else {
            if (e.part<0) e.patchChanging(sound.patch);
            e.custom=sound;
            e.customIndex=index;
            e.whammy=whammy;
            e.bypassSide=bypass;
            e.memberRange=range;
            e.manual=manual;
            if (e.part>=0) {
                e.savedRoom=amount?room:0;
                e.savedWet=amount;
                return;
            }
            e.setSpace(room,amount);
        }
        e.smoothed.source=sound.patch.source;
        e.smoothed.path=sound.patch.path;
        e.smoothed.body=sound.patch.body;
        e.smoothed.damper=sound.patch.damper;
        e.smoothed.damping=sound.patch.damping;
        e.smoothed.octave=sound.patch.octave;
        e.smoothed.upperBeats=sound.patch.upperBeats;
        e.smoothed.bendDown=sound.patch.bendDown;
        e.smoothed.bendUp=sound.patch.bendUp;
        e.smoothed.bendSpread=sound.patch.bendSpread;
        e.smoothed.vibDepth=sound.patch.vibDepth;
        e.smoothed.vibRate=sound.patch.vibRate;
        e.spreadMods=false;
        for (auto& mod:sound.mods) if (mod.pattern) e.spreadMods=true;
    }
};

inline double bounded(juce::var v,double low,double high) {
    double x=double(v);
    return std::isfinite(x)?std::clamp(x,low,high):low;
}
inline Edit editCommand(int index,const juce::var& patch,const juce::var& space) {
    Edit c;
    c.index=index;
    auto room=space["room"].toString();
    c.room=room=="Booth"?1:room=="Studio"?2:room=="Small Hall"?3:room=="Large Hall"?4:0;
    c.amount=bounded(space["amount"],0,100)*.01;
    c.whammy=patch.getProperty("whammy",true);
    c.bypass=patch["bypassSide"];
    c.sound.firstKey=patch["timing"]=="First key";
    c.manual=patch["touching"];
    c.sound.pickup=int(bounded(patch["pickup"],0,std::size(pickups)-1));
    c.sound.room=c.room;
    c.sound.wet=c.amount*100;
    c.sound.palmMute=bounded(patch["palmMute"],0,100);
    c.sound.contactSounds=int(bounded(patch.getProperty("contactSounds",2),0,2));
    for (auto& f:fxFields)
        c.sound.fx.*f.key=bounded(patch.getProperty(f.id,c.sound.fx.*f.key),0,f.high);
    c.sound.amp=bounded(patch["amp"],0,10);
    c.sound.tone=bounded(patch.getProperty("tone",5),0,10);
    c.range=bounded(patch.getProperty("memberRange",48),1,48);
    int count=0;
    for (auto& f:fields) {
        auto value=patch[f.name];
        double& dest=c.sound.patch.*f.key;
        if (f.choices[0]) {
            for (int k=0;f.choices[k];++k) if (value.toString()==f.choices[k]) dest=k;
        } else dest=bounded(value,f.low,f.high);
        auto m=patch["mods"][f.name];
        if (!bool(m["enabled"]) || double(m["amount"])<=0) continue;
        auto mode=m["mode"].toString();
        c.sound.mods[count++]={f.key,f.low,f.high,bounded(m["amount"],0,100),bounded(m["speed"],.02,10),
                                mode=="Straight"?1:mode=="Invert"?2:mode=="Mix"?3:0};
    }
    // MSVC can zero-fill unused data-member pointers in this aggregate.
    // Offset zero is Patch::volume, so an unused slot would clamp it to zero.
    static_assert(std::size(c.sound.mods)>std::size(fields));
    c.sound.mods[count].key=nullptr;

    return c;
}

// The writer and reader own distinct slots. Only the middle slot swaps
// hands. Coalesce continuous edits even during prolonged host suspension.
struct LatestEdit {
    static_assert(std::atomic<int>::is_always_lock_free);
    static constexpr int dirty=4;
    Edit edits[3];
    int writeIndex=0, readIndex=1;
    std::atomic<int> middle{2};
    void post(const Edit& c,unsigned generation) {
        edits[writeIndex]=c;
        edits[writeIndex].generation=generation;
        writeIndex=middle.exchange(writeIndex|dirty,std::memory_order_acq_rel)&3;
    }
    bool take() {
        if (!(middle.load(std::memory_order_acquire)&dirty)) return false;
        readIndex=middle.exchange(readIndex,std::memory_order_acq_rel)&3;
        return true;
    }
    Edit& current() { return edits[readIndex]; }
};

// Only the instrument controls belong to a Sound change. Keep the existing
// host parameter order and leave output, routing, performer and offsets alone.
inline constexpr int fxStart=20;
inline constexpr int scopeIndex=fxStart+int(std::size(fxFields));
inline constexpr int grindIndex=scopeIndex+1;
inline constexpr int grooveIndex=grindIndex+1;
// Scope filters Sound changes only. Project restore and explicit snapshots
// own all parameters. Keep palm and contact with the instrument in every mode.
inline bool recallParameter(int scope,int index) {
    return scope==0 || index<(scope==1?18:15);
}
inline constexpr int voiceIndices[]={12,13,15,16,17,18,19,20,21,22,23};
static_assert(std::size(voiceIndices)==7+std::size(fxFields));
using VoiceValues=std::array<float,std::size(voiceIndices)>;
inline VoiceValues voiceValues(const Sound& s) {
    VoiceValues result={float(s.palmMute*.01),s.contactSounds*.5f,float(s.tone*.1),
            s.pickup/6.f,float(s.amp*.1),s.room*.25f,float(s.wet*.01)};
    for (size_t i=0;i<std::size(fxFields);++i) {
        const auto& f=fxFields[i];
        result[7+i]=float((s.fx.*f.key)/f.high);
    }
    return result;
}

// Producers serialize off the render thread. The consumer never waits.
struct Bridge {
    // Sound automation can revisit the edited slot with the window closed.
    // The audio thread never waits for a UI writer or reads the saved JSON.
    juce::SpinLock voiceLock;
    int editedIndex=-1;
    VoiceValues editedVoice{};
    VoiceValues voiceFor(int index) const {
        juce::SpinLock::ScopedTryLockType lock(voiceLock);
        if (lock.isLocked() && editedIndex==index) return editedVoice;
        return voiceValues(sounds[index]);
    }
    juce::CriticalSection writers;
    juce::String saved;
    LatestEdit patch, tour;
    unsigned generation=0, applied=0;
    bool pending=false;
    Command commands[128];
    juce::AbstractFifo fifo{128};
    std::atomic<bool> overflow{false};
    std::atomic<int> revision{0};
    enum Slot { free, requested, ready };
    std::atomic<int> slot{free};
    Engine frame;
    void post(const Edit& c,bool restore=false) {
        juce::ScopedLock lock(writers);
        if (restore) ++generation;
        if (c.section<0) {
            juce::SpinLock::ScopedLockType voiceGuard(voiceLock);
            editedVoice=voiceValues(c.sound);
            editedIndex=c.index;
        }
        (c.section<0?patch:tour).post(c,generation);
    }
    void post(const Command& c) {
        juce::ScopedLock lock(writers);
        auto w=fifo.write(1);
        if (w.blockSize1) {
            commands[w.startIndex1]=c;
            commands[w.startIndex1].generation=generation;
        }
        else overflow=true;
    }
    void consume(Engine& engine) {
        // Snapshot edits before the FIFO so an earlier Start cannot be missed.
        const bool sceneReceived=tour.take();
        auto read=fifo.read(fifo.getNumReady());
        const bool received=patch.take();
        if (received) pending=true;
        auto& edit=patch.current();
        if (edit.generation!=applied) {
            applied=edit.generation;
            engine.stopTrack();
            auto rate=engine.rate;
            auto controls=engine.controls;
            auto space=engine.space;
            auto effects=engine.effects;
            engine.resetInPlace();
            engine.rate=rate;
            engine.controls=controls;
            engine.space=space;
            engine.effects=effects;
            if (effects) effects->reset();
            if (space) { space->set(edit.room,edit.amount); space->reset(); }
        }
        // Per-note travel is a controller setting, even when Sound
        // automation selects a different preset from the saved edit.
        if (received) engine.memberRange=edit.range;
        if (edit.index==engine.controls.sound &&
            (pending || engine.customIndex!=edit.index)) {
            edit.apply(engine);
            edit.manual=false;
            pending=false;
        }
        read.forEach([&](int i){
            if (commands[i].generation==applied) commands[i].apply(engine);
        });
        if (sceneReceived) {
            auto& scene=tour.current();
            if (scene.generation==applied && engine.track==&tracks[tourIndex] && engine.run==scene.run) {
                // A start and a knob drag can arrive in the same block.
                if (engine.part<0) engine.schedule(1,true);
                scene.apply(engine);
            }
        }
        if (overflow.exchange(false)) {
            engine.stopTrack();
            engine.silence();
            engine.wheels[0]=engine.wheel=0;
            engine.manual=false;
        }
    }
    void publish(Engine& engine) {
        auto state=slot.load(std::memory_order_acquire);
        if (state==free) engine.activity={};
        if (state!=requested) return;
        frame=engine;
        engine.activity={};
        slot.store(ready,std::memory_order_release);
    }
};
}
