#include <juce_audio_processors/juce_audio_processors.h>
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

class Instrument final : public juce::AudioProcessor {
    sst::Space space;
    sst::Engine engine;
    sst::Bridge bridge;
    template<class T, class... Args>
    T* param(const char* id,const char* label,Args... args) {
        auto* p=new T(juce::ParameterID{id,1},label,args...);
        addParameter(p);
        return p;
    }
    using Choice=juce::AudioParameterChoice;
    using Float=juce::AudioParameterFloat;
    using Toggle=juce::AudioParameterBool;
    Choice* sound=param<Choice>("sound","Sound",names(),0);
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
public:
    Instrument():AudioProcessor(BusesProperties().withOutput("Out",juce::AudioChannelSet::stereo(),true)) {}
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool supportsMPE() const override { return true; }
    bool isMidiEffect() const override { return false; }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        return b.getMainOutputChannelSet()==juce::AudioChannelSet::stereo() && b.getMainInputChannelSet().isDisabled();
    }
    double getTailLengthSeconds() const override { return 12; }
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
        double rate=engine.rate;
        auto settings=engine.controls;
        int run=engine.run;
        auto custom=engine.custom;
        int index=engine.customIndex;
        auto range=engine.memberRange;
        bool firstKey=engine.firstKey;
        engine.stopTrack();
        bool whammy=engine.whammy,bypass=engine.bypassSide;
        engine.resetInPlace();
        engine.rate=rate;
        space.reset();
        engine.space=&space;
        engine.controls=settings;
        engine.run=run;
        engine.custom=custom;
        engine.customIndex=index;
        engine.memberRange=range;
        engine.firstKey=firstKey;
        engine.whammy=whammy;
        engine.bypassSide=bypass;
    }
    void prepareToPlay(double rate,int) override { space.prepare(rate); reset(); engine.rate=rate; }
    void releaseResources() override { reset(); }
    void processBlock(juce::AudioBuffer<float>& audio,juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals guard;
        engine.configure({sound->getIndex(),quality->getIndex()==1,touch->get(),mpe->get(),
                          level->get(),ring->get(),position->get(),feed->get(),width->get(),point->get(),side->get()});
        bridge.consume(engine);
        int cursor=0;
        auto renderTo=[&](int end) {
            if (end<=cursor) return;
            engine.render(audio.getWritePointer(0,cursor),audio.getWritePointer(1,cursor),end-cursor);
            cursor=end;
        };
        for (auto event:midi) {
            if (event.numBytes!=3 || event.data[0]>=0xf0) continue;
            renderTo(std::clamp(event.samplePosition,0,audio.getNumSamples()));
            engine.midi(event.data[0],event.data[1]&127,event.data[2]&127);
        }
        renderTo(audio.getNumSamples());
        midi.clear();
        bridge.publish(engine);
    }
    void getStateInformation(juce::MemoryBlock& data) override {
        juce::XmlElement xml("SixStringTheory1");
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
        for (auto* p:getParameters()) {
            double v=xml->getDoubleAttribute(static_cast<juce::AudioProcessorParameterWithID*>(p)->paramID,p->getValue());
            if (std::isfinite(v)) p->setValueNotifyingHost(float(std::clamp(v,0.,1.)));
        }
        juce::ScopedLock lock(bridge.writers);
        bridge.saved=xml->getStringAttribute("editor");
        auto state=juce::JSON::parse(bridge.saved);
        int index=sound->getIndex();
        sst::Edit c;
        if (state["patch"].isObject() && state["slots"].size()==2)
            c=sst::editCommand(int(sst::bounded(state["index"],0,54)),state["patch"],state["space"]);
        else {
            bridge.saved.clear();
            c.index=index;
            c.sound=sst::sounds[index];
        }
        c.manual=false;
        bridge.post(c,true);
        ++bridge.revision;
    }
};
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Instrument; }
