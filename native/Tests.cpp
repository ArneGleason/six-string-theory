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
static void fretLift() {
    for (double rate:{44100.,48000.,96000.}) for (bool eco:{false,true}) {
        sst::Engine e;
        e.rate=rate;
        e.controls.sound=sound("Steel String");
        e.controls.economy=eco;
        float l[128],r[128];
        e.on({43,1,.9,0});
        e.render(l,r,128);
        e.off(43,1);
        // Same fretted note, at three mix levels. The contact window lasts
        // 15 ms even if automation changes again during the release.
        auto dry=e.voices[0],half=dry,quarter=dry;
        const auto& patch=e.selected().patch;
        double peak=0;
        int length=int(std::round(.015*rate));
        for (int n=0;n<length;++n) {
            if (n%128==0) {
                dry.prepare(0,patch,rate,128,0,false);
                half.prepare(0,patch,rate,128,0,false,0,n?0:.5);
                quarter.prepare(0,patch,rate,128,0,false,0,n?0:.25);
                for (auto* a:{&dry,&half,&quarter}) a->release+=128;
            }
            double x=dry.tick(),y=half.tick(),z=quarter.tick();
            check(std::abs((x+y)*.5-z)<1e-9,"Fret level changed contact timing");
            peak=std::max(peak,std::abs(y-x));
            check(half.lift.left==length-1-n,"Fret contact duration");
        }
        check(peak>1e-5,"No contact on energetic fretted release");
        e.controls.fretLift=.5;
        e.on({40,1,.9,0});
        e.render(l,r,128);
        e.off(40,1);
        e.render(l,r,128);
        check(!e.voices[0].lift.left,"Open string fret noise");
        sst::FretLift quiet;
        quiet.start(rate,.5);
        double q[32]{},v[32]{},c[32]{},s[32]{};
        q[0]=v[0]=.00001;
        while (quiet.left) quiet.tick(32,q,v,c,s);
        check(v[0]==.00001 && v[1]==0,"Faded string received a release impulse");
    }
}
static void palmMute() {
    sst::Engine e;
    float l[512],r[512];
    auto& low=e.voices[0];
    e.controls.palm=.35;
    e.on({40,1,.8,0});
    e.render(l,r,128);
    check(std::abs(low.palmPressure-.10535)<1e-8,"Light palm at attack");
    e.controls.palm=1;
    e.render(l,r,64);
    check(low.palmPressure>.10535 && low.palmPressure<.86 && low.age==192,"Palm slew");
    for (int i=0;i<8;++i) e.render(l,r,512);
    check(low.palmPressure==.86 && e.serial==1,"Firm palm without retrigger");
    e.controls.palm=0;
    for (int i=0;i<8;++i) e.render(l,r,512);
    check(low.palmPressure==0,"Release palm on ringing note");
    e={};
    e.controls.player=sst::driver;
    e.on({40,1,.8,0});
    e.render(l,r,128);
    check(low.palmStyle==.18,"Driver bass accent");
    e.off(40,1);
    e.on({40,1,.8,0});
    e.render(l,r,128);
    check(low.palmStyle==.94,"Driver repeated bass");
    e={};
    e.controls.player=sst::fingerpicker;
    chord(e);
    for (int i=0;i<4;++i) e.render(l,r,512);
    check(low.palmStyle==.35 && e.voices[5].live() && e.voices[5].palmPressure==0,"Thumb and open melody");
}
static void contactSounds() {
    using T=sst::Technique;
    const auto& steel=sst::sounds[sound("Steel String")];
    for (double rate:{44100.,48000.,96000.}) for (bool eco:{false,true}) {
        for (T type:{T::pick,T::hammer,T::pull,T::tap}) {
            sst::Voice initial;
            if (type!=T::pick) {
                initial.strike({69,1,.8,5},5,steel.patch,steel,eco,rate,1);
                initial.prepare(5,steel.patch,rate,128,0,false);
                for (int k=0;k<128;++k) initial.tick();
                initial.off();
            }
            int fret=type==T::pull?3:type==T::tap?14:7;
            initial.strike({64+fret,1,.8,5},fret,steel.patch,steel,eco,rate,2,0,type);
            auto off=initial,half=initial,full=initial;
            double difference=0;
            for (int k=0;k<int(rate*.030);++k) {
                if (k%128==0) {
                    off.prepare(5,steel.patch,rate,128,0,false,0,0,k?1:0);
                    half.prepare(5,steel.patch,rate,128,0,false,0,0,k?1:.5);
                    full.prepare(5,steel.patch,rate,128,0,false);
                }
                double x=off.tick(),y=half.tick(),z=full.tick();
                difference+=std::abs(x-z);
                check(std::abs(y-(x+z)*.5)<1e-9,"Contact half mix");
                if (k>rate*.015) check(x==z,"Attack affected sustain");
            }
            check(difference>.001,"Missing contact on attack");
            for (int j=0;j<full.modes;++j)
                check(off.v[j]==full.v[j] && off.q[j]==full.q[j],"Changed string state");
        }
    }
}
static void tapContact() {
    // Isolate the impact from residual motion. Keep pitch and velocity fixed
    // so the spectrum can only change through the contact and fret geometry.
    for (bool eco:{false,true}) {
        auto spectrum=[&](int held,int target,int strike) {
            sst::Voice a;
            a.fret=held;
            a.note.key=64+target;
            a.primary=eco?16:32;
            a.modes=eco?23:45;
            a.serial=strike;
            a.force=.8;
            a.changeFret(target,sst::Technique::tap);
            std::array<double,32> result{};
            double total=0;
            for (int j=0;j<a.primary;++j) {
                result[j]=sst::sq(a.q[j])+sst::sq(a.v[j]);
                total+=result[j];
            }
            check(total>0 && std::isfinite(total),"Invalid tap energy");
            for (auto& x:result) x/=total;
            return result;
        };
        auto distance=[](const auto& a,const auto& b) {
            double d=0;
            for (int j=0;j<32;++j) d+=std::abs(a[j]-b[j]);
            return d;
        };
        auto first=spectrum(6,15,19);
        check(first==spectrum(6,15,19),"Tap playback not repeatable");
        check(distance(first,spectrum(3,15,19))>.01,"Held fret had no effect on tap colour");
        check(distance(first,spectrum(6,15,43))>.01,"Identical repeated tap colour");
        for (int target=7;target<=24;++target)
            for (int held=std::max(0,target-16);held<=target-2;++held)
                spectrum(held,target,5);
    }
}
static void stylesAndFretting() {
    using T=sst::Technique;
    sst::Engine e;
    float l[128],r[128];
    auto play=[&](int samples) {
        while (samples>0) {
            int n=std::min(128,samples);
            e.render(l,r,n);
            for (int k=0;k<n;++k) check(std::abs(l[k])<.95f && std::abs(r[k])<.95f,"Mode amplitude");
            samples-=n;
        }
    };
    auto note=[&](int key,T expected,int pin=-1,int ch=1) {
        e.on({key,ch,.8,pin});
        play(6000);
        int i=e.hand.lastSingle;
        check(i>=0 && e.hand.strings[i].technique==expected && e.voices[i].note.key==key,"Wrong articulation");
        e.off(key,ch);
    };
    for (bool eco:{false,true}) {
        e={};
        e.controls.economy=eco;
        e.controls.player=sst::tapper;
        note(67,T::pick);
        int string=e.hand.lastSingle;
        bool direction=e.up;
        note(70,T::hammer);
        note(79,T::tap);
        note(70,T::pull);
        note(67,T::pull);
        check(e.hand.lastSingle==string && e.up==direction,"Connected run changed pick or string");
        note(67,T::pick);
        play(2000);
        note(79,T::pick);
        note(81,T::pick,-1,2);
        note(83,T::hammer,-1,2);
        note(77,T::pick,-1,2);
        e.midi(0xb0,20,100);
        note(79,T::pick,-1,2);
        check(e.up && !e.cue,"Explicit pick cue lost");
        note(65,T::pick,4);
        note(67,T::pick,5);
        note(88,T::pick);
        play(20000);
        check(!live(e),"Tap survived final release");
    }
    // The mode decides when the right hand joins the exact same line.
    for (int m=0;m<3;++m) {
        e={}; e.controls.player=sst::tapper; e.controls.mode=m;
        note(67,T::pick);
        note(71,m==2?T::tap:T::hammer);
        note(67,T::pull);
        note(72,m==0?T::pick:T::tap);
    }
    e={}; e.controls.player=sst::tapper; e.controls.mode=1; e.controls.fretLift=.5;
    e.setClock(true,120,0,0,4);
    note(67,T::pick);
    int startString=e.hand.lastSingle;
    e.on({79,1,.8});
    play(64);
    check(e.hand.strings[startString].queued && !e.voices[startString].lift.left,"Fret lift before delayed tap");
    play(2000);
    check(e.voices[startString].note.key==79 && e.hand.strings[startString].technique==T::tap,"Missing displaced tap");
    e={}; e.controls.player=sst::romantic; e.controls.mode=2;
    note(65,T::pick,4);
    note(69,T::hammer);
    note(65,T::pull);
    e.on({67,1,.8,5}); play(6000);
    e.on({69,1,.8}); play(6000);
    check(e.hand.strings[e.hand.lastSingle].technique==T::pick && live(e)>=2,"Overlapping voices stolen");
    for (int p=sst::driver;p<=sst::tapper;++p) {
        double metrics[3]{};
        for (int m=0;m<3;++m) {
            e={}; e.controls.player=static_cast<sst::Player>(p); e.controls.mode=m;
            e.setClock(true,120,0,0,4);
            chord(e);
            for (int j=0;j<375;++j) {
                play(128);
                for (float x:l) metrics[m]+=x*x;
            }
            check(metrics[m]>0 && e.serial>0,"Silent pattern");
            auto next=e.controls;
            next.mode=(m+1)%3;
            int before=e.serial;
            e.configure(next);
            check(e.serial==before,"Mode change retriggered notes");
            play(48000);
            check(e.serial>before,"New mode failed to take over held chord");
            for (int k:{40,47,52,56,59,64}) e.off(k,1);
            play(24000);
            check(!live(e),"Mode switch stuck note");
        }
        check(metrics[0]!=metrics[1] && metrics[0]!=metrics[2] && metrics[1]!=metrics[2],"Identical player modes");
    }
}
static void players() {
    sst::Engine e;
    float l[512],r[512];
    auto render=[&](int length) {
        while (length>0) {
            int n=std::min(457,length);
            e.render(l,r,n);
            length-=n;
        }
    };
    e.custom=sst::sounds[0];
    e.customIndex=0;
    e.custom.patch.stroke=3;
    e.custom.patch.balance=50;
    auto stroke=[&](int key,int pin,bool up) {
        e.on({key,1,.8,pin});
        render(17);
        check(e.up==up && std::abs(e.voices[pin].note.velocity-(up?1.:.6))<1e-7,"Economy direction / force");
        e.off(key,1);
    };
    stroke(55,0,false);
    stroke(50,1,false); // Pitch descends while the hand moves toward high E.
    stroke(52,2,false);
    stroke(54,2,true);
    stroke(49,1,true);
    stroke(40,0,true);
    e.midi(0xb0,20,96);
    stroke(55,3,true);
    stroke(56,3,false);
    for (int p=sst::driver;p<=sst::funk;++p) {
        e={};
        e.controls.player=static_cast<sst::Player>(p);
        e.setClock(true,100,0,0,4);
        chord(e);
        render(28800*2);
        constexpr int counts[]={0,16,7,6,6,17};
        check(e.serial==counts[p],"Unexpected two-beat pattern");
        for (int k:{40,47,52,56,59,64}) e.off(k,1);
        render(28800);
        check(!live(e) && e.serial==counts[p],"Stale chord after note-off");
    }
    e={};
    e.controls.player=sst::driver;
    e.setClock(true,100,0,0,4);
    chord(e);
    render(2400);
    auto c=e.controls;
    c.player=sst::fingerpicker;
    e.configure(c);
    render(1);
    check(e.serial==6 && live(e)==6,"Changing player retriggered a grip");
    render(14500);
    check(e.serial==7,"New player did not take over held grip");
    c.player=sst::asWritten;
    e.configure(c);
    render(30000);
    check(e.serial==7,"Bypass kept generating strokes");
    e.setClock(true,100,0,0,4);
    render(17000);
    check(!live(e),"Loop wrap left a player voice");
    c.player=sst::driver;
    e.configure(c);
    e.setClock(true,100,.28,0,4);
    e.midi(0x90,64,100);
    int delay=int(std::round(28800*.06*sst::Performance::arch(.28)));
    render(delay);
    check(!live(e),"Off-grid attack too soon");
    render(1);
    check(live(e)==1,"Off-grid attack missing");
    e.midi(0xb0,123,0);
    chord(e);
    render(1);
    e.midi(0xb0,120,0);
    render(30000);
    check(!live(e) && e.serial==8,"Panic leaked pending strokes");
    e={};
    e.controls.player=sst::driver;
    e.setClock(true,100,.5,0,4);
    e.midi(0x90,64,90);
    render(300);
    e.off(64,1);
    render(1728);
    check(e.serial==1 && live(e)==1,"Short offbeat single was dropped");
    render(18000);
    check(!live(e),"Short offbeat single was not released");
    e={};
    e.controls.player=sst::romantic;
    e.midi(0x90,67,96);
    render(21000);
    double depth=0;
    for (auto& a:e.voices) if (a.live()) depth=std::abs(a.shiftNow);
    check(depth>.03,"Delayed solo vibrato missing");
    e.setClock(true,120,0,0,4);
    chord(e);
    render(100);
    e.setClock(false,120,0,0,4);
    render(36000);
    check(!live(e),"Host stop left pending player strokes");

    // Start at bar five. The transport flag or the PPQ position may
    // arrive one callback after the MIDI, at a different free-run tempo.
    for (bool latePlay:{false,true}) {
        e={};
        e.controls.player=sst::fingerpicker;
        e.controls.mode=1;
        e.setClock(!latePlay,0,NAN,0,4);
        render(512);
        for (int k:{48,52,55}) e.midi(0x90,k,96);
        render(512);
        check(e.serial==1,"Delayed first Travis stroke");
        e.setClock(true,100,16+512./28800,16,4);
        check(std::abs(e.hand.origin-16)<1e-9,"Late start lost the chord phase");
        render(115200-512);
        check(e.serial==16 && !e.dropped,"Late start lost or doubled Travis strokes");
        e.setClock(true,100,16,16,4,true);
        for (int k:{48,52,55}) e.midi(0x90,k,96);
        render(256);
        e.setClock(true,100,16+256./28800,16,4);
        render(115200-256);
        check(e.serial==32,"Wrapped Travis Roll lost its grip");
        e.setClock(true,100,28,28,4);
        render(36000);
        check(!live(e) && e.serial==32,"Seek leaked strokes");
    }
    e={};
    e.controls.player=sst::fingerpicker;
    e.setClock(false,120,0,0,4);
    chord(e);
    render(512);
    e.setClock(false,120,0,0,4);
    render(512);
    e.setClock(true,120,0,0,4);
    check(!e.hand.rhythm,"Stale preview carried into playback");
}
static void pickupResponse() {
    // A pickup stays fixed on the body. Fret XII doubles the spatial
    // frequency at the same harmonic, independently of pitch bending.
    auto coil=sst::pickups[3];
    check(coil.read(2,1,.5,440)==coil.read(2,2,1,440),"Pickup geometry at XII");
    auto pair=sst::pickups[4];
    auto one=pair;
    one.separation=0;
    check(pair.read(2,18,.5,1800)*one.read(2,18,.5,1800)<0,"Dual coil cancellation");
    const auto& steel=sst::sounds[sound("Steel String")];
    for (bool eco:{false,true}) for (double rate:{44100.,48000.,96000.}) {
        sst::Voice a;
        a.strike({69,1,.8,5},5,steel.patch,steel,eco,rate,1);
        auto ref=a;
        double error=0;
        for (int block=0;block<40;++block) {
            int index=block<2?0:block<9?block-1:block<15?6:0;
            a.prepare(5,steel.patch,rate,128,0,false,0,0,.5,index);
            ref.prepare(5,steel.patch,rate,128,0,false,0,0,.5);
            for (int n=0;n<128;++n) {
                double x=a.tick(),y=ref.tick();
                check(std::isfinite(x) && std::abs(x)<2,"Pickup switching level");
                if ((block==2 && n==0) || block>=30) check(std::abs(x-y)<1e-12,"Pickup crossfade endpoints");
                error+=std::abs(x-y);
            }
        }
        check(error>.1,"Muted pickup selection");
        for (int j=0;j<a.modes;++j)
            check(a.v[j]==ref.v[j] && a.q[j]==ref.q[j],"Pickup altered vibrating string");
    }
}

