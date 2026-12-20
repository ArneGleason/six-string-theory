#pragma once
#include "Bridge.h"
#include "BankFile.h"
#include "Page.h"
#include <juce_gui_extra/juce_gui_extra.h>

namespace sst {
using namespace juce;

// This entire conversion runs on the message thread with exclusive ownership
// of the published frame. No JavaScript, strings or arrays enter processBlock.
inline var displayFrame(const Engine& e) {
    auto* obj=new DynamicObject;
    var frame(obj);
    obj->setProperty("rate",e.rate);
    obj->setProperty("running",e.track!=nullptr);
    obj->setProperty("inputHit",e.activity.input);
    obj->setProperty("auditionHit",e.activity.audition);
    obj->setProperty("playerHit",e.activity.stroke);
    obj->setProperty("elapsed",e.frame/e.rate);
    obj->setProperty("progress",e.track?e.frame/e.rate/e.track->duration:0);
    obj->setProperty("part",e.part);
    obj->setProperty("run",e.run);
    obj->setProperty("position",e.mapper.position);
    obj->setProperty("dropped",e.dropped);
    obj->setProperty("cue",e.cue);
    obj->setProperty("count",e.lastCount);
    obj->setProperty("span",e.lastSpan);
    obj->setProperty("low",e.plate.low);
    obj->setProperty("pan",e.smoothed.pan);
    obj->setProperty("width",e.smoothed.width);
    obj->setProperty("spread",e.smoothed.spread);
    obj->setProperty("wheel",e.wheels[0]);
    obj->setProperty("vibrato",e.wheel);
    Array<var> notes,open,levels;
    auto* modulation=new DynamicObject;
    obj->setProperty("modulation",var(modulation));
    auto target=e.patch(0);
    for (auto& mod:e.selected().mods) {
        if (!mod.key) break;
        if (!mod.pattern) for (auto& f:fields) if (f.key==mod.key)
            modulation->setProperty(f.name,mod.key==&Patch::point?e.smoothed.point:target.*mod.key);
    }
    for (int i=0;i<6;++i) {
        open.add(e.mapper.open[i]);
        auto& b=e.plate.banks[e.plate.count==1?0:i];
        levels.add(std::hypot(dot<24>(b.q,e.plate.shape[i]),dot<24>(b.v,e.plate.shape[i])));
        auto& a=e.voices[i];
        if (!a.live()) { notes.add(var()); continue; }
        auto* n=new DynamicObject;
        notes.add(var(n));
        n->setProperty("pitch",a.note.key);
        n->setProperty("fret",a.fret);
        n->setProperty("serial",a.serial);
        n->setProperty("age",a.age/e.rate);
        n->setProperty("held",a.release<0);
        n->setProperty("point",a.point);
        n->setProperty("force",a.force);
        n->setProperty("focus",a.focus);
        n->setProperty("feed",a.feed);
        n->setProperty("contact",a.contact);
        n->setProperty("damperPoint",a.damperPoint);
        n->setProperty("shift",a.shiftNow);
        n->setProperty("stopped",a.stopped);
        Array<var> main,side,beats;
        for (int j=0;j<a.primary;++j) {
            int k=a.primary+j-3;
            double x=a.q[j],y=a.v[j];
            if (j>=3 && k<a.modes) {
                x+=(a.q[k]-x)*a.share;
                y+=(a.v[k]-y)*a.share;
                side.add(a.share*std::hypot(a.q[k],a.v[k]));
                beats.add(std::atan2(a.s[k]*a.c[j]-a.c[k]*a.s[j],
                                     a.c[k]*a.c[j]+a.s[k]*a.s[j])*e.rate/(2*pi));
            }
            main.add(std::hypot(x,y));
        }
        n->setProperty("levels",main);
        n->setProperty("sides",side);
        n->setProperty("beatHz",beats);
    }
    obj->setProperty("strings",notes);
    obj->setProperty("open",open);
    obj->setProperty("mounts",levels);
    return frame;
}

class Editor final : public AudioProcessorEditor, private Timer {
    Bridge& bridge;
    using Browser=WebBrowserComponent;
    struct LocalBrowser : Browser {
        using Browser::Browser;
        bool pageAboutToLoad(const String& url) override {
            return url==getResourceProviderRoot() || url=="about:blank";
        }
    };
    std::unique_ptr<LocalBrowser> browser;
    bool loaded=false, idle=false, palmDragging=false, toneDragging=false, ampDragging=false;
    int revision=0, cue=-1;
    double bend=0, vibrato=0;
    String last;
    AudioProcessorParameter* param(int i) { return processor.getParameters()[i]; }
    void change(int i,float value) {
        auto* p=param(i);
        if (std::abs(value-p->getValue())<1e-6f) return;
        p->beginChangeGesture();
        p->setValueNotifyingHost(value);
        p->endChangeGesture();
    }
    bool fxDragging[std::size(fxFields)]{};
    var status() {
        Array<var> values{roundToInt(param(0)->getValue()*(soundCount-1)),param(1)->getValue()>.5f,
                          param(2)->getValue()*100,param(10)->getValue()>.5f,
                          roundToInt(param(11)->getValue()*(std::size(playerNames)-1)),
                          param(12)->getValue()*100,roundToInt(param(13)->getValue()*2),roundToInt(param(14)->getValue()*2),
                          param(15)->getValue()*10,roundToInt(param(16)->getValue()*(std::size(pickups)-1)),param(17)->getValue()*10,
                          roundToInt(param(18)->getValue()*4),param(19)->getValue()*100};
        for (size_t i=0;i<std::size(fxFields);++i) {
            const auto& f=fxFields[i];
            values.add(param(fxStart+int(i))->getValue()*f.high);
        }
        values.add(roundToInt(param(scopeIndex)->getValue()*2));
        values.add(roundToInt(param(grindIndex)->getValue()*2));
        values.add(roundToInt(param(grooveIndex)->getValue()*2));
        return values;
    }
    void endGestures() {
        for (size_t i=0;i<std::size(fxFields);++i) {
            if (fxDragging[i]) param(fxStart+int(i))->endChangeGesture();
            fxDragging[i]=false;
        }
        if (ampDragging) param(17)->endChangeGesture();
        ampDragging=false;
        if (toneDragging) param(15)->endChangeGesture();
        toneDragging=false;
        if (palmDragging) param(12)->endChangeGesture();
        palmDragging=false;
    }
    std::unique_ptr<FileChooser> chooser;
    void chooseBank(bool exporting,String json) {
        if (chooser) return;
        auto name=exporting?File::getSpecialLocation(File::userDocumentsDirectory)
                              .getChildFile("Six-String-Theory-My-sounds.json"):File();
        chooser=std::make_unique<FileChooser>(exporting?"Export My sounds":"Import sounds",
                                               name,"*.json",true,false,this);
        using F=FileBrowserComponent;
        int mode=exporting?F::saveMode|F::warnAboutOverwriting:F::openMode;
        chooser->launchAsync(mode|F::canSelectFiles,
            [safe=SafePointer<Editor>(this),version=revision,exporting,json](const FileChooser& fc) {
                if (!safe) return;
                auto file=fc.getResult();
                safe->chooser.reset();
                if (file==File() || safe->bridge.revision.load()!=version) return;
                String text;
                auto result=exporting?writeBank(file,json):readBank(file,text);
                safe->browser->emitEventIfBrowserIsVisible("bank",
                    Array<var>{version,exporting,result.getErrorMessage(),text});
            });
    }
    void receive(const var& data) {
        auto type=data["type"].toString();
        if (type=="ready") {
            loaded=true;
            receiveReady();
            return;
        }
        if (int(data["revision"])!=bridge.revision.load()) return;
        if (type=="editorSize") {
            // Resize only on an explicit choice. Incoming notes, preset
            // changes and browser layout events never resize the DAW view.
            int maxW=1500,maxH=1300;
            if (auto* screen=Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) {
                maxW=std::clamp(screen->userArea.getWidth()-40,680,maxW);
                maxH=std::clamp(screen->userArea.getHeight()-110,520,maxH);
            }
            double height=bounded(data["height"],600,2000);
            double scale=bounded(data["percent"],0,130)/100.;
            if (!scale) scale=std::min(maxW/926.,maxH/height);
            int w=std::clamp(roundToInt(926*scale),680,maxW);
            setSize(w,std::clamp(int(std::ceil(height*w/926.)),520,maxH));
            return;
        }
        if (type.startsWith("palm") || type.startsWith("tone") || type.startsWith("amp") || type.startsWith("fx")) {
            int index=type.startsWith("amp")?17:type.startsWith("tone")?15:12;
            double high=index==12?100:10;
            if (type.startsWith("fx")) {
                int i=data["index"];
                if (i<0 || i>=int(std::size(fxFields))) return;
                index=fxStart+i;
                high=fxFields[i].high;
            }
            bool& dragging=index>=fxStart?fxDragging[index-fxStart]:index==17?ampDragging:index==15?toneDragging:palmDragging;
            if (type.endsWith("Begin")) {
                if (!dragging) param(index)->beginChangeGesture();
                dragging=true;
            } else if (type.endsWith("End")) {
                if (dragging) param(index)->endChangeGesture();
                dragging=false;
                last.clear();
            } else if (type.endsWith("Value")) {
                float value=float(bounded(data["value"],0,high)/high);
                if (dragging) param(index)->setValueNotifyingHost(value);
                else change(index,value);
            }
            return;
        }
        if (type=="space") {
            change(18,float(bounded(data["room"],0,4))*.25f);
            change(19,float(bounded(data["amount"],0,100))*.01f);
            return;
        }
        if (type=="pickup") {
            constexpr int lastPickup=int(std::size(pickups))-1;
            change(16,float(bounded(data["index"],0,lastPickup))/lastPickup);
            return;
        }
        if (type=="contactSounds") {
            change(13,float(bounded(data["index"],0,2))*.5f);
            return;
        }
        if (type=="groove") {
            change(grooveIndex,float(bounded(data["index"],0,2))*.5f);
            return;
        }
        if (type=="fretGrind") {
            change(grindIndex,float(bounded(data["index"],0,2))*.5f);
            return;
        }
        if (type=="presetScope") {
            change(scopeIndex,float(bounded(data["index"],0,2))*.5f);
            return;
        }
        if (type=="playerMode") {
            change(14,float(bounded(data["index"],0,2))*.5f);
            return;
        }
        if (type=="player") {
            constexpr int lastPlayer=int(std::size(playerNames))-1;
            change(11,float(bounded(data["index"],0,lastPlayer))/lastPlayer);
            return;
        }
        if (type=="importBank" || type=="exportBank") {
            chooseBank(type=="exportBank",data["json"].toString());
            return;
        }
        // An intervening project restore must not stamp an old page event
        // with the new generation. Only producers acquire this lock.
        auto postCurrent=[&](const auto& event) {
            juce::ScopedLock lock(bridge.writers);
            if (int(data["revision"])==bridge.revision.load()) bridge.post(event);
        };
        if (type=="scene") {
            auto c=editCommand(0,data["patch"],data["space"]);
            c.run=int(data["run"]);
            c.section=int(bounded(data["part"],0,15));
            postCurrent(c);
            return;
        }
        if (type=="guide") {
            Command guide;
            guide.kind=Command::guide;
            guide.index=int(bounded(data["chapter"],0,std::size(tracks)-tourIndex-2));
            guide.value=bounded(data["time"],0,60);
            postCurrent(guide);
            return;
        }
        if (type=="start" || type=="tourSettings") {
            Command start;
            start.kind=type=="start"?Command::start:Command::tourSettings;
            start.click=bool(data.getProperty("click",true));
            start.groove=bounded(data.getProperty("groove",1),0,2)*.5;
            start.section=int(bounded(data.getProperty("part",-1),-1,15));
            start.index=start.section>=0?tourIndex:int(bounded(data["index"],0,tourIndex-1));
            start.run=int(data["run"]);
            postCurrent(start);
            idle=false;
            return;
        }
        if (type=="state" || type=="controls") {
            auto state=data["state"];
            int index=int(bounded(state["index"],0,soundCount-1));
            if (bool(data["changed"][1])) change(1,bool(state["economy"])?1:0);
            if (bool(data["changed"][2])) change(2,float(bounded(state["volume"],0,100)*.01));
            if (bool(data["changed"][3])) change(10,bool(state["mpe"])?1:0);
            if (type=="controls") return;
            {
                juce::ScopedLock lock(bridge.writers);
                if (int(data["revision"])!=bridge.revision.load()) return;
                bridge.saved=JSON::toString(state,true);
                auto edit=editCommand(index,state["patch"],state["space"]);
                bridge.post(edit);
                if (bool(data["recall"])) {
                    const auto values=voiceValues(edit.sound);
                    int scope=bool(data["presetLoad"])?roundToInt(param(scopeIndex)->getValue()*2):0;
                    for (size_t i=0;i<values.size();++i)
                        if (recallParameter(scope,voiceIndices[i])) change(voiceIndices[i],values[i]);
                }
                if (bool(data["changed"][0])) change(0,float(index)/(soundCount-1));
            }
            processor.updateHostDisplay(AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
            return;
        }
        Command c;
        if (type=="on" || type=="off") {
            c.kind=type=="on"?Command::on:Command::off;
            c.note={int(bounded(data["key"],28,88)),17+int(bounded(data["id"],0,65535)),
                    bounded(data["velocity"],0,1.5),int(bounded(data.getProperty("pin",-1),-1,5))};
        } else if (type=="cue") {
            c.kind=Command::cue;
            c.index=data["direction"]=="Up"?2:data["direction"]=="Down"?1:0;
        } else if (type=="bend" || type=="vibrato") {
            c.kind=type=="bend"?Command::bend:Command::vibrato;
            c.value=bounded(data["value"],-1,1);
        } else if (type=="resetWheels") c.kind=Command::reset;
        else if (type!="stop") return;
        postCurrent(c);
    }
    void timerCallback() override {
        if (!loaded || !isShowing()) return;
        if (revision!=bridge.revision.load()) {
            revision=bridge.revision.load();
            receiveReady();
        }
        auto values=status();
        auto text=JSON::toString(values,true);
        if (last!=text) {
            last=text;
            browser->emitEventIfBrowserIsVisible("host",values);
        }
        int hz=bool(values[1])?15:30;
        if (getTimerInterval()!=1000/hz) startTimerHz(hz);
        auto slot=bridge.slot.load(std::memory_order_acquire);
        if (slot==Bridge::requested) return;
        if (slot==Bridge::ready) {
            auto& e=bridge.frame;
            bool live=e.track!=nullptr;
            for (auto& a:e.voices) live|=a.live();
            for (auto& b:e.plate.banks) live|=b.live;
            bool moved=cue!=e.cue || bend!=e.wheels[0] || vibrato!=e.wheel;
            cue=e.cue;
            bend=e.wheels[0];
            vibrato=e.wheel;
            if (e.part<16 && (live || !idle || moved || e.activity.input || e.activity.audition || e.activity.stroke))
                browser->emitEventIfBrowserIsVisible("frame",displayFrame(e));
            idle=!live;
        }
        bridge.slot.store(Bridge::requested,std::memory_order_release);
    }
    void receiveReady() {
        endGestures();
        String saved;
        {
            juce::ScopedLock lock(bridge.writers);
            saved=bridge.saved;
            revision=bridge.revision.load();
        }
        auto values=status();
        Array<var> modes;
        for (const auto& row:styles) {
            StringArray labels;
            for (const auto& style:row) if (style.name) labels.add(style.name);
            modes.add(var(labels));
        }
        StringArray pickupLabels;
        for (auto& pickup:pickups) pickupLabels.add(pickup.name);
        browser->emitEventIfBrowserIsVisible("init",Array<var>{values,saved,revision,
            var(StringArray(playerNames,int(std::size(playerNames)))),var(modes),var(pickupLabels)});
        last=JSON::toString(values,true);
    }
public:
    static Browser::Options options() {
        Browser::Options o;
       #if JUCE_WINDOWS
        // Hosts are commonly installed in a read-only directory.
        auto folder=File::getSpecialLocation(File::userApplicationDataDirectory)
            .getChildFile("Six String Theory").getChildFile("WebView2");
        return o.withBackend(Browser::Options::Backend::webview2)
                .withWinWebView2Options(Browser::Options::WinWebView2{}
                    .withUserDataFolder(folder).withStatusBarDisabled()
                    .withBackgroundColour(Colour(0xff191d20)));
       #else
        return o;
       #endif
    }
    static bool supported() { return Browser::areOptionsSupported(options()); }
    Editor(AudioProcessor& p,Bridge& b):AudioProcessorEditor(p),bridge(b) {
        revision=bridge.revision.load();
        browser=std::make_unique<LocalBrowser>(options()
            .withNativeIntegrationEnabled()
            .withResourceProvider([](const String& path)->std::optional<Browser::Resource>{
                if (path!="/") return {};
                auto* begin=reinterpret_cast<const std::byte*>(page);
                return Browser::Resource{{begin,begin+sizeof(page)-1},"text/html"};
            }).withEventListener("sst",[this](const var& v){receive(v);}));
        addAndMakeVisible(*browser);
        setResizable(true,true);
        setResizeLimits(680,520,1500,1300);
        int height=972;
        if (auto* display=Desktop::getInstance().getDisplays().getPrimaryDisplay())
            height=std::min(height,std::max(520,display->userArea.getHeight()-110));
        // Open at a useful scale on laptop displays, leaving room for
        // the host title bar. Extra detail rows can still scroll.
        setSize(std::max(695,roundToInt(926.*height/972.)),height);
        browser->goToURL(Browser::getResourceProviderRoot());
        startTimerHz(30);
    }
    ~Editor() override {
        stopTimer();
        endGestures();
        Command c;
        c.kind=Command::close;
        bridge.post(c);
    }
    void resized() override { if (browser) browser->setBounds(getLocalBounds()); }
};
}
