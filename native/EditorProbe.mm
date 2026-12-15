#include <juce_audio_processors/juce_audio_processors.h>
#include <mach/mach.h>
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
                if (!p->getCurrentValueAsText().contains("Rubber Core")) return 6;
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