static void playerAuditions() {
    // Compare actual audio. Runs of single notes can have an identical
    // attack count even when the accents, gates and timing are different.
    for (int index=0;index<sst::tourIndex;++index) {
        sst::Engine a,b;
        a.controls.sound=b.controls.sound=sound("Bare Wire");
        a.controls.player=sst::romantic;
        b.controls.player=sst::funk;
        a.startTrack(index,-1,1);
        b.startTrack(index,-1,1);
        const auto& track=sst::tracks[index];
        bool different=false;
        float l[128],r[128],x[128],y[128];
        int frames=int(std::round(track.duration*a.rate));
        while (frames>0) {
            int n=std::min(128,frames);
            a.setClock(true,140,24,24,4);
            a.render(l,r,n);
            b.render(x,y,n);
            check(a.hand.bpm==track.bpm && track.bpm>0,"Wrong loop clock");
            for (int j=0;j<n;++j)
                if (std::abs(l[j]-x[j])>.0001f || std::abs(r[j]-y[j])>.0001f) different=true;
            frames-=n;
        }
        check(different && a.serial && b.serial && !a.dropped && !b.dropped,"Loop player override");
        a.render(l,r,128);
        check(a.frame==128 && a.hand.beat<.01,"Loop wrap lost beat alignment");
    }
    {
        sst::Engine e;
        e.controls.sound=sound("Bare Wire");
        e.startTrack(0,-1,1); // Open voicings, first chord spans almost four beats.
        auto play=[&](int blocks){
            float l[128],r[128];
            while (blocks--) e.render(l,r,128);
        };
        play(65);
        check(e.serial==6 && !e.hand.rhythm,"As written changed the opening chord");
        auto c=e.controls;
        c.player=sst::funk;
        e.configure(c);
        play(1);
        check(e.serial==6 && e.frame==66*128,"Switch restarted loop");
        play(185);
        check(e.serial>6 && e.hand.rhythm,"Player did not join the held chord");
        c.player=sst::asWritten;
        e.configure(c);
        int last=e.serial;
        play(200);
        check(e.serial==last && !e.hand.rhythm,"As written kept generating strokes");
        c.player=sst::fingerpicker;
        c.mode=1;
        e.configure(c);
        play(130);
        check(e.serial>last && e.performanceMode()==1,"Failed to resume in new mode");
        e.startGuide(0,0);
        play(2);
        check(!e.playerLoop() && !e.hand.rhythm,"Player took over guide");
    }
    for (int index=9;index<sst::tourIndex;++index) {
        sst::Engine e;
        e.customIndex=0;
        e.custom=sst::variations[index==9?2:index==10?0:3];
        e.controls.pickup=e.custom.pickup;
        e.controls.tone=e.custom.tone;
        e.startTrack(index,-1,1);
        const auto& track=sst::tracks[index];
        int hits[4]{},seen[6]{},palmed=0;
        float l[128],r[128];
        for (int n=0;n<track.duration*e.rate;n+=128) {
            e.setClock(true,140,24,24,4);
            e.render(l,r,128);
            check(e.hand.bpm==track.bpm,"Host tempo overrode audition");
            for (int i=0;i<6;++i) {
                const auto& a=e.voices[i];
                if (a.serial==seen[i]) continue;
                seen[i]=a.serial;
                ++hits[int(e.hand.strings[i].technique)];
                if (a.palmPressure>.08) ++palmed;
            }
        }
        check(e.dropped==0 && hits[0]>0,"Unplayable audition");
        if (index==9) check(palmed>40,"Missing palm-muted rhythm");
        if (index==10) check(hits[0]>=60 && palmed>=12,"Missing alternating thumb");
        if (index==11) check(hits[1]>=8 && hits[2]>=8 && !hits[3],"Missing legato");
        if (index==12) check(hits[3]>=8 && hits[2]>hits[3],"Missing two-hand taps");
        e.stopTrack();
        e.setClock(true,140,24,24,4);
        check(e.hand.bpm==140 && e.performer()==sst::asWritten,"Player leaked outside audition");
    }
}

