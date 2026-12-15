#pragma once
#include "Voice.h"
#include "Space.h"
#include <new>
#include <type_traits>

namespace sst {
struct Controls {
    int sound=0;
    bool economy=false, touch=false, mpe=false;
    double level=75, ring=0, position=0, feed=0, width=0, point=0, side=0;
};

struct Engine {
    // Reconstruct in existing storage. A temporary Engine otherwise reserves
    // about 39 KiB of stack even on blocks with no state restore (arm64).
    void resetInPlace() {
        static_assert(std::is_trivially_destructible_v<Engine>);
        ::new (static_cast<void*>(this)) Engine{};
    }
    double rate=48000, trim=1;
    Space* space=nullptr;
    Controls controls;
    const Track* track=nullptr;
    int cursor=0,part=-1, run=0, savedRoom=0;
    int64_t frame=0;
    double savedWet=0;
    Sound custom{},scene{};
    bool sceneBypass=false, sceneWhammy=true, sceneManual=false, sceneFirst=false;
    int customIndex=-1;
    bool whammy=true, bypassSide=false, manual=false;
    double memberRange=48;
    const Sound& selected() const {
        if (part>=0) return scene;
        return controls.sound==customIndex?custom:sounds[controls.sound];
    }
    int serial=0, dropped=0, lastCount=0;
    Mapper mapper;
    Voice voices[6];
    Plate plate;
    double wheels[17]{}, wheel=0, phase=0, elapsed=0, gain=.75;
    bool pedal=false, up=true, editorPitch=false, editorMod=false;
    int cue=0;
    struct Pending { Note note; int fret=0, wait=0; } pending[6];
    Note group[6];
    int size=0, wait=0, lead=-1;
    bool firstKey=false;
    double span=0, lastSpan=0;
    double gap=0, vibratoDepth=0;
    double shifts[6]{}, previousPan=0, previousWidth=0;
    Patch smoothed{};
    bool initialized=false, gainReady=false;
    bool spreadMods=false;
    void advance(int frames) {
        Patch target=patch(0);
        double slide=1-std::exp(-frames/(.023*rate));
        if (!initialized) {
            smoothed=target;
            initialized=true;
            spreadMods=false;
            for (auto& mod:selected().mods)
                if (mod.pattern) spreadMods=true;
        }
        previousPan=smoothed.pan;
        previousWidth=smoothed.width;
        // Match the browser's 23 ms control glide. Attack-only fields are
        // sampled directly at the scheduled contact instead.
        for (auto field:{&Patch::ring,&Patch::loss,&Patch::feed,&Patch::focus,
                         &Patch::stiffness,&Patch::intonation,&Patch::pressure,
                         &Patch::spacing,&Patch::swell,&Patch::build,&Patch::amount,
                         &Patch::point,&Patch::pan,&Patch::width,&Patch::sideModes,
                         &Patch::substance,&Patch::size,&Patch::thickness,&Patch::spread,
                         &Patch::coupling,&Patch::bodyMix}) {
            double& current=smoothed.*field;
            current+=(target.*field-current)*slide;
        }
        smoothed.volume=target.volume;
        if (!gainReady) {
            gain=target.volume*.01;
            gainReady=true;
        }
    }

