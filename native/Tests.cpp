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
    for (int i=0;i<sst::soundCount;++i) if (!std::strcmp(sst::sounds[i].name,name)) return i;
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
static void fingerVibrato() {
    using namespace sst;
    Engine e;
    float l[128],r[128];
    auto play=[&](int n) {
        while (n>0) {
            int frames=std::min(n,128);
            e.render(l,r,frames);
            n-=frames;
        }
    };
    // A single CC1 gesture must be able to relax one string while pushing
    // another. Even a very shallow bend must stay above its original fret.
    for (int steps:{16,256}) {
        e={};
        e.controls.sound=sound("Bare Wire");
        e.controls.mpe=true;
        e.on({69,2,.85,5});
        e.on({62,3,.85,4});
        play(1800);
        e.midi(0xe1,steps%128,64+steps/128);
        play(9600);
        double held=e.voices[5].shiftNow;
        check(held>0,"Member failed to bend");
        e.midi(0xb0,1,127);
        double relaxed=0,pushed=0;
        for (int i=0;i<240;++i) {
            play(113);
            double hi=e.voices[5].shiftNow,lo=e.voices[4].shiftNow;
            check(hi>=0 && hi<=held+.00001 && lo>=0,"Wrong direction for independent vibrato");
            relaxed=std::max(relaxed,held-hi);
            pushed=std::max(pushed,lo);
        }
        check(relaxed>.05 && pushed>.1,"Wheel did not engage both strings");
        e.midi(0xb0,1,0);
        play(11000);
        check(std::abs(e.voices[5].shiftNow-held)<.00001 && !e.voices[4].shiftNow,"Wheel lost pitch on return");
    }
    // The wheel can take over an automatic bend without cancelling it.
    for (bool wheel:{false,true}) {
        e={};
        e.controls.player=architect;
        e.controls.mode=1;
        e.on({70,1,.9,5});
        play(15000);
        if (wheel) e.midi(0xb0,1,100);
        double lowest=2;
        for (int i=0;i<65;++i) {
            play(128);
            double shift=e.voices[5].shiftNow;
            check(shift>1.5 && shift<=2,"Split Bend lost its target or sharpened");
            lowest=std::min(lowest,shift);
        }
        check(lowest<1.99,"No return vibrato on Split Bend");
    }
}

