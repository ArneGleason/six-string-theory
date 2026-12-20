#include "Engine.h"
#include <fstream>
#include <string_view>

// Drive the production engine directly so room changes can be compared
// sample-for-sample without a GUI timer or audio device.
int main(int argc,char** argv) {
    if (argc!=2) return 1;
    std::ofstream out(argv[1],std::ios::binary);
    for (int scenario=0;scenario<9;++scenario) for (bool eco:{false,true}) {
        sst::Space room;
        sst::Engine e;
        e.rate=scenario==8?44100:48000;
        room.prepare(e.rate);
        e.space=&room;
        std::string_view name=scenario==1?"Six Bridges":scenario==2?"Everything Moves":"Wire Bloom";
        int index=0;
        while (index<sst::soundCount && sst::sounds[index].name!=name) ++index;
        if (index==sst::soundCount) return 2;
        e.configure({index,eco});
        if (scenario>=4) room.set(scenario==8?2:scenario-3,.65);
        for (int b=0;b<3000;++b) {
            if (scenario==8 && b==170) room.set(4,.48);
            if (scenario==8 && b==462) room.set(1,.29);
            if (scenario==8 && b==595) room.set(0,0);
            if (scenario==3 && (b==240 || b==480 || b==720))
                for (int k:{40,47,52,56,59,64}) e.midi(0x80,k,0);
            if (scenario==3 && b==480) e.controls.economy=!eco;
            if (b==0 || (scenario==3 && (b==240 || b==480 || b==720)))
                for (int k:{40,47,52,56,59,64}) e.midi(0x90,k,100);
            if (b==(scenario>=4?750:2250))
                for (int k:{40,47,52,56,59,64}) e.midi(0x80,k,0);
            float l[128],r[128];
            e.render(l,r,128);
            for (auto channel:{l,r}) out.write(reinterpret_cast<const char*>(channel),sizeof(l));
        }
    }
    return out.good()?0:2;
}
