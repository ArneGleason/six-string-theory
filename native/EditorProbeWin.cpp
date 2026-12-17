#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
using namespace juce;

// Interactive smoke host. Process MIDI silently while the editor is on screen.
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
    {
        std::unique_ptr<AudioProcessorEditor> editor(plugin->createEditorIfNeeded());
        if (!editor) return 4;
        editor->setName("Six String Theory editor probe");
        editor->centreWithSize(editor->getWidth(),editor->getHeight());
        editor->addToDesktop(ComponentPeer::windowHasTitleBar);
        editor->setVisible(true);
        std::cout<<"Editor "<<editor->getWidth()<<" x "<<editor->getHeight()<<std::endl;
        AudioBuffer<float> audio(2,128);
        MidiBuffer midi;
        int seconds=argc>2?String(argv[2]).getIntValue():20;
        auto* sound=plugin->getParameters()[0];
        auto index=-1.f;
        float peak=0;
        for (int b=0;b<375*seconds;++b) {
            if (b%750==375) midi.addEvent(MidiMessage::noteOn(1,52,uint8(109)),0);
            if (b%750==650) midi.addEvent(MidiMessage::noteOff(1,52),0);
            if (index!=sound->getValue()) {
                index=sound->getValue();
                std::cout<<"Host sound "<<sound->getCurrentValueAsText()<<std::endl;
            }
            audio.clear();
            plugin->processBlock(audio,midi);
            midi.clear();
            peak=std::max(peak,audio.getMagnitude(0,128));
            if (b%6==0 && !MessageManager::getInstance()->runDispatchLoopUntil(16)) break;
        }
        std::cout<<"Audio peak "<<peak<<std::endl;
        if (!(peak>0)) return 5;
    }
    plugin->releaseResources();
    return 0;
}