static void fretGrind() {
    sst::Engine e;
    float l[128],r[128];
    auto play=[&](int samples) {
        while (samples>0) {
            int n=std::min(samples,113);
            e.render(l,r,n);
            samples-=n;
        }
    };
    auto start=[&](int key=69) {
        e={};
        e.controls.sound=sound("Bare Wire");
        e.controls.fretGrind=1;
        e.on({key,1,.85,5});
    };
    auto& a=e.voices[5];
    // Isolate the primary harmonic. An upper-mode rub must not be the
    // only reason a tail sounds louder, and pitch must stay identical.
    for (double rate:{44100.,48000.,96000.}) for (bool economy:{false,true}) {
        double previous=0,pitch=0;
        for (double amount:{0.,.5,1.}) {
            start();
            e.rate=rate;
            e.controls.economy=economy;
            e.controls.fretGrind=amount;
            e.midi(0xb0,1,110);
            play(int(rate*1.4));
            double power=sst::sq(a.q[0])+sst::sq(a.v[0]);
            if (!amount) pitch=a.shiftNow;
            check(a.shiftNow==pitch && (a.grind.impulse>0)==(amount>0),"Grind modulation or pitch");
            check(power>previous && power<a.reference,"Grind sustain range");
            previous=power;
            e.off(69,1);
            play(128);
            check(!a.grind.impulse,"Grind on release");
        }
    }
    start(64);
    e.midi(0xb0,1,127);
    play(9600);
    check(!a.fret && !a.grind.impulse,"Grind on open string");
    start();
    play(1200);
    e.midi(0xe0,0,96);
    play(600);
    check(a.shiftNow>0 && !a.grind.impulse,"Whammy created fret motion");
    e={};
    e.controls.sound=sound("Bare Wire");
    e.controls.fretGrind=1;
    e.controls.player=sst::romantic;
    e.controls.mode=1;
    e.on({69,1,.85,5});
    play(4800);
    check(!a.grind.impulse,"Grind before automatic vibrato");
    play(22800);
    check(a.grind.impulse>0,"No automatic vibrato contact");
    e.midi(0xb0,64,127);
    e.off(69,1);
    play(128);
    check(!a.grind.impulse,"Pedal retained finger contact");
    e={};
    e.controls.sound=sound("Bare Wire");
    e.controls.fretGrind=1;
    e.controls.mpe=true;
    e.on({69,2,.85,5});
    e.on({62,3,.85,4});
    play(1800);
    e.midi(0xe1,0,66);
    play(480);
    check(a.grind.impulse>0 && !e.voices[4].grind.impulse,"MPE grind leaked across strings");
    play(9600);
    check(!a.grind.impulse,"Stationary member bend still grinding");
    e.midi(0xe1,0,64);
    play(480);
    check(a.grind.impulse>0,"Return bend did not excite string");
    e.controls.fretGrind=0;
    play(128);
    check(!a.grind.impulse,"Grind bypass");
    e={};
    e.controls.sound=sound("Bare Wire");
    e.controls.player=sst::architect;
    e.controls.mode=1;
    e.controls.fretGrind=1;
    e.on({64,1,.8,4});
    e.on({70,1,.9,5});
    play(7200);
    check(a.grind.impulse>0 && !e.voices[4].grind.impulse,"Split Bend contact routing");
    play(9120); // At 340 ms the bend has settled and vibrato has not started.
    check(!a.grind.impulse,"Split Bend stationary pressure");
    play(4800);
    check(a.grind.impulse>0,"No contact when vibrato starts on the held bend");
    e={};
    e.controls.sound=sound("Bare Wire");
    e.controls.player=sst::architect;
    e.controls.mode=2;
    e.controls.fretGrind=1;
    e.on({69,1,.8,5});
    play(6000);
    e.off(69,1);
    e.on({76,1,.8,5});
    play(2400);
    check(a.shiftNow<-1 && !a.grind.impulse,"Slide mistaken for a sideways bend");
    start();
    e.midi(0xb0,1,127);
    // Bare Wire has a ten-second natural decay even without movement.
    // Hold the wheel well past that decay, checking the actual string.
    play(48000*10);
    double fading=sst::sq(a.q[0])+sst::sq(a.v[0]);
    check(fading<a.reference*.001,"Unbounded grind sustain");
    play(48000*20);
    check(!a.grind.impulse && std::abs(l[0])<.00001,"Grind on an exhausted string");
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
    // A MIDI descent from high E fret 12 can stay in position on B.
    // The same interval in Glissando is an intentional one-string slide.
    for (auto player:{sst::romantic,sst::tapper,sst::architect}) {
        e={}; e.controls.player=player; e.controls.mode=2;
        e.midi(0x90,76,105); play(6000);
        check(e.hand.lastSingle==5 && e.voices[5].fret==12,"High E starting position");
        e.midi(0x80,76,0); e.midi(0x90,70,99); play(6000);
        const bool slide=player==sst::architect;
        int i=slide?5:4;
        check(e.hand.lastSingle==i && e.voices[i].fret==(slide?6:11) &&
              e.hand.strings[i].technique==(slide?T::slide:T::pick),"Player descent routing");
    }
    // Three frets below the hand, the tapper keeps the contact, while a
    // legato player can re-pick on B and resume connected playing there.
    for (auto player:{sst::romantic,sst::tapper}) {
        e={}; e.controls.player=player; e.controls.mode=2;
        note(76,T::pick);
        note(73,player==sst::tapper?T::pull:T::pick);
        check(e.hand.lastSingle==(player==sst::tapper?5:4),"Player crossing preference");
        note(74,T::hammer);
    }
    e={}; e.controls.player=sst::romantic; e.controls.mode=2;
    note(76,T::pick);
    note(73,T::pull,5);
    check(e.hand.lastSingle==5,"Explicit string pin lost");
    // Unpinned host chords must select one string for the bend and
    // leave the other string at written pitch, regardless of input order.
    for (int velocity:{88,120}) {
        e={}; e.controls.player=sst::architect; e.controls.mode=1;
        e.midi(0x90,70,velocity); e.midi(0x90,64,velocity);
        play(15000);
        int held=0;
        for (auto& a:e.voices) if (a.live()) {
            ++held;
            double expected=a.note.key==70?(velocity==120?2.:1.):0.;
            check(std::abs(a.shiftNow-expected)<.001,"Independent string bend");
        }
        check(held==2,"Bend lost its anchor");
        play(25000);
        for (auto& a:e.voices) if (a.live())
            check(std::abs(a.shiftNow)<.1,"String did not return to pitch");
    }
    e={}; e.controls.player=sst::architect; e.controls.mode=2;
    note(69,T::pick,5);
    e.on({76,1,.8,5});
    play(128);
    check(e.hand.strings[5].technique==T::slide && std::abs(e.voices[5].shiftNow+7)<.01,"Glide origin");
    play(3500);
    check(e.voices[5].shiftNow>-5 && e.voices[5].shiftNow< -2,"Glide travel");
    play(4800);
    check(std::abs(e.voices[5].shiftNow)<.01,"Glide destination");
    e.off(76,1);
    note(66,T::pick,5); // beyond the nine-fret reach
    note(64,T::pick,5); // open strings have no finger to slide
    note(70,T::pick,5);
    play(2500);
    note(72,T::pick,5); // the rest separates two phrases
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
    for (int p=sst::driver;p<=sst::architect;++p) {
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
static void grooveTiming() {
    sst::Performance h;
    h.synced=true;
    for (double amount:{0.,.5,1.}) {
        check(std::abs(h.pocket(sst::driver,.5,0,amount)-(.5+.060*amount))<1e-9,"Offbeat groove");
        check(std::abs(h.pocket(sst::minimalist,2.,0,amount)-(2.+.052*amount))<1e-9,"Bar groove");
        check(h.pocket(sst::driver,4.,0,amount)==4.,"Groove moved a downbeat");
    }
    h.synced=false;
    check(h.pocket(sst::driver,.5,0,1)==.5,"Unsynced groove");

    sst::Engine e;
    e.controls.player=sst::driver;
    e.setClock(true,120,0,0,4);
    chord(e);
    float l[128],r[128];
    for (int i=0;i<64;++i) e.render(l,r,128);
    check(e.serial==6 && std::abs(e.hand.next-.56)<1e-8,"Driver first beat");
    auto c=e.controls;
    for (double value:{.5,0.,1.}) {
        c.groove=value;
        e.configure(c);
        check(e.serial==6 && e.hand.step==2 && std::abs(e.hand.next-(.5+.06*value))<1e-8,
              "Groove change retriggered or lost a held chord");
    }
    e.startTrack(sst::tourIndex,1,1);
    e.render(l,r,128);
    check(e.grooveAmount()==.25,"Demo should start at Half over the lighter bass pocket");
    e.tourOptions(false,1.);
    check(e.grooveAmount()==.5 && !e.tourClick.enabled,"Tour groove or click did not switch");
    e.stopTrack();
    check(e.grooveAmount()==1,"Tour groove leaked");
}

static void driverGrips() {
    // At 112 BPM the second rounded beat spans 25,715 samples.
    // Rounding the interval to nearest instead retriggers the last sample.
    {
        sst::Engine e;
        e.controls.player=sst::driver;
        e.controls.mode=2;
        e.controls.groove=0;
        e.setClock(true,112,25714.*112/(60*48000),0,4);
        chord(e);
        float l[128],r[128];
        for (int n=25715;n>0;n-=128) e.render(l,r,std::min(128,n));
        check(e.serial==6+2+3+4,"Extra downstroke at a rounded release boundary");
    }
    // Use host MIDI, without any tour patches, pins or written accents.
    for (int mode:{1,2}) for (int bpm:{112,180}) for (double groove:{0.,.5,1.}) {
        sst::Engine e;
        e.controls.player=sst::driver;
        e.controls.mode=mode;
        e.controls.groove=groove;
        e.setClock(true,bpm,0,0,4);
        chord(e);
        int seen[6]{},width[8]{};
        float l[128],r[128];
        const double beatFrames=e.rate*60/bpm;
        int length=int(std::round(2*beatFrames));
        double firstPoint=0;
        for (int frame=0;frame<length;) {
            int n=std::min(128,length-frame);
            e.render(l,r,n);
            frame+=n;
            for (int i=0;i<6;++i) {
                auto& a=e.voices[i];
                if (seen[i]==a.serial) continue;
                seen[i]=a.serial;
                int at=frame-a.age;
                int step=int(std::round(4*at/beatFrames));
                check(step>=0 && step<8,"Driver stroke outside two beats");
                ++width[step];
                if (mode==2) {
                    check(!e.up,"Punk upstroke");
                    if (!i) {
                        double b=step*.25;
                        double expected=b+.036*groove*sst::Performance::arch(b);
                        check(std::abs(at-expected*beatFrames)<1.1,"Punk timing drift");
                        if (!step) firstPoint=a.point;
                        if (step==2) check(std::abs(a.point-firstPoint)>.001,"Static punk pick");
                    }
                }
            }
        }
        constexpr int gallop[]={2,0,1,1,6,0,1,1};
        constexpr int slow[]={6,2,3,3,6,2,3,4},fast[]={6,0,2,0,3,0,3,0};
        const int* pattern=mode==1?gallop:bpm==112?slow:fast;
        for (int k=0;k<8;++k) check(width[k]==pattern[k],"Held Driver grip pattern");
        int end=e.serial;
        for (int k:{40,47,52,56,59,64}) e.off(k,1);
        for (int i=0;i<200;++i) e.render(l,r,128);
        check(!live(e) && end==e.serial,"Stale Driver strokes after release");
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
    render(8000);
    double depth=0;
    // A single sample can coincide with the finger returning to rest.
    for (int i=0;i<110;++i) {
        render(128);
        for (auto& a:e.voices) if (a.live()) {
            check(a.shiftNow>=0,"Straight note dipped below its fret");
            depth=std::max(depth,a.shiftNow);
        }
    }
    check(depth>.12 && depth<=.35,"Delayed solo vibrato missing or too wide");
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

static void crosscutChecks() {
    // Even a two-string grip must have a playable target on every pulse.
    for (int count=2;count<=6;++count) {
        sst::Engine e;
        e.controls.player=sst::architect;
        e.setClock(true,120,0,0,4);
        float l[128],r[128];
        auto play=[&](int frames) {
            while (frames>0) {
                int n=std::min(frames,128);
                e.render(l,r,n);
                frames-=n;
            }
        };
        constexpr int line[]={0,2,1,2,3,2,1};
        int last=-1;
        for (int j=0;j<32;++j) {
            // Change fret each bar, without skipping or restarting a cycle.
            if (j%8==0) for (int i=count-1;i>=0;--i) {
                int key=e.mapper.open[i]+2+j/8;
                if (j) e.off(key-1,1);
                e.on({key,1,.85,i});
            }
            play(1);
            check(e.serial==j+1 && e.up==bool(j%2),"Crosscut pulse or pick direction");
            check(e.lastString>=0 && e.lastString<count && e.lastString!=last,"Crosscut string crossing");
            if (count==4) check(e.lastString==line[j%7],"Crosscut restarted across grips");
            last=e.lastString;
            play(11999);
            check(e.serial==j+1 && e.voices[last].release<0,"Crosscut early attack or gap");
        }
        for (int i=0;i<count;++i) e.off(e.mapper.open[i]+5,1);
        play(24000);
        check(!live(e) && e.serial==32,"Crosscut ignored release");
        chord(e);
        play(1);
        check(e.serial==33 && !e.up && e.lastString==0,"Crosscut failed to reset after rest");
    }
}

static void crosscutRotation() {
    // Each pass advances by 32 mod 7 = four notes. Test both starting
    // offsets through the first full realignment at bar 29.
    for (int index:{-1,13,16}) {
        bool audition=index>=0;
        sst::Engine e;
        e.controls.player=sst::architect;
        if (audition) e.startTrack(index,-1,1);
        else e.setClock(true,120,0,0,4);
        const int offset=index==16?6000:0;
        float l[127],r[127];
        auto play=[&](int samples){
            for (int n=0;n<samples;n+=127) e.render(l,r,std::min(127,samples-n));
        };
        for (int pass=0;pass<=7;++pass) {
            if (!audition) {
                if (pass) e.setClock(true,120,0,0,4,true);
                chord(e);
            }
            play(offset);
            for (int j=0;j<32;++j) {
                int pick=32*pass+j;
                check(e.serial==pick,"Crosscut early attack");
                play(1);
                check(e.serial==pick+1 && !e.dropped,"Crosscut missed a rotating attack");
                check(e.hand.crossStep==pick%14 && e.up==bool(pick%2),"Crosscut phase lost");
                play(11999-(j==31?offset:0));
            }
            check(e.serial==32*(pass+1),"Crosscut extra attack");
        }
        if (audition) e.startTrack(index,-1,2);
        else {
            e.setClock(false,120,0,0,4);
            e.setClock(true,120,0,0,4);
            chord(e);
        }
        play(offset);
        e.render(l,r,1);
        check(e.hand.crossStep==0,"Crosscut carried phase through a stop");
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
    for (int index=0;index<sst::tourIndex;++index) {
        if (!sst::tracks[index].player) continue;
        sst::Engine e;
        constexpr const char* auditionSounds[]={"Iron Heel","Porch Light","After Hours","After Hours",
                                                "Angle Iron","Signal Flare","Endless Line","Angle Iron"};
        check(index>=9 && index<9+int(std::size(auditionSounds)),"Missing featured loop sound");
        e.controls.sound=sound(auditionSounds[index-9]);
        e.controls.pickup=e.selected().pickup;
        e.controls.tone=e.selected().tone;
        e.startTrack(index,-1,1);
        const auto& track=sst::tracks[index];
        int hits[5]{},seen[6]{},palmed=0;
        float l[128],r[128];
        for (int n=0;n<track.duration*e.rate;n+=128) {
            e.setClock(true,140,24,24,4);
            e.render(l,r,std::min(128,int(std::round(track.duration*e.rate))-n));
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
        if (index==11 || index==12) {
            for (int j=0;j<track.length;++j)
                check(track.events[j].pin<0,"Melody forces one string");
            check(seen[4] && seen[5],"Melody did not cross between B and high E");
        }
        if (index==11) check(hits[1]>=8 && hits[2]>=8 && !hits[3],"Missing legato");
        if (index==12) check(hits[3]>=8 && hits[2]>hits[3],"Missing two-hand taps");
        if (index==13 || index==16) check(hits[0]==32,"Crosscut must sound all four bars of eighths");
        if (index==15) check(hits[4]>=10,"Glissando loop failed to connect");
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

static void tourAccents() {
    for (double rate:{44100.,48000.,96000.}) {
        sst::TourClick click;
        for (int section=0;section<16;++section) {
            click.seek(section);
            int64_t frame=std::llround(sst::tourSteps[section*64]*rate);
            float l[128]{},r[128]{};
            click.render(l,r,128,frame,rate,75);
            check(l[0]==0 && l[5]!=0 && l[5]==r[5],"Tour click seek");
            click.enabled=false;
            click.render(l,r,128,frame+128,rate,75);
            click.seek(section);
            float quiet[128]{};
            click.render(quiet,r,128,frame,rate,75);
            for (float x:quiet) check(x==0,"Tour click mute");
            click.enabled=true;
        }
        click.seek(15);
        float l[128]{},r[128]{};
        click.render(l,r,128,std::llround(sst::tourSteps[63*16]*rate),rate,75);
        for (float x:l) check(x==0,"Click over final harmonics");
    }
    sst::Engine e;
    e.startTrack(sst::tourIndex,15,0);
    int bells=0;
    float l[128],r[128];
    while (e.track) {
        e.render(l,r,128);
        for (int i:{2,3,4}) {
            auto& v=e.voices[i];
            if (!v.note.harmonic || v.age<7200 || v.age>=7328) continue;
            int h=i==4?3:2;
            auto energy=[&](int j){return v.q[j]*v.q[j]+v.v[j]*v.v[j];};
            check(v.fret==0 && v.note.harmonic==h && v.contact<.001 &&
                  energy(h-1)>100*energy(0),"Touch did not isolate harmonic");
            ++bells;
        }
    }
    check(bells==3,"Missing touch harmonics");
}
static void tourPlayers() {
    sst::Engine e;
    check(e.controls.fretGrind==1,"Fret Grind startup");
    e.controls.fretGrind=0; // The tour's scripted bend fills still supply their own grind.
    e.controls.player=sst::minimalist;
    e.controls.mode=1;
    e.controls.amp=3;
    float l[128],r[128];
    bool heard[std::size(sst::playerNames)]{};
    int taps=0,hammers=0,returns=0,pulls=0,muted=0,bends=0,seen[6]{};
    int answers=0, pairs=0, punkStrokes=0, fusionNotes=0;
    int64_t pairAttack=-1;
    int fastNotes=0;
    double wide=1,gentle=1;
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
            if (a.note.fill!=sst::BendFill::none && a.live() && a.release<0) {
                if (a.serial!=seen[j]) ++answers;
                bool first=a.note.fill==sst::BendFill::wide;
                check(e.part==0 && a.note.key==(first?51:46) && j==(first?1:0),"Wrong Dead Stop bend");
                check(a.shiftNow>=0 && a.shiftNow<=1 && e.controls.fretGrind==0,"Bend overshoot or grind leaked");
                if (a.age>e.rate*.11 && a.grind.impulse>0) {
                    auto& low=first?wide:gentle;
                    low=std::min(low,a.shiftNow);
                }
            }
            if (a.serial==seen[j]) continue;
            seen[j]=a.serial;
            auto technique=e.hand.strings[j].technique;
            if (e.part==9) {
                // Bar 40 plays 32nds through beat three and holds beat four.
                double start=sst::tourSteps[39*16],at=(e.frame-a.age)/e.rate;
                if (at>=start-.001) {
                    double step=(sst::tourSteps[39*16+1]-start)/2;
                    check(std::abs(at-start-fastNotes*step)<.001,"Two hands double-time spacing");
                    ++fastNotes;
                }
                if (technique==sst::Technique::tap) {
                    check(a.note.key>=76,"Tapped the middle note instead of the long reach");
                    ++taps;
                }
                if (technique==sst::Technique::hammer) ++hammers;
                if (technique==sst::Technique::pull) ++returns;
            }
            if (e.part==5 && j>=3) {
                // Bass pickups use the A and D strings. Every upper voice
                // should arrive with its partner on the very same sample.
                auto at=e.frame-a.age;
                if (pairAttack<0) pairAttack=at;
                else {
                    check(pairAttack==at,"Double stop split into two attacks");
                    ++pairs;
                    pairAttack=-1;
                }
            }
            if (e.part==10) {
                ++fusionNotes;
                if (technique==sst::Technique::pull) ++pulls;
            }
            if (e.part==13) {
                check(!e.up,"Upstroke in All down");
                if (j==1) ++punkStrokes; // All three power chords use string A.
            }
            if (e.part==8 && a.palmPressure>.2) ++muted;
            if (e.part==12 && !e.hand.strings[j].single && e.hand.strings[j].bendHeight>0) ++bends;
        }
        for (int n=0;n<128;++n) check(std::abs(l[n])<1 && std::abs(r[n])<1,"Tour output");
    }
    check(answers==2 && std::abs(wide-.645)<.005 && std::abs(gentle-.842)<.005,
          "Dead Stop half-step answers lost their vibrato or fret contact");
    check(e.mapper.open[0]==33,"Tour changed low string tuning");
    for (bool used:heard) check(used,"Tour skipped a player");
    check(fastNotes==25 && taps==18 && hammers>=12 && returns>=36,"Two hands lost its connected runs");
    check(pairs==25 && pairAttack<0,"Double stops lost a pair");
    check(fusionNotes>=48 && pulls>=8,"Half light lost its legato runs");
    check(punkStrokes==62,"All down lost the double-time pulse");
    check(!e.dropped && muted>=30 && bends==4,"Tour technique coverage");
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
static void editorActivity() {
    sst::Engine e;
    float l[128],r[128];
    e.controls.player=sst::fingerpicker;
    e.controls.mode=1;
    e.midi(0x90,40,100);
    e.midi(0x90,52,100);
    e.midi(0x90,59,100);
    check(e.activity.input && !e.activity.audition,"Live input indicator");
    e.render(l,r,128);
    e.activity={};
    for(int i=0;i<240;++i) e.render(l,r,128);
    check(e.activity.stroke && !e.activity.input && !e.activity.audition,"Player strokes are not MIDI input");
    e.startTrack(0,-1,1);
    e.render(l,r,128);
    check(e.activity.audition && !e.activity.input,"Audition indicator");
    e.midi(0x91,62,80);
    check(e.activity.input && e.activity.audition,"Concurrent loop and note input");
    e.activity={};
    e.midi(0x91,62,0);
    e.midi(0xb0,1,70);
    check(!e.activity.input,"Releases and CCs must not light the input LED");
}
static void outputEffects() {
    for (double sr:{44100.,48000.,96000.}) {
        sst::Effects fx;
        fx.prepare(sr);
        const auto count=allocations;
        sst::FxSettings p;
        fx.set(p,120);
        double l=.12,r=-.27;
        fx.tick(l,r,true);
        check(l==.12 && r==-.27 && !fx.active(),"Off must bypass both pedals exactly");
        p.phasePreset=2;
        fx.set(p,120);
        double diff=0,width=0;
        for (int i=0;i<int(sr);++i) {
            if (i==int(sr/2)) { p.phasePreset=4; fx.set(p,120); }
            double x=.2*std::sin(6.283185307179586*440*i/sr);
            l=r=x;
            fx.tick(l,r,true);
            if (p.phasePreset==2) check(l==r,"Mono sweep changes stereo image");
            diff+=std::abs(x-l);
            width+=std::abs(l-r);
        }
        check(diff>sr*.01 && width>sr*.005,"Phaser sweep and stereo offset");
        p={};
        p.delayAmount=60;
        for (int mode=1;mode<=6;++mode) {
            fx.reset();
            p.delayPreset=mode;
            fx.set(p,120,true);
            const double beats[]={0,1./6,.5,.75,.75,2./3,1};
            int first=-1,second=-1;
            for (int i=0;i<sr*1.3;++i) {
                l=i==0?.2:0;r=0;
                fx.tick(l,r,!i);
                if (i>0 && std::abs(l)>.001 && first==-1) first=i;
                if (i>0 && std::abs(r)>.001 && second==-1) second=i;
                if (mode==3 && i) check(l==r,"Mono dotted echo");
            }
            check(std::abs(first-sr*.5*beats[mode])<2,"Synced first echo");
            if (mode==4) check(std::abs(second-sr*.75)<2,"Dotted ping-pong timing");
            if (mode==6) check(fx.active(),"Tape feedback tail");
        }
        // First quarter beat at 120, remaining half beat at 60.
        fx.reset();
        p.delayPreset=3;
        fx.set(p,120,true);
        int hit=-1;
        for(int i=0;i<sr;++i) {
            if (i==int(sr/8)) fx.set(p,60);
            l=r=i==0?.2:0;
            fx.tick(l,r,!i);
            if (i>0 && std::abs(l)>.001 && hit<0) hit=i;
        }
        check(std::abs(hit-sr*.625)<2,"Delay lost beat across tempo change");
        fx.reset();
        for(int i=0;i<sr;++i) {
            l=r=0;
            fx.tick(l,r,false);
            check(l==0 && r==0,"Old repeat after reset");
        }
        check(allocations==count,"Pedal allocation on audio thread");
    }
    sst::Effects fx;
    fx.prepare(48000);
    sst::Engine e;
    e.effects=&fx;
    e.controls.fx.delayPreset=3;
    float left[128],right[128];
    e.setClock(true,99,0,0,4);
    check(e.effectTempo()==99,"Delay host tempo");
    e.midi(0x90,60,100);
    e.render(left,right,128);
    check(fx.active(),"Missing engine effect");
    e.midi(0xb0,120,0);
    check(!fx.active(),"Mute all left a delay tail");
    e.startTrack(0,-1,1);
    e.setClock(true,99,0,0,4);
    check(e.effectTempo()==sst::tracks[0].bpm,"Delay ignores host for internal loops");
    e.startTrack(sst::tourIndex,15,2);
    e.frame=std::llround((e.track->duration-.1)*e.rate);
    check(e.effectTempo()>71 && e.effectTempo()<74,"Delay follows slowing tour");
}

int main() {
    outputEffects();
    editorActivity();
    static_assert(std::size(sst::sounds)==64);
    float l[512],r[512];
    sst::Engine e;
    sst::Space room;
    room.prepare(48000);
    auto initial=allocations;
    toneResponse();
    combo();
    grooveTiming();
    driverGrips();
    tourAccents();
    tourPlayers();
    pickupResponse();
    crosscutChecks();
    crosscutRotation();
    playerAuditions();
    fretLift();
    fingerVibrato();
    fretGrind();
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
    e.configure({sound("Cut Wire")});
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

    for (double rate:{44100.,48000.,96000.}) for (int i=0;i<sst::soundCount;++i) for (bool eco:{false,true}) {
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