static void combo() {
    for (double rate:{44100.,48000.,96000.}) {
        // Compare soft and hard attacks on one string. The clean setting
        // largely retains the input ratio. Overdrive compresses that ratio.
        auto level=[&](double gain,double force) {
            sst::Amp amp;
            amp.set(gain,rate);
            double energy=0;
            for (int n=0;n<rate*.2;++n) {
                double x=force*std::sin(2*sst::pi*220*n/rate),l=x,r=0;
                amp.tick(l,r);
                if (gain==0) check(l==x,"Amp bypass changed samples");
                check(std::abs(r)<1e-12 && std::isfinite(l),"Amp channel isolation");
                if (n>=rate*.1) energy+=l*l;
            }
            return std::sqrt(energy);
        };
        check(level(0,.2)>0,"No DI");
        double clean=level(1,.2)/level(1,.025);
        double hot=level(9,.2)/level(9,.025);
        check(clean>7 && clean<8.1 && hot>1 && hot<3,"Combo dynamics");
        sst::Amp amp;
        amp.set(0,rate);
        double last=0;
        for (int n=0;n<rate*.5;++n) {
            if (n==128) amp.set(10,rate);
            if (n==int(rate*.2)) amp.set(0,rate);
            double x=.11*std::sin(2*sst::pi*110*n/rate),l=x,r=x;
            amp.tick(l,r);
            check(l==r && std::abs(l-last)<.04,"Amp gain slew");
            if (n>rate*.46) check(l==x,"Amp did not return to bypass");
            last=l;
        }
    }
}