    void patchChanging(const Patch& next) {
        if (selected().patch.gather!=next.gather) {
            size=wait=lastCount=0;
            lead=-1;
            for (auto& event:pending) event={};
        }
        if (next.damping==2)
            for (auto& event:pending) if (!event.fret) event={};
        for (auto& a:voices) if (a.live()) {
            if (next.damping==2 && !a.fret) a.off();
            a.updateTiming(next,rate);
        }
        if (selected().patch.body!=next.body) plate={};
    }
    void setSpace(int room,double amount) {
        if (!space) return;
        bool silent=true;
        for (auto& a:voices) if (a.live()) silent=false;
        for (auto& b:plate.banks) if (b.live) silent=false;
        space->set(room,amount,silent);
    }
    void silence() {
        for (auto& a:voices) a={};
        for (auto& e:pending) e={};
        plate={};
        if (space) space->reset();
        size=wait=0;
        lead=-1;
        pedal=false;
    }
    void stopTrack() {
        if (part>=0) {
            if (space) space->set(savedRoom,savedWet);
            part=-1;
            trim=1;
            initialized=false;
        }
        track=nullptr;
    }
    void startTrack(int index,int section,int generation) {
        stopTrack();
        silence();
        up=true;
        run=generation;
        track=&tracks[index];
        cursor=section<0?0:sections[section];
        frame=section<0?0:std::llround(track->events[cursor].time*rate);
        if (space) { savedRoom=space->next; savedWet=space->amount; }
    }
    void startGuide(int chapter,double seconds) {
        startTrack(10+chapter,-1,-1);
        double seek=std::min(seconds,track->duration-.001);
        // Seek directly to the scene. Re-trigger held notes at this point
        // instead of simulating several seconds inside a single callback.
        for (int i=0;i<track->length && track->events[i].time<=seek;++i)
            if (track->events[i].part>=0) cursor=i;
        frame=std::llround(seek*rate);
    }
    // Compiled score timestamps are converted once per boundary. UI timers
    // only observe transport, so painting cannot delay the next attack.
    int schedule(int frames,bool cueOnly=false) {
        if (!track) return frames;
        int64_t end=std::llround(track->duration*rate);
        if (frame>=end) {
            if (part>=0) { stopTrack(); silence(); return frames; }
            frame=cursor=0;
            up=true;
        }
        while (cursor<track->length) {
            auto& event=track->events[cursor];
            // A final note-off one source tick before the loop boundary
            // can round to the first sample of the next pass.
            int64_t at=std::min<int64_t>(end-1,std::llround(event.time*rate));
            if (at>frame) return int(std::min<int64_t>(frames,at-frame));
            ++cursor;
            if (event.part>=0) {
                if (event.part>=16) {
                    silence();
                    mapper={};
                    elapsed=0;
                }
                auto& cueData=cues[event.part];
                patchChanging(cueData.sound.patch);
                part=event.part;
                scene=cueData.sound;
                sceneWhammy=true;
                sceneManual=sceneFirst=sceneBypass=false;
                trim=cueData.trim;
                setSpace(cueData.room,cueData.wet);
                initialized=false;
                up=true;
                if (cueOnly) return frames; // Leave simultaneous attacks for render().
            } else if (!event.velocity) off(event.key,event.id);
            else {
                on({event.key,event.id,event.velocity,event.pin});
                if (event.last) { wait=0; flush(); }
            }
        }
        return int(std::min<int64_t>(frames,end-frame));
    }
    void configure(Controls next) {
        if (controls.sound!=next.sound) {
            silence();
            initialized=false;
            if (next.sound!=customIndex) {
                customIndex=-1;
                manual=false;
                firstKey=false;
                whammy=true;
                bypassSide=false;
            }
            elapsed=0;
            up=true;
        }
        if (controls.mpe!=next.mpe) {
            for (auto& bend:wheels) bend=0;
            wheel=0;
        }
        controls=next;
    }
    Patch patch(int i) const {
        auto& sound=selected();
        Patch p=sound.patch;
        p.volume=controls.level*trim;
        p.ring=std::clamp(p.ring+controls.ring,0.,100.);
        p.feed=std::clamp(p.feed+controls.feed,0.,100.);
        p.width=std::clamp(p.width+controls.width,0.,100.);
        p.sideModes=std::clamp(p.sideModes+controls.side,0.,200.);
        p.position=std::clamp(p.position+controls.position,3.,48.);
        p.point=std::clamp(p.point+controls.point,2.,98.);
        constexpr double mix[]={-1,1,-.6,.6,-.2,.2};
        for (auto& m:sound.mods) {
            if (!m.key) break;
            double wave=m.pattern==0?std::sin(2*pi*m.speed*elapsed):
                        m.pattern==3?mix[i]:(i*.4-1)*(m.pattern==1?1:-1);
            double& value=p.*m.key;
            double extent=m.key==&Patch::volume?std::min(value,50.):(m.high-m.low)*.5;
            value=std::clamp(value+extent*m.depth*.01*wave,m.low,m.high);
        }
        if (part>=0?sceneBypass:bypassSide) p.sideModes=0;
        return p;
    }
    void on(Note n) {
        if (n.key<28 || n.key>88 || size+(lead>=0)>=6) { ++dropped; return; }
        if (!size && lead<0) {
            span=0;
            wait=int(std::round(selected().patch.gather*rate*.001));
            gap=patch(0).gap;
            if (n.channel<100000 && n.pin>=0) wait=0;
            if ((part>=0?sceneFirst:firstKey) && wait && n.channel<100000) {
                int remaining=wait;
                wait=0;
                group[size++]=n;
                auto before=serial;
                flush();
                if (before==serial) return;
                for (int i=0;i<6;++i) if (voices[i].live() && voices[i].serial==serial) lead=i;
                wait=remaining;
                return;
            }
        } else if (wait) span=selected().patch.gather-wait*1000/rate;
        group[size++]=n;
    }
    void flush() {
        if (wait) return;
        if (!size) { lead=-1; return; }
        Grip held;
        for (int i=0;i<6;++i)
            held[i]=pending[i].wait?pending[i].fret:voices[i].live() && voices[i].release<0?voices[i].fret:-1;
        auto strings=mapper.assign(group,size,held,selected().patch.damping==2,lead);
        lastCount=size+(lead>=0);
        lastSpan=span;
        auto p=patch(0);
        if (lead<0) {
            up=cue?cue==2:p.stroke?p.stroke==2:!up;
            cue=0;
        }
        int rank=0;
        for (int k=0;k<6;++k) {
            int i=up?5-k:k;
            for (int j=0;j<size;++j) if (strings[j]==i) {
                Note n=group[j];
                bool reverse=p.gather || p.stroke ? up : up!=bool(j%2);
                n.velocity*=1+(reverse?1:-1)*p.balance/200;
                int delay=p.gather?int(std::round(rank*gap*.001*rate)):0;
                if (lead>=0) delay+=int(std::round(std::max(0.,gap-p.gather)*.001*rate));
                ++rank;
                int fret=n.key-mapper.open[i];
                pending[i]={n,fret,delay};
                if (!delay) voices[i].strike(n,fret,patch(i),selected(),controls.economy,rate,++serial);
            }
        }
        dropped+=size-rank;
        if (!p.gather && !p.stroke && size%2==0) up=!up;
        size=0;
        lead=-1;
    }
    void off(int key,int ch) {
        for (int j=0;j<size;) {
            if (group[j].matches(key,ch)) {
                --size;
                for (int k=j;k<size;++k) group[k]=group[k+1];
            } else ++j;
        }
        if (!size && lead<0) wait=0;
        for (auto& e:pending) if (e.note.matches(key,ch)) e={};
        for (auto& a:voices) if (a.live() && a.note.matches(key,ch)) {
            if (pedal && ch<=16) a.sustained=true;
            else a.off();
        }
    }
    void midi(int status,int key,int value) {
        int ch=1+(status&15), kind=status>>4;
        if (kind==9 && value) on({key,ch,value/127.});
        else if (kind==8 || kind==9) off(key,ch);
        else if (kind==14) {
            int raw=value*128+key-8192;
            int channel=controls.mpe && ch>1?ch:0;
            if (!channel) editorPitch=false;
            wheels[channel]=raw/(raw<0?8192.:8191.);
        } else if (kind==11) {
            if (key==1 && (!controls.mpe || ch==1)) { wheel=value/127.; editorMod=false; }
            if (key==20 && value) cue=value<64?1:2;
            if (key==120 || key==123) { stopTrack(); silence(); cue=0; }
            if (key==121 && controls.mpe && ch>1) { wheels[ch]=0; return; }
            if (key==121) {
                wheel=0;
                for (auto& b:wheels) b=0;
            }
            if (key==64 || key==121) {
                pedal=key==64 && value>=64;
                if (!pedal) for (auto& a:voices) if (a.sustained) a.off();
            }
        }
    }
    void render(float* l,float* r,int length) {
        while (length>0) {
            int frames=schedule(std::min(length,128));
            flush();
            if (wait) frames=std::min(frames,wait);
            int active[6], count=0;
            for (int i=0;i<6;++i) {
                if (pending[i].wait) frames=std::min(frames,pending[i].wait);
                auto& a=voices[i];
                if (!a.live()) continue;
                active[count++]=i;
                double mode=selected().patch.damper;
                if (!mode) continue;
                if (a.age<a.start) frames=std::min(frames,int(a.start-a.age));
                else if (mode==2 && a.age<a.end) frames=std::min(frames,int(a.end-a.age));
            }
            bool signal=count || plate.active();
            bool tail=space && space->tail;
            if (signal || tail || wait || !initialized || controls.level*trim!=smoothed.volume) advance(frames);
            if (signal || tail) process(l,r,frames,active,count,signal);
            else {
                std::fill_n(l,frames,0.f);
                std::fill_n(r,frames,0.f);
                gain+=(smoothed.volume*.01-gain)*(1-std::exp(-frames/(.01*rate)));
            }
            l+=frames; r+=frames; length-=frames;
            elapsed+=frames/rate;
            if (track) frame+=frames;
            if (wait) wait-=frames;
            for (int i=0;i<6;++i) {
                auto& e=pending[i];
                if (e.wait && !(e.wait-=frames))
                    voices[i].strike(e.note,e.fret,patch(i),selected(),controls.economy,rate,++serial);
            }
        }
    }
    void process(float* l,float* r,int frames,const int* active,int count,bool signal) {
        const Patch& p=smoothed;
        plate.prepare(p,rate);
        phase+=frames*p.vibRate/rate;
        phase-=std::floor(phase);
        double glide=1-std::exp(-frames/(.008*rate));
        vibratoDepth+=(wheel*p.vibDepth*.01-vibratoDepth)*glide;
        double vibrato=vibratoDepth*std::sin(2*pi*phase);
        double dl[6],dr[6];
        double bar=(part>=0?sceneWhammy:whammy)?wheels[0]*(wheels[0]<0?p.bendDown:p.bendUp):0;
        constexpr double spread[]={-.055,-.030,-.010,.015,.035,.055};
        for (int j=0;j<count;++j) {
            int i=active[j];
            auto& a=voices[i];
            if (a.release<0) a.bend=controls.mpe && a.note.channel>1 && a.note.channel<=16?wheels[a.note.channel]*memberRange:0;
            double target=bar*(1+spread[i]*p.bendSpread*.01)+a.bend;
            shifts[i]+=(target-shifts[i])*(a.age?glide:1.);
            double shift=shifts[i]+vibrato;
            Patch local=p;
            if (spreadMods) {
                Patch values=patch(i);
                for (auto& m:selected().mods) {
                    if (!m.key) break;
                    if (m.pattern) local.*m.key=values.*m.key;
                }
            }
            a.prepare(i,local,rate,frames,std::clamp(shift,-48.,48.),controls.touch || (part>=0?sceneManual:manual));
            double mid=previousPan*.01;
            double pan=mid+(i*.4-1)*previousWidth*.01*(1-std::abs(mid));
            double left=std::sqrt(std::max(0.,1-pan)), right=std::sqrt(std::max(0.,1+pan));
            dl[i]=(a.left-left)/frames;
            dr[i]=(a.right-right)/frames;
            a.left=left;
            a.right=right;
        }
        double wet=plate.count?p.bodyMix*.01:0, dry=std::sqrt(1-wet);
        double bl=std::sqrt(wet*(1-p.pan*.01)),br=std::sqrt(wet*(1+p.pan*.01));
        double step=(p.volume*.01-gain)*(1-std::exp(-frames/(.01*rate)))/frames;
        bool roomActive=space && space->room;
        for (int n=0;n<frames;++n) {
            double x=0,y=0;
            for (int j=0;j<count;++j) {
                int i=active[j];
                auto& a=voices[i];
                double z=a.tick();
                if (plate.count && !a.stopped) plate.exchange(i,a.q);
                a.left+=dl[i];
                a.right+=dr[i];
                x+=z*a.left; y+=z*a.right;
            }
            if (plate.count) {
                double body=plate.tick();
                x=x*dry+body*bl; y=y*dry+body*br;
            }
            if (roomActive) {
                space->tick(x,y,signal);
                // The browser starts the new room on the next render slice.
                roomActive=space->tail!=0;
            }
            gain+=step;
            l[n]=float(.94*std::tanh(1.2*x)*gain);
            r[n]=float(.94*std::tanh(1.2*y)*gain);
        }
        for (int j=0;j<count;++j) {
            auto& a=voices[active[j]];
            if (a.release>=0 && (a.release+=frames)>=rate*(p.damping || a.stopped?.12:.32)) a.modes=0;
        }
    }
};
}
