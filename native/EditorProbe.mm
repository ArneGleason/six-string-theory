#include <juce_audio_processors/juce_audio_processors.h>
#include <mach/mach.h>
#include "BankFile.h"
#include "PitchChecks.h"
#import <WebKit/WebKit.h>
#include <thread>
#include <chrono>
#include <ctime>
#include <iostream>

using namespace juce;
static double footprint() {
    task_vm_info_data_t info{};
    mach_msg_type_number_t count=TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(),TASK_VM_INFO,reinterpret_cast<task_info_t>(&info),&count)!=KERN_SUCCESS)
        throw std::runtime_error("task_info");
    return info.phys_footprint/1048576.;
}
static void measure(const char* label,AudioProcessorParameter* moving=nullptr) {
    auto* loop=MessageManager::getInstance();
    loop->runDispatchLoopUntil(1500);
    std::cout<<"begin "<<label<<std::endl;
    double start=Time::getMillisecondCounterHiRes();
    auto cpu=std::clock();
    int n=0;
    do {
        if (moving) moving->setValueNotifyingHost(float(n++%60)/60);
        loop->runDispatchLoopUntil(moving?33:250);
    } while (Time::getMillisecondCounterHiRes()-start<5000);
    double percent=1e5*(std::clock()-cpu)/CLOCKS_PER_SEC/(Time::getMillisecondCounterHiRes()-start);
    std::cout<<label<<" CPU % "<<percent<<" footprint MiB "<<footprint()<<" changes "<<n<<std::endl;
}
static WKWebView* findBrowser(NSView* view) {
    if ([view isKindOfClass:[WKWebView class]]) return (WKWebView*)view;
    for (NSView* v in view.subviews) if (auto* w=findBrowser(v)) return w;
    return nil;
}
static void pump(int ms) { MessageManager::getInstance()->runDispatchLoopUntil(ms); }
static void evaluate(WKWebView* web,NSString* script) {
    [web evaluateJavaScript:script completionHandler:^(id result,NSError* error){
        NSLog(@"SST %@ %@",result,error);
    }];
    pump(150);
}
static void snapshot(WKWebView* web,NSString* file) {
    auto* config=[WKSnapshotConfiguration new];
    config.snapshotWidth=@(web.bounds.size.width*2);
    [web takeSnapshotWithConfiguration:config completionHandler:^(NSImage* image,NSError* error) {
        if (error) { NSLog(@"%@",error); return; }
        auto* rep=[NSBitmapImageRep imageRepWithData:image.TIFFRepresentation];
        [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:file atomically:YES];
    }];
    pump(600);
}
// No window, focus request, file picker, device or DAW connection.
static bool jsCheck(WKWebView* web,NSString* script) {
    __block bool done=false,pass=false;
    [web evaluateJavaScript:script completionHandler:^(id result,NSError* error){
        pass=!error && [result isKindOfClass:[NSNumber class]] && [result boolValue];
        if (!pass) NSLog(@"Check failed %@ (%@, %@)",script,result,error);
        done=true;
    }];
    for (int i=0;i<200 && !done;++i) pump(10);
    return pass;
}
static bool bankRoundTrip(WKWebView* web) {
    __block String json;
    __block bool done=false;
    [web evaluateJavaScript:@"bankText" completionHandler:^(id result,NSError*){
        if ([result isKindOfClass:[NSString class]]) json=String::fromUTF8([result UTF8String]);
        done=true;
    }];
    for (int i=0;i<200 && !done;++i) pump(10);
    TemporaryFile temp(String(".json"));
    auto file=temp.getFile();
    String restored;
    if (!done || !sst::writeBank(file,json) || !sst::readBank(file,restored) || json!=restored) return false;
    if (!file.replaceWithData("x\0y",3) || sst::readBank(file,json)) return false;
    if (sst::writeBank(file,String::repeatedString("a",sst::maxBankBytes+1))) return false;
    auto script="persist([]);importBankText("+JSON::toString(var(restored),true)
               +");mine.length===2&&mine[0].name===fixture.name&&mine[1].force===81";
    return jsCheck(web,[NSString stringWithUTF8String:script.toRawUTF8()]);
}
// Drive the real mode and range controls, then change Sound from the host.
// Use a small bend so an erroneous reset to 48 stays inside the search band.
static bool pitchSettingsCheck(AudioPluginInstance& plugin,WKWebView* web) {
    MemoryBlock original,saved;
    plugin.getStateInformation(original);
    if (!jsCheck(web,@"$('pitchMode').children[0].click();$('memberRange').value=1;$('memberRange').onchange();mpe&&$('memberRange').options.length===48")) return false;
    pitchcheck::Render r(plugin);
    pump(200);
    r.start(false);
    r.bend(2,16383);
    bool ok=pitchcheck::measure("editor range 1",r.capture(),pitchcheck::e4,100.);
    r.bend(2,8192);
    r.stop();
    if (!jsCheck(web,@"$('memberRange').value=12;$('memberRange').onchange();true")) return false;
    auto verify=[&](const char* label) {
        pump(200);
        r.start(false);
        r.bend(2,8276);
        auto audio=r.capture();
        r.bend(2,8192);
        r.stop();
        return pitchcheck::measure(label,audio,pitchcheck::e4,1200.*84/8191);
    };
    ok &= verify("editor range 12");
    for (auto* p:plugin.getParameters()) if (p->getName(64)=="Sound")
        p->setValueNotifyingHost(p->getValueForText("Originals / Long Grain"));
    ok &= verify("range after host Sound change");
    ok &= jsCheck(web,@"current().name==='Long Grain'&&+$('memberRange').value===12");
    plugin.getStateInformation(saved);
    plugin.setStateInformation(original.getData(),int(original.getSize()));
    pump(200);
    r.tick();
    plugin.setStateInformation(saved.getData(),int(saved.getSize()));
    ok &= verify("range after restore");
    ok &= jsCheck(web,@"mpe&&+$('memberRange').value===12");
    plugin.setStateInformation(original.getData(),int(original.getSize()));
    pump(200);
    r.tick();
    return ok;
}
static int backgroundCheck(AudioPluginInstance& plugin) {
    auto* parent=[[[NSView alloc] initWithFrame:NSMakeRect(0,0,926,972)] autorelease];
    std::unique_ptr<AudioProcessorEditor> editor(plugin.createEditorIfNeeded());
    if (!editor || !parent) return 20;
    editor->addToDesktop(0,parent);
    editor->setVisible(true);
    WKWebView* web=nil;
    bool loaded=false;
    for (int attempt=0;attempt<100 && !loaded;++attempt) {
        pump(50);
        web=findBrowser(parent);
        if (web && !web.window && !web.loading)
            loaded=jsCheck(web,@"typeof initialized!=='undefined'&&initialized");
    }
    if (!loaded || !jsCheck(web,@"current().name==='Porch Light' && $('bankLabel').textContent==='Electric'")) return 21;
    if (!jsCheck(web,@"(()=>{"
        "const main=document.querySelector('main'),r=main.getBoundingClientRect();"
        "if(!$('editorScale')||r.left!==0||Math.abs(r.width-$('instrument').clientWidth)>1)return false;"
        "const boxes=()=>JSON.stringify([...document.querySelectorAll('main,#board,.monitor,.dial,#pitchToggle')].map(el=>el.getBoundingClientRect().toJSON()));"
        "const nodes=['lastNote','status','scopeTag','motionReadout','allocation'].map(id=>$(id));"
        "const saved=nodes.map(el=>el.textContent);"
        "nodes.forEach(el=>el.textContent='');const idle=boxes();"
        "nodes.forEach(el=>el.textContent='F♯4 · 6 strings · 2 unassigned');const active=boxes();"
        "nodes.forEach((el,i)=>el.textContent=saved[i]);return idle===active;})()")) return 70;
    if (!jsCheck(web,@"(()=>{"
        "const view=$('panelScroll'),rail=$('panelRail'),foot=document.querySelector('footer');"
        "const more=document.querySelector('.macroActions button'),tone=$('tone');"
        "const y=foot.getBoundingClientRect().top,value=tone.getAttribute('aria-valuenow');"
        "const wheel=(el,deltaY)=>el.dispatchEvent(new WheelEvent('wheel',{deltaY,bubbles:true,cancelable:true}));"
        "more.click();"
        "const shown=!rail.hidden && view.scrollTop>0 && $('details').getBoundingClientRect().bottom<=y+1;"
        "wheel(foot,-2000);const top=view.scrollTop===0;"
        "wheel(tone,32);const moved=view.scrollTop>0 && tone.getAttribute('aria-valuenow')===value;"
        "const pinned=foot.getBoundingClientRect().top===y && view.scrollWidth===view.clientWidth;"
        "wheel(foot,-2000);more.click();return shown&&top&&moved&&pinned;})()")) return 71;
    if (!jsCheck(web,@"$('player').length===8 && $('playerName').textContent==='As written'")) return 46;
    if (!jsCheck(web,@"$('playerNext').click();$('player').selectedIndex===1")) return 47;
    pump(150);
    for (auto* p:plugin.getParameters()) if (p->getName(64)=="Player") {
        if (std::abs(p->getValue()-1.f/7)>1e-5f) return 48;
        p->setValueNotifyingHost(3.f/7);
        pump(150);
        if (!jsCheck(web,@"$('playerName').textContent==='The Fingerpicker'")) return 49;
        p->setValueNotifyingHost(0);
        pump(150);
    }
    for (auto* p:plugin.getParameters()) {
        if (p->getName(64)=="Player") p->setValueNotifyingHost(6.f/7);
        if (p->getName(64)=="Player Mode") p->setValueNotifyingHost(.5f);
    }
    pump(150);
    if (!jsCheck(web,@"$('modeName').textContent==='Fusion' && $('playerMode').length===3")) return 55;
    if (!jsCheck(web,@"$('playerMode').selectedIndex=2;$('playerMode').onchange();$('modeName').textContent==='Metal'")) return 56;
    pump(150);
    for (auto* p:plugin.getParameters()) {
        if (p->getName(64)=="Player Mode" && p->getValue()!=1) return 57;
        if (p->getName(64)=="Player" || p->getName(64)=="Player Mode") p->setValueNotifyingHost(0);
    }
    pump(150);
    if (!jsCheck(web,@"$('fretGrind').children[2].getAttribute('aria-pressed')==='true' && $('groove').closest('#playerOptions')!==null && $('libraryScope').closest('#library')!==null")) return 78;
    if (!jsCheck(web,@"$('palmMute').max==='100' && $('contactSounds').children[1].getAttribute('aria-pressed')==='true'")) return 50;
    if (!jsCheck(web,@"$('palmMute').value=35;$('palmMute').oninput();$('contactSounds').children[1].click();$('fretGrind').children[1].click();true")) return 51;
    pump(150);
    for (auto* p:plugin.getParameters()) {
        if (p->getName(64)=="Palm Mute") {
            if (std::abs(p->getValue()-.35f)>1e-5f) return 52;
            p->setValueNotifyingHost(0);
        } else if (p->getName(64)=="Fret Grind") {
            if (p->getValue()!=.5f) return 77;
            p->setValueNotifyingHost(0);
        } else if (p->getName(64)=="Contact Sounds") {
            if (std::abs(p->getValue()-.5f)>1e-5f) return 53;
            p->setValueNotifyingHost(1);
        }
    }
    pump(150);
    if (!jsCheck(web,@"$('palmMuteValue').textContent==='0%' && $('fretGrind').children[0].getAttribute('aria-pressed')==='true' && $('contactSounds').children[2].getAttribute('aria-pressed')==='true'")) return 54;
    if (!jsCheck(web,@"$('toneValue').textContent==='5.7' && $('tone').offsetWidth>=36")) return 58;
    if (!jsCheck(web,@"$('tone').dispatchEvent(new KeyboardEvent('keydown',{key:'End'}));true")) return 59;
    pump(150);
    for (auto* p:plugin.getParameters()) if (p->getName(64)=="Tone") {
        if (p->getValue()!=1) return 60;
        p->setValueNotifyingHost(.5f);
    }
    pump(150);
    if (!jsCheck(web,@"$('toneValue').textContent==='5.0'")) return 61;
    if (!jsCheck(web,@"$('pickup').length===7 && $('phrase').length===24 && $('phrase').querySelectorAll('optgroup').length===5 && $('libLoop').length===24 && sounds.factory.length===64")) return 62;
    if (!jsCheck(web,@"loadSound('Iron Heel');$('pickup').selectedIndex===4 && $('toneValue').textContent==='6.5' && $('ampValue').textContent==='7.2' && +$('palmMute').value===14 && readSpace().room==='Booth' && readSpace().amount===9")) return 63;
    pump(150);
    for (auto* p:plugin.getParameters()) {
        if (p->getName(64)=="Tone" && std::abs(p->getValue()-.65f)>1e-5f) return 64;
        if (p->getName(64)=="Pickup" && std::abs(p->getValue()-4.f/6)>1e-5f) return 65;
    }
    if (!jsCheck(web,@"loadSound('Wire Bloom');$('pickup').selectedIndex===0 && $('toneValue').textContent==='5.0'")) return 66;
    pump(150);
    if (!pitchSettingsCheck(plugin,web)) return 43;
    // Exercise the page's actual import/merge/save logic. Intercept the
    // export at the chooser boundary to keep automated tests noninteractive.
    if (!jsCheck(web,@"$('banks').click();window.fixture={...current(),name:'Probe Ω',force:67};importBankText(sounds.encode([fixture]));importBankText(sounds.encode([fixture]));mine.length===1")) return 22;
    if (!jsCheck(web,@"importBankText(sounds.encode([{...fixture,force:81}]));mine.length===2&&mine[1].name==='Probe Ω (2)'")) return 23;
    if (!jsCheck(web,@"importBankText('{');mine.length===2&&$('libInfo').textContent==='Invalid bank file.'")) return 24;
    if (!jsCheck(web,@"backend.bank=text=>window.bankText=text;$('exportSounds').click();sounds.decode(bankText)[1].force===81")) return 25;
    if (!jsCheck(web,@"(()=>{try{vstStorage.setItem('six-string-theory.user-bank.v1','Ω'.repeat(2100000))}catch(e){return e.message.includes('4 MiB')&&sounds.read(vstStorage).length===2}return false})()")) return 45;
    if (!bankRoundTrip(web)) return 37;
    if (!jsCheck(web,@"$('closeLibrary').click();loadSound('Probe Ω');current().force===67")) return 26;
    AudioBuffer<float> audio(2,128);
    MidiBuffer midi;
    auto render=[&](int blocks){
        float peak=0;
        for (int b=0;b<blocks;++b) {
            audio.clear();
            plugin.processBlock(audio,midi);
            peak=std::max(peak,audio.getMagnitude(0,128));
        }
        return peak;
    };
    pump(200);
    render(1);
    MemoryBlock state;
    plugin.getStateInformation(state);
    if (!jsCheck(web,@"persist([]);loadSound('Wire Bloom');mine.length===0")) return 27;
    pump(150);
    render(1);
    plugin.setStateInformation(state.getData(),int(state.getSize()));
    pump(450);
    render(1);
    if (!jsCheck(web,@"mine.length===2&&current().name==='Probe Ω'&&current().force===67")) return 28;
    if (!jsCheck(web,@"startTour(0);playing&&tourIndex===0&&$('groove').selectedIndex===1&&$('tourClick').getAttribute('aria-pressed')==='true' ")) return 29;
    pump(150);
    if (render(150)<.001f) return 30;
    pump(150);
    if (!jsCheck(web,@"change('force',0);$('memberRange').value=7;$('memberRange').onchange();$('space').value='Studio';$('spaceAmount').value=35;updateSpace();current().force===0")) return 31;
    pump(150);
    if (!jsCheck(web,@"trigger('tour-test',57,3);true")) return 38;
    pump(150);
    render(2);
    pump(150);
    render(2);
    pump(150);
    if (!jsCheck(web,@"view.strings[3]?.pitch===57&&view.strings[3].force===0")) return 39;
    MemoryBlock duringTour;
    plugin.getStateInformation(duringTour);
    // Ending a temporary edit must not change the saved player slot.
    if (!jsCheck(web,@"stop();current().force===67&&readSpace().room==='Studio'&&readSpace().amount===14")) return 32;
    pump(150);
    render(1);
    plugin.setStateInformation(duringTour.getData(),int(duringTour.getSize()));
    pump(350);
    render(1);
    if (!jsCheck(web,@"!tourPatch&&+$('memberRange').value===7&&current().force===67&&readSpace().room==='Studio'&&readSpace().amount===14&&mine.length===2")) return 44;
    if (!jsCheck(web,@"trigger('pin',57,3);true")) return 33;
    pump(150);
    if (render(5)<.001f) return 34;
    pump(150);
    render(1);
    pump(150);
    if (!jsCheck(web,@"view.strings[3]?.pitch===57&&Math.abs(view.strings[3].force-.9*67/80)<.001")) return 35;
    editor.reset();
    if (render(180)>.95f || render(1)!=0) return 36;
    // Closing an editor must release its own notes without killing host MIDI.
    midi.addEvent(MidiMessage::noteOn(1,40,uint8(100)),0);
    render(1);
    midi.clear();
    editor.reset(plugin.createEditorIfNeeded());
    if (!editor) return 40;
    editor->addToDesktop(0,parent);
    editor->setVisible(true);
    pump(300);
    editor.reset();
    render(200);
    if (render(1)<.001f) return 41;
    midi.addEvent(MidiMessage::noteOff(1,40),0);
    render(1);
    midi.clear();
    render(180);
    if (render(1)!=0) return 42;
    std::cout<<"Windowless VST3 editor checks passed"<<std::endl;
    return 0;
}
int main(int argc,char** argv) {
    if (argc<2) return 1;
    ScopedJuceInitialiser_GUI init;
    VST3PluginFormat format;
    OwnedArray<PluginDescription> types;
    format.findAllTypesForFile(types,File::getCurrentWorkingDirectory().getChildFile(argv[1]).getFullPathName());
    if (types.size()!=1) return 2;
    auto plugin=format.createInstanceFromDescription(*types[0],48000,128);
    if (!plugin) return 3;
    plugin->prepareToPlay(48000,128);
    if (argc==3 && String(argv[2])=="--background") {
        int result=backgroundCheck(*plugin);
        plugin->releaseResources();
        return result;
    }
    if (argc==2) measure("Closed");
    {
        std::unique_ptr<AudioProcessorEditor> editor(plugin->createEditorIfNeeded());
        if (!editor) return 4;
        editor->centreWithSize(editor->getWidth(),editor->getHeight());
        editor->addToDesktop(ComponentPeer::windowHasTitleBar);
        editor->setVisible(true);
        editor->toFront(true);
        pump(1800);
        auto* web=findBrowser((NSView*)editor->getWindowHandle());
        if (!web) return 5;
        evaluate(web,@"[document.title,initialized,current().name,document.querySelectorAll('.dial canvas').length,innerWidth,innerHeight,devicePixelRatio]");
        if (argc==3) {
            AudioBuffer<float> audio(2,128);
            MidiBuffer midi;
            for (int k:{40,47,52,56,59,64}) midi.addEvent(MidiMessage::noteOn(1,k,uint8(109)),0);
            for (int b=0;b<120;++b) {
                audio.clear();
                plugin->processBlock(audio,midi);
                midi.clear();
                if (b%6==0) pump(16);
                if (b==30) evaluate(web,@"window.initialLights=[...document.querySelectorAll('.dial canvas')].map(c=>c.toDataURL());initialLights.length");
            }
            evaluate(web,@"[view.strings.filter(Boolean).length,$('allocation').textContent,$('mapping').textContent,view.strings[0]?.feed,document.visibilityState,...[...document.querySelectorAll('.dial canvas')].map((c,i)=>c.toDataURL()!==initialLights[i])]");
            snapshot(web,@"build/live.png");
            evaluate(web,@"$('next').click();change('force',63);$('copy').click();[current().name,current().force]");
            pump(150);
            plugin->processBlock(audio,midi);
            for (auto* p:plugin->getParameters()) if (p->getName(64)=="Sound") {
                std::cout<<"After edit "<<p->getCurrentValueAsText()<<std::endl;
                if (!p->getCurrentValueAsText().contains("Cut Wire")) return 6;
            }
            for (auto* p:plugin->getParameters()) if (p->getName(64)=="Output (%)") {
                p->setValueNotifyingHost(.7531f);
                pump(120);
                evaluate(web,@"change('force',62);change('force',63);current().force");
                if (std::abs(p->getValue()-.7531f)>1e-5f) return 9;
            }
            MemoryBlock state;
            plugin->getStateInformation(state);
            evaluate(web,@"change('force',0);trigger('test',57,3);current().force");
            audio.clear();
            plugin->processBlock(audio,midi);
            std::cout<<"Zero force "<<audio.getMagnitude(0,128)<<std::endl;
            if (audio.getMagnitude(0,128)>.0001) return 10;
            plugin->setStateInformation(state.getData(),int(state.getSize()));
            pump(300);
            evaluate(web,@"trigger('test2',57,3);[current().name,current().force,slots[1].force]");
            audio.clear();
            plugin->processBlock(audio,midi);
            std::cout<<"Recalled force "<<audio.getMagnitude(0,128)<<std::endl;
            if (audio.getMagnitude(0,128)<.001) return 7;
            pump(120);
            evaluate(web,@"[view.strings[3]?.pitch,view.strings[3]?.fret,view.strings[3]?.force]");
            evaluate(web,@"$('play').click();playing");
            for (int b=0;b<80;++b) plugin->processBlock(audio,midi);
            pump(150);
            evaluate(web,@"[view.running,view.elapsed,view.strings.filter(Boolean).length]");
            evaluate(web,@"$('help').click();$('theory').open");
            pump(1800);
            float peak=0;
            for (int b=0;b<500;++b) {
                audio.clear();
                plugin->processBlock(audio,midi);
                peak=std::max(peak,audio.getMagnitude(0,128));
            }
            evaluate(web,@"[$('lessonText').textContent,$('lessonClock').textContent,$('lessonSound').textContent]");
            std::cout<<"Guide peak "<<peak<<std::endl;
            if (peak<.001) return 8;
            evaluate(web,@"$('theory').close();startTour(0);$('volume').value=41;$('volume').oninput();true");
            plugin->processBlock(audio,midi);
            for (auto* p:plugin->getParameters()) if (p->getName(64)=="Output (%)")
                if (std::abs(p->getValue()-.41f)>1e-5f) return 11;
            plugin->releaseResources();
            return 0;
        }
        measure("Open idle");
        for (auto* p:plugin->getParameters()) if (p->getName(64)=="Output (%)") {
            measure("Open moving",p);
            p->setValueNotifyingHost(.75f);
        }
        // Count delivered waveform frames and actual dial paints separately.
        evaluate(web,@"window.stats={};window.drawFrame=animate;animate=t=>{stats.frames++;let last=lastLightDraw;drawFrame(t);if(lastLightDraw!==last)stats.dials++};true");
        for (int eco:{0,1}) {
            evaluate(web,@"stats={frames:0,dials:0};true");
            for (auto* p:plugin->getParameters()) if (p->getName(64)=="Quality") p->setValueNotifyingHost(float(eco));
            plugin->releaseResources();
            plugin->prepareToPlay(48000,128);
            std::thread render([&]{
                using Clock=std::chrono::steady_clock;
                auto start=Clock::now();
                AudioBuffer<float> audio(2,128);
                MidiBuffer midi;
                midi.ensureSize(1024);
                std::vector<double> times;
                times.reserve(2625);
                for (int i=0;i<2625;++i) {
                    std::this_thread::sleep_until(start+std::chrono::nanoseconds(i*8000000LL/3));
                    audio.clear(); midi.clear();
                    if (i%188==0) for (int k:{40,47,52,56,59,64}) {
                        midi.addEvent(MidiMessage::noteOff(1,k),0);
                        midi.addEvent(MidiMessage::noteOn(1,k,uint8(100)),1);
                    }
                    auto begin=Clock::now();
                    plugin->processBlock(audio,midi);
                    times.push_back(std::chrono::duration<double,std::micro>(Clock::now()-begin).count());
                }
                std::sort(times.begin(),times.end());
                std::cout<<"callback us mean "<<std::accumulate(times.begin(),times.end(),0.)/times.size()
                         <<" p99 "<<times[times.size()*99/100]<<" max "<<times.back()<<std::endl;
            });
            measure(eco?"Playing Economy":"Playing Full");
            render.join();
            evaluate(web,@"[document.visibilityState,stats.frames,stats.dials]");
        }
    }
    measure("Closed again");
    plugin->releaseResources();
}
