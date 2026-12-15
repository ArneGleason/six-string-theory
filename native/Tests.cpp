#include "Engine.h"
#include <cstdlib>
#include <cstdio>
#include <new>
#include <cstring>

// Count ordinary C++ allocations in the DSP test executable only.
static volatile unsigned allocations=0;
void* operator new(std::size_t n) {
    ++allocations;
    if (auto* p=std::malloc(n?n:1)) return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p,std::size_t) noexcept { std::free(p); }
void operator delete[](void* p,std::size_t) noexcept { std::free(p); }

static void check(bool ok,const char* message) {
    if (!ok) {
        std::fprintf(stderr,"%s\n",message);
        std::exit(1);
    }
}
static int live(const sst::Engine& e) {
    int count=0;
    for (auto& a:e.voices) count+=a.live();
    return count;
}
static void chord(sst::Engine& e) {
    for (int k:{40,47,52,56,59,64}) e.midi(0x90,k,100);
}
static int sound(const char* name) {
    for (int i=0;i<55;++i) if (!std::strcmp(sst::sounds[i].name,name)) return i;
    std::abort();
}
int main() {
    static_assert(std::size(sst::sounds)==55);
    float l[512],r[512];
    sst::Engine e;
    sst::Space room;
    room.prepare(48000);
    auto initial=allocations;
    room.set(2,.4);
    double peak=0;
    for (int i=0;i<64000;++i) {
        double x=i==0?1:0,y=0;
        room.tick(x,y,i==0);
        if (i>100) peak=std::max(peak,std::abs(y));
    }
    check(peak>.001 && !room.tail,"Room stereo response and sleep");
    room.set(0,0);
    check(!room.room,"Dry bypass");
    e.midi(0x90,27,127);
    e.midi(0x90,89,127);
    e.render(l,r,64);
    check(!live(e) && l[63]==0 && r[63]==0,"MIDI bounds");
    chord(e);
    e.render(l,r,128);
    check(live(e)==6,"Six strings");
    sst::Grip expected{0,2,2,1,0,0};
    for (int i=0;i<6;++i) check(e.voices[i].fret==expected[i],"E major shape");
    e.configure({0,true});
    e.render(l,r,128);
    check(e.voices[0].modes==45,"Quality retains ringing modes");
    chord(e);
    e.render(l,r,128);
    check(e.voices[0].modes==23,"Quality takes effect on attack");
    e.midi(0xb0,64,127);
    e.midi(0x90,40,0);
    e.render(l,r,128);
    check(e.voices[0].sustained && e.voices[0].release<0,"Sustain");
    e.midi(0xb0,64,0);
    for (int j=0;j<130;++j) e.render(l,r,128);
    check(live(e)==5,"Pedal up");
    e.midi(0xb0,120,0);
    e.render(l,r,128);
    check(!live(e) && l[0]==0 && r[127]==0,"Panic");
    e.configure({sound("Across the Neck")});
    chord(e);
    for (int n:{512,512,416}) e.render(l,r,n);
    check(!live(e),"30 ms gather");
    e.render(l,r,1);
    check(live(e)==1 && e.voices[0].live(),"Downstroke");
    e.midi(0x80,64,0);
    for (int j=0;j<24;++j) e.render(l,r,512);
    check(live(e)==5,"Queued note cancelled");
    e.silence();
    e.firstKey=true;
    chord(e);
    e.render(l,r,128);
    check(live(e)==1,"First key bypasses gather delay");
    for (int j=0;j<24;++j) e.render(l,r,512);
    check(live(e)==6,"Lead string reserved through the strum");
    e.configure({0,false,false,true});
    e.midi(0x91,28,100);
    e.midi(0xe1,127,127);
    e.render(l,r,128);
    check(e.mapper.open[0]==28 && e.shifts[0]==48 && e.wheels[0]==0,"Low tuning and MPE bend");
    e.midi(0xe2,127,127);
    e.midi(0xb2,121,0);
    check(e.wheels[3]==0 && e.wheels[2]==1,"Member reset scope");
    e.midi(0xb0,121,0);
    check(e.wheels[2]==0,"Reset controllers");

    e={};
    e.controls.level=0;
    chord(e);
    e.render(l,r,128);
    for (int i=0;i<128;++i) check(!l[i] && !r[i],"Muted first block");
    e.silence();
    e.controls.level=75;
    e.render(l,r,512);
    check(e.gain>.4,"Output follows level while idle");
    const sst::Event events[]={{0,-1,57,100000,.9,2,true},{.009999999,-1,57,100000,0,-1,false}};
    const sst::Track test{events,2,.01};
    e.track=&test;
    e.render(l,r,480);
    check(e.voices[2].release>=0,"Last note-off before loop");

    for (double rate:{44100.,48000.,96000.}) for (int i=0;i<55;++i) for (bool eco:{false,true}) {
        e={};
        e.rate=rate;
        e.configure({i,eco});
        chord(e);
        for (int j=0;j<100;++j) {
            int frames=1+(j*71)%512;
            if (j==60) e.midi(0xe0,0,0);
            if (j==75) e.midi(0xb0,1,127);
            e.render(l,r,frames);
            for (int n=0;n<frames;++n)
                check(std::abs(l[n])<.95f && std::abs(r[n])<.95f,"Audio out of bounds");
        }
    }
    e={};
    e.space=&room;
    for (int index=0;index<9;++index) {
        e.startTrack(index,-1,2);
        double total=0;
        for (int block=0;block<100;++block) {
            e.render(l,r,512);
            for (float x:l) total+=x*x;
        }
        check(total>0 && e.frame==51200,"Loop playback");
    }
    for (int i=0;i<16;++i) {
        e.startTrack(9,i,3);
        e.render(l,r,512);
        check(e.part==i && e.trim==sst::cues[i].trim,"Tour seek");
    }
    e.stopTrack();
    check(e.trim==1 && !room.next,"Tour restore");
    for (int i=0;i<11;++i) {
        e.startGuide(i,0);
        double total=0;
        for (int block=0;block<150;++block) {
            e.render(l,r,512);
            for (float x:l) total+=x*x;
        }
        check(total>0 && e.part>=16,"Lesson playback");
    }
    check(initial==allocations,"C++ heap allocation in model");
    std::puts("Model checks passed, zero ordinary C++ allocations");
}