static void tourPlayers() {
    sst::Engine e;
    e.controls.player=sst::minimalist;
    e.controls.mode=1;
    e.controls.amp=3;
    float l[128],r[128];
    bool heard[7]{};
    int taps=0,pulls=0,muted=0,seen[6]{};
    e.mapper.open[0]=33;
    e.startTrack(sst::tourIndex,0,4);
    while (e.track) {
        e.setClock(true,74,7,4,4);
        e.render(l,r,128);
        if (!e.track) break;
        auto& cue=sst::cues[e.part];
        heard[e.performer()]=true;
        check(e.performer()==cue.player && e.performanceMode()==cue.mode,"Tour lost its performer");
        check(e.hand.bpm==112 && e.scene.amp==cue.sound.amp,"Tour clock or amp");
        for (int j=0;j<6;++j) {
            auto& a=e.voices[j];
            if (a.serial==seen[j]) continue;
            seen[j]=a.serial;
            auto technique=e.hand.strings[j].technique;
            if (e.part==9 && technique==sst::Technique::tap) ++taps;
            if (e.part==10 && technique==sst::Technique::pull) ++pulls;
            if (e.part==8 && a.palmPressure>.2) ++muted;
        }
        for (int n=0;n<128;++n) check(std::abs(l[n])<1 && std::abs(r[n])<1,"Tour output");
    }
    check(e.mapper.open[0]==33,"Tour changed low string tuning");
    for (bool used:heard) check(used,"Tour skipped a player");
    check(!e.dropped && taps>=10 && pulls>=4 && muted>=30,"Tour technique coverage");
    check(e.performer()==sst::minimalist && e.performanceMode()==1 && e.controls.amp==3,"Tour leaked settings");
}

