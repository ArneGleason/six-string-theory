#include <juce_audio_processors/juce_audio_processors.h>
#include <bitset>
#include "Bridge.h"
#if JUCE_MAC || JUCE_WINDOWS
#include "Editor.h"
#endif

namespace {
juce::StringArray names() {
    juce::StringArray result;
    for (auto& sound:sst::sounds)
        result.add(juce::String::fromUTF8(sound.bank)+" / "+juce::String::fromUTF8(sound.name));
    return result;
}

juce::StringArray pickupNames() {
    juce::StringArray result;
    for (auto& pickup:sst::pickups) result.add(pickup.name);
    return result;
}

class Instrument final : public juce::AudioProcessor {
    sst::Space space;
    sst::Effects effects;
    sst::Engine engine;
    sst::Bridge bridge;
    using Keys=std::bitset<16*128>;
    Keys down;
    template<class T, class... Args>
    T* param(const char* id,const char* label,Args... args) {
        auto* p=new T(juce::ParameterID{id,1},label,args...);
        addParameter(p);
        return p;
    }
    using Choice=juce::AudioParameterChoice;
    using Float=juce::AudioParameterFloat;
    using Toggle=juce::AudioParameterBool;
    struct SoundChoice : Choice {
        using Choice::Choice;
        Instrument* owner=nullptr;
        std::atomic<int> last{0};
        std::atomic<unsigned> refresh{0};
        void valueChanged(int index) override {
            if (last.exchange(index)==index || !owner) return;
            const auto values=owner->bridge.voiceFor(index);
            // Host-initiated changes can arrive on the render thread. Do
            // not begin gestures or send automation back to the host here.
            unsigned changed=0;
            for (size_t i=0;i<values.size();++i) {
                if (!sst::recallParameter(owner->scope->getIndex(),sst::voiceIndices[i])) continue;
                auto* p=owner->getParameters()[sst::voiceIndices[i]];
                if (std::abs(p->getValue()-values[i])<1e-6f) continue;
                p->setValue(values[i]);
                changed|=1u<<i;
            }
            if (changed) refresh.fetch_or(changed);
        }
    };
    SoundChoice* sound=param<SoundChoice>("sound","Sound",names(),0);
    Choice* quality=param<Choice>("quality","Quality",juce::StringArray{"Full","Economy"},0);
    Float* level=param<Float>("level","Output (%)",0.f,100.f,75.f);
    Float* ring=param<Float>("ring","Ring offset",-100.f,100.f,0.f);
    Float* position=param<Float>("position","Pick position offset",-45.f,45.f,0.f);
    Float* feed=param<Float>("feed","Feed offset",-100.f,100.f,0.f);
    Float* width=param<Float>("width","Width offset",-100.f,100.f,0.f);
    Float* side=param<Float>("side","Side modes offset",-200.f,200.f,0.f);
    Toggle* touch=param<Toggle>("touch","Touch string",false);
    Float* point=param<Float>("point","Touch point offset",-96.f,96.f,0.f);
    Toggle* mpe=param<Toggle>("mpe","MPE (1-48 semitones)",false);
    Choice* player=param<Choice>("player","Player",juce::StringArray(sst::playerNames,int(std::size(sst::playerNames))),0);
    Float* palm=param<Float>("palmMute","Palm Mute",0.f,100.f,float(sst::sounds[0].palmMute));
    // Keep the existing host ID and index. Full retains the approved lift ceiling.
    Choice* contacts=param<Choice>("fretLift","Contact Sounds",juce::StringArray{"Off","Half","Full"},sst::sounds[0].contactSounds);
    Choice* mode=param<Choice>("playerMode","Player Mode",juce::StringArray{"I","II","III"},0);
    Float* tone=param<Float>("tone","Tone",0.f,10.f,float(sst::sounds[0].tone));
    Choice* pickup=param<Choice>("pickup","Pickup",pickupNames(),sst::sounds[0].pickup);
    Float* amp=param<Float>("ampGain","Amp Gain",0.f,10.f,float(sst::sounds[0].amp));
    Choice* room=param<Choice>("spaceRoom","Room Type",juce::StringArray{"Dry","Booth","Studio","Small Hall","Large Hall"},sst::sounds[0].room);
    Float* wet=param<Float>("spaceAmount","Room Amount",0.f,100.f,float(sst::sounds[0].wet));
    sst::FxSettings fxValues() const {
        sst::FxSettings settings;
        for (size_t i=0;i<std::size(sst::fxFields);++i) {
            const auto& f=sst::fxFields[i];
            const double value=getParameters()[sst::fxStart+int(i)]->getValue()*f.high;
            settings.*f.key=f.choices?std::round(value):value;
        }
        return settings;
    }
    Choice* scope=nullptr;
    Choice* grind=nullptr;
    Choice* groove=nullptr;
    struct Cycle {
        double next=INFINITY, period=0, start=0, bar=0;
    };
    Cycle readClock() {
        if (auto* head=getPlayHead()) if (auto pos=head->getPosition()) {
            auto meter=pos->getTimeSignature().orFallback(juce::AudioPlayHead::TimeSignature{});
            if (!pos->getIsPlaying() && engine.hand.running) down.reset();
            auto loop=pos->getLoopPoints();
            double ppq=pos->getPpqPosition().orFallback(NAN);
            // A loop landing exactly between blocks never visits advanceTo's
            // in-block wrap. Distinguish it from a transport seek.
            bool wrapped=pos->getIsLooping() && loop && engine.hand.synced &&
                         ppq<engine.hand.beat && std::abs(ppq-loop->ppqStart)<.025 &&
                         std::abs(engine.hand.beat-loop->ppqEnd)<.025;
            engine.setClock(pos->getIsPlaying(),pos->getBpm().orFallback(0.),ppq,
                            pos->getPpqPositionOfLastBarStart().orFallback(0.),
                            4.*meter.numerator/std::max(1,meter.denominator),wrapped);
            // VST3 can supply one transport position for a block that
            // contains events on both sides of the loop boundary.
            const auto& h=engine.hand;
            if (!engine.playerLoop() && h.synced && pos->getIsLooping() && loop) {
                double start=loop->ppqStart, end=loop->ppqEnd;
                double samples=engine.rate*60/h.bpm;
                double period=(end-start)*samples;
                if (std::isfinite(period) && period>=1 && h.beat<=end) {
                    double bar=h.bar+h.barLength*std::floor((start-h.bar)/h.barLength);
                    return {(end-h.beat)*samples,period,start,bar};
                }
            }
            return {};
        }
        engine.setClock(false,0,0,0,4);
        return {};
    }
public:
    Instrument():AudioProcessor(BusesProperties().withOutput("Out",juce::AudioChannelSet::stereo(),true)) {
        for (auto& f:sst::fxFields) {
            const auto home=sst::sounds[0].fx.*f.key;
            if (f.choices) param<Choice>(f.id,f.label,juce::StringArray(f.choices,int(f.high)+1),int(home));
            else param<Float>(f.id,f.label,0.f,100.f,float(home));
        }
        scope=param<Choice>("presetScope","Preset Load",juce::StringArray{"Full chain","Through amp","Sound only"},0);
        jassert(scope->getParameterIndex()==sst::scopeIndex);
        grind=param<Choice>("fretGrind","Fret Grind",juce::StringArray{"Off","Half","Full"},2);
        jassert(grind->getParameterIndex()==sst::grindIndex);
        groove=param<Choice>("groove","Groove",juce::StringArray{"Off","Half","Full"},2);
        jassert(groove->getParameterIndex()==sst::grooveIndex);
        sound->owner=this;
    }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool supportsMPE() const override { return true; }
    bool isMidiEffect() const override { return false; }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        return b.getMainOutputChannelSet()==juce::AudioChannelSet::stereo() && b.getMainInputChannelSet().isDisabled();
    }
    double getTailLengthSeconds() const override { return 65; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override {
       #if JUCE_MAC || JUCE_WINDOWS
       #if JUCE_WINDOWS
        if (!sst::Editor::supported()) return new juce::GenericAudioProcessorEditor(*this);
       #endif
        return new sst::Editor(*this,bridge);
       #else
        return new juce::GenericAudioProcessorEditor(*this);
       #endif
    }
    void reset() override {
        down.reset();
        double rate=engine.rate;
        auto settings=engine.controls;
        int run=engine.run;
        auto custom=engine.custom;
        int index=engine.customIndex;
        auto range=engine.memberRange;
        engine.stopTrack();
        bool whammy=engine.whammy,bypass=engine.bypassSide;
        engine.resetInPlace();
        engine.rate=rate;
        space.reset();
        effects.reset();
        engine.effects=&effects;
        engine.space=&space;
        engine.controls=settings;
        engine.run=run;
        engine.custom=custom;
        engine.customIndex=index;
        engine.memberRange=range;
        engine.whammy=whammy;
        engine.bypassSide=bypass;
    }
    void prepareToPlay(double rate,int) override { space.prepare(rate); effects.prepare(rate); reset(); engine.rate=rate; }
    void releaseResources() override { reset(); }
    void processBlock(juce::AudioBuffer<float>& audio,juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals guard;
        // JUCE suppresses nested notifications in a VST3 parameter callback.
        // Publish the final values after all incoming lanes have been applied.
        // In a synchronous message-thread render JUCE would feed these back
        // into the next input block as host edits. Only use the audio queue.
        if (auto mask=sound->refresh.exchange(0); mask && !juce::MessageManager::getInstance()->isThisTheMessageThread())
            for (size_t i=0;i<std::size(sst::voiceIndices);++i) {
                if (!(mask & (1u<<i))) continue;
                auto* p=getParameters()[sst::voiceIndices[i]];
                p->sendValueChangedMessageToListeners(p->getValue());
            }
        const double contactMix=contacts->getIndex()*.5;
        engine.configure({sound->getIndex(),quality->getIndex()==1,touch->get(),mpe->get(),
                          level->get(),ring->get(),position->get(),feed->get(),width->get(),point->get(),side->get(),
                          static_cast<sst::Player>(player->getIndex()),palm->get()*.01,contactMix*.5,mode->getIndex(),contactMix,tone->get(),pickup->getIndex(),amp->get(),fxValues(),grind->getIndex()*.5,groove->getIndex()*.5});
        bridge.consume(engine);
        // Temporary sections have their own room. Restore the current host
        // settings even if Sound changed during the audition.
        const double amount=wet->get()*.01;
        const int next=amount>0?room->getIndex():0;
        if (engine.part>=0) {
            engine.savedRoom=next;
            engine.savedWet=amount;
        } else if (next!=space.next || amount!=space.amount) engine.setSpace(next,amount);
        auto cycle=readClock();
        int cursor=0;
        auto renderTo=[&](int end) {
            if (end<=cursor) return;
            engine.render(audio.getWritePointer(0,cursor),audio.getWritePointer(1,cursor),end-cursor);
            cursor=end;
        };
        auto advanceTo=[&](int end) {
            // Wrap before dispatching events at this sample. Leave a wrap
            // exactly at the block end to the next host position update.
            // A host may truncate the MIDI offset for a fractional frame.
            // Use the containing frame, with a tiny allowance for PPQ
            // conversion error at an exact integer. Never move the MIDI.
            while (cycle.next+1e-6<std::min(end+1,audio.getNumSamples())) {
                renderTo(int(cycle.next+1e-6));
                engine.setClock(true,engine.hand.bpm,cycle.start,cycle.bar,engine.hand.barLength,true);
                cycle.next+=cycle.period;
            }
            renderTo(end);
        };
        for (auto it=midi.begin();it!=midi.end();) {
            int sample=(*it).samplePosition;
            advanceTo(std::clamp(sample,0,audio.getNumSamples()));
            // Inspect only this sample. A release for an already held
            // channel/key belongs to the old note, even if listed second.
            Keys releases;
            auto end=it;
            for (;end!=midi.end() && (*end).samplePosition==sample;++end) {
                auto event=*end;
                if (event.numBytes!=3) continue;
                auto* d=event.data;
                if ((d[0]>>4)==8 || ((d[0]>>4)==9 && !d[2]))
                    releases[(d[0]&15)*128+(d[1]&127)]=true;
            }
            for (;it!=end;++it) {
                auto event=*it;
                if (event.numBytes!=3 || event.data[0]>=0xf0) continue;
                int status=event.data[0], key=event.data[1]&127, value=event.data[2]&127;
                int kind=status>>4, id=(status&15)*128+key;
                if (kind==9 && value) {
                    if (down[id] && releases[id]) {
                        engine.midi(0x80|(status&15),key,0);
                        releases[id]=false;
                    }
                    down[id]=true;
                } else if (kind==8 || kind==9) {
                    if (!releases[id]) continue;
                    releases[id]=down[id]=false;
                } else if (kind==11 && (key==120 || key==123)) down.reset();
                engine.midi(status,key,value);
            }
        }
        advanceTo(audio.getNumSamples());
        midi.clear();
        bridge.publish(engine);
    }
    void getStateInformation(juce::MemoryBlock& data) override {
        juce::XmlElement xml("SixStringTheory1");
        xml.setAttribute("playerCount",int(std::size(sst::playerNames)));
        for (auto* p:getParameters()) xml.setAttribute(static_cast<juce::AudioProcessorParameterWithID*>(p)->paramID,p->getValue());
        {
            juce::ScopedLock lock(bridge.writers);
            xml.setAttribute("editor",bridge.saved);
        }
        copyXmlToBinary(xml,data);
    }
    void setStateInformation(const void* data,int size) override {
        auto xml=getXmlFromBinary(data,size);
        if (!xml || !xml->hasTagName("SixStringTheory1")) return;
        // Before Space was a host parameter the room lived in the editor
        // snapshot. Old projects without an editor always played dry.
        auto state=juce::JSON::parse(xml->getStringAttribute("editor"));
        sst::Edit c;
        const bool hasEditorState=state["patch"].isObject() && state["slots"].size()==2;
        if (hasEditorState)
            c=sst::editCommand(int(sst::bounded(state["index"],0,sst::soundCount-1)),state["patch"],state["space"]);
        // Without an editor there is no custom slot. Subsequent selections
        // of the same host index must still load its factory voicing.
        for (auto* p:getParameters()) {
            double v=xml->getDoubleAttribute(static_cast<juce::AudioProcessorParameterWithID*>(p)->paramID,
                                             (p==player || p==palm || p==contacts || p==mode)?0.f:
                                             p==room?c.room*.25:p==wet?c.amount:
                                             p==tone?.5:(p==pickup || p==amp)?0.:
                                             p->getParameterIndex()>=sst::fxStart?p->getDefaultValue():p->getValue());
            // Projects saved before the effects were added open bypassed.
            int field=p->getParameterIndex()-sst::fxStart;
            if (field>=0 && field<int(std::size(sst::fxFields))) {
                auto& f=sst::fxFields[field];
                if (!xml->hasAttribute(f.id)) v=(sst::FxSettings{}.*f.key)/f.high;
            }
            // Older states predate the explicit choice count.
            if (p==player) {
                int count=xml->getIntAttribute("playerCount",xml->hasAttribute("playerMode")?7:6);
                v=std::round(v*(count-1.))/(std::size(sst::playerNames)-1);
            }
            if (std::isfinite(v)) p->setValueNotifyingHost(float(std::clamp(v,0.,1.)));
        }
        sound->refresh=0;
        juce::ScopedLock lock(bridge.writers);
        bridge.saved=hasEditorState?xml->getStringAttribute("editor"):juce::String();
        if (c.index==sound->getIndex()) {
            c.room=c.sound.room=room->getIndex();
            c.amount=wet->get()*.01;
            c.sound.wet=wet->get();
            c.sound.pickup=pickup->getIndex();
            c.sound.tone=tone->get();
            c.sound.amp=amp->get();
            c.sound.fx=fxValues();
            c.sound.contactSounds=contacts->getIndex();
            c.sound.palmMute=palm->get();
        }
        c.manual=false;
        bridge.post(c,true);
        ++bridge.revision;
    }
};
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Instrument; }