static void toneResponse() {
    for (double rate:{44100.,48000.,96000.}) {
        auto response=[&](double dial,double hz) {
            sst::Tone tone;
            tone.set(dial,rate);
            double input=0,output=0;
            for (int n=0;n<rate*.2;++n) {
                double sample=std::sin(2*sst::pi*hz*n/rate), l=sample,r=0;
                tone.tick(l,r);
                check(r==0 && std::isfinite(l),"Tone stereo isolation");
                if (dial==5) check(l==sample,"Tone midpoint must be transparent");
                if (n>=rate*.1) { input+=sample*sample; output+=l*l; }
            }
            return std::sqrt(output/input);
        };
        check(response(5,440)==1 && response(0,60)<1.04,"Tone neutral and bass");
        double body=response(0,330);
        check(body>1.14 && body<1.24 && response(10,330)<.9,"Tone low mids");
        double warm=response(2.5,5000);
        check(response(0,5000)<.15 && warm>.3 && warm<.6 && response(10,5000)>1.6,"Tone treble");
        sst::Tone tone;
        tone.set(5,rate);
        for (double dial:{0.,10.,5.,10.,0.,5.}) {
            double l=.5,r=-.5;
            for (int n=0;n<rate*.25;++n) {
                if (n%64==0) tone.set(dial,rate);
                l=.5; r=-.5;
                tone.tick(l,r);
                check(std::abs(l-.5)<.012 && r==-l,"Tone automation discontinuity");
            }
            if (dial==5) check(l==.5,"Return to neutral");
        }
    }
}
int main() {
    static_assert(std::size(sst::sounds)==55);
    float l[512],r[512];
    sst::Engine e;
    sst::Space room;
    room.prepare(48000);
    auto initial=allocations;
    toneResponse();
    combo();
    tourPlayers();
    pickupResponse();
    playerAuditions();
    fretLift();
    palmMute();
    contactSounds();
    tapContact();
    stylesAndFretting();
    players();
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
            if (j==80) e.controls.palm=1;
            e.render(l,r,frames);
            for (int n=0;n<frames;++n)
                check(std::abs(l[n])<.95f && std::abs(r[n])<.95f,"Audio out of bounds");
        }
    }
    e={};
    e.space=&room;
    for (int index=0;index<sst::tourIndex;++index) {
        e.startTrack(index,-1,2);
        double total=0;
        for (int block=0;block<100;++block) {
            e.render(l,r,512);
            for (float x:l) total+=x*x;
        }
        check(total>0 && e.frame==51200,"Loop playback");
    }
    for (int i=0;i<16;++i) {
        e.startTrack(sst::tourIndex,i,3);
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
