#pragma once
#include "Voice.h"
#include "Player.h"
#include "Space.h"
#include "Tone.h"
#include "Amp.h"
#include "Effects.h"
#include "TourClick.h"
#include <new>
#include <type_traits>

namespace sst {
struct Controls {
    int sound=0;
    bool economy=false, touch=false, mpe=false;
    double level=75, ring=0, position=0, feed=0, width=0, point=0, side=0;
    Player player=asWritten;
    double palm=0, fretLift=0;
    int mode=0;
    double attackContact=1, tone=5;
    int pickup=0;
    double amp=0;
    FxSettings fx{};
    double fretGrind=1, groove=1;
};

struct Engine {
    // Reconstruct in existing storage. A temporary Engine otherwise reserves
    // tens of KiB of stack even on blocks with no state restore (arm64).
    void resetInPlace() {
        static_assert(std::is_trivially_destructible_v<Engine>);
        ::new (static_cast<void*>(this)) Engine{};
    }
    double rate=48000, trim=1;
    Space* space=nullptr;
    Effects* effects=nullptr;
    bool previousSignal=false;
    Controls controls;
    TourClick tourClick;
    double tourGroove=.5;
    const Track* track=nullptr;
    int cursor=0,part=-1, run=0, savedRoom=0;
    int64_t frame=0;
    double savedWet=0;
    Sound custom{},scene{};
    bool sceneBypass=false, sceneWhammy=true, sceneManual=false;
    int customIndex=-1;
    bool whammy=true, bypassSide=false, manual=false;
    double memberRange=48;
    const Sound& selected() const {
        if (part>=0) return scene;
        return controls.sound==customIndex?custom:sounds[controls.sound];
    }
    int serial=0, dropped=0, lastCount=0;
    // Collect attacks between display frames, even for notes that finish
    // before the next frame. A held input can produce many player strokes.
    struct Activity { bool input=false, audition=false, stroke=false; } activity;
    Mapper mapper,savedMapper;
    Performance hand;
    bool playerGroup=false, freshInput=false;
    Voice voices[6];
    Plate plate;
    Tone tone;
    Amp amp;
    double wheels[17]{}, wheel=0, elapsed=0, gain=.75;
    bool pedal=false, up=true, editorPitch=false, editorMod=false;
    int cue=0, lastString=-1;
    struct Pending { Note note; int fret=0, wait=0; } pending[6];
    Note group[6];
    int size=0, wait=0, lead=-1;
    double span=0, lastSpan=0;
    double gap=0;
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
        if (next.damping==2) {
            for (auto& event:pending) if (!event.fret) event={};
            for (auto& s:hand.strings) if (!s.fret) s={};
        }
        for (auto& a:voices) if (a.live()) {
            if (next.damping==2 && !a.fret) a.off();
            a.updateTiming(next,rate);
        }
        if (selected().patch.body!=next.body) plate={};
    }
    void setSpace(int room,double amount) {
        if (!space) return;
        bool silent=!effects || !effects->active();
        for (auto& a:voices) if (a.live()) silent=false;
        for (auto& b:plate.banks) if (b.live) silent=false;
        space->set(room,amount,silent);
    }
    void silence() {
        activity={};
        freshInput=false;
        lastString=-1;
        hand.clearGrip();
        hand.lastSingle=-1;
        hand.previousBeat=hand.lastCross=-100;
        for (auto& s:hand.strings) s={};
        playerGroup=false;
        for (auto& a:voices) a={};
        for (auto& e:pending) e={};
        plate={};
        tone={}; amp={};
        if (space) space->reset();
        if (effects) effects->reset();
        previousSignal=false;
        size=wait=0;
        lead=-1;
        pedal=false;
    }
    bool touring() const { return track==&tracks[tourIndex]; }
    // Loops and the tour carry a beat clock. Guide chapters are timed in
    // seconds. An optional featured player only supplies a loop's default.
    bool playerLoop() const { return track && track->bpm>0; }
    Player performer() const {
        if (touring()) return part>=0?Player(cues[part].player):asWritten;
        return playerLoop() && controls.player==asWritten ? Player(track->player) : controls.player;
    }
    int performanceMode() const {
        if (touring()) return part>=0?cues[part].mode:0;
        return playerLoop() && controls.player==asWritten ? track->mode : controls.mode;
    }
    double grooveAmount() const {
        return touring() && part>=0 ? tourGroove*cues[part].groove : controls.groove;
    }
    void retimeStroke() {
        // Keep any strum in flight intact. Only move the next subdivision.
        if (hand.rhythm)
            hand.next=hand.pocket(performer(),hand.origin+.25*hand.step,performanceMode(),grooveAmount());
    }
    void tourOptions(bool click,double groove) {
        tourClick.enabled=click;
        if (tourGroove==groove) return;
        tourGroove=groove;
        if (touring()) retimeStroke();
    }
    // Drop pending contacts at a wrap. Preserve just the crossing phase
    // and elapsed beats since its last pick, never stale notes or gates.
    void resetHand(double newBeat,bool wrap) {
        int pulse=hand.crossStep;
        double sincePick=hand.beat-hand.lastCross;
        hand={};
        if (wrap && performer()==architect && performanceMode()==0) {
            hand.crossStep=pulse;
            hand.lastCross=newBeat-sincePick;
        }
    }
    void loopClock(bool wrap=false) {
        resetHand(0,wrap);
        hand.bpm=track->bpm;
        hand.running=hand.synced=true;
    }
    void stopTrack() {
        if (touring()) mapper=savedMapper;
        if (playerLoop()) hand={};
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
        lastString=-1;
        up=true;
        run=generation;
        track=&tracks[index];
        if (touring()) { savedMapper=mapper; tourClick.seek(section); }
        if (playerLoop()) loopClock();
        cursor=section<0?0:sections[section];
        frame=section<0?0:std::llround(track->events[cursor].time*rate);
        if (space) { savedRoom=space->next; savedWet=space->amount; }
    }
    void startGuide(int chapter,double seconds) {
        startTrack(tourIndex+1+chapter,-1,-1);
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
            if (playerLoop()) loopClock(true);
            lastString=-1;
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
                if (touring()) {
                    // Each four-bar handoff starts on beat one. Only the
                    // written coda slows down, after the last player exits.
                    loopClock();
                    mapper={};
                }
                scene=cueData.sound;
                sceneWhammy=true;
                sceneManual=sceneBypass=false;
                trim=cueData.trim;
                setSpace(cueData.room,cueData.wet);
                initialized=false;
                lastString=-1;
                up=true;
                if (cueOnly) return frames; // Leave simultaneous attacks for render().
            } else if (!event.velocity) off(event.key,event.id);
            else {
                on({event.key,event.id,event.velocity,event.pin,BendFill(event.bend),event.harmonic});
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
                whammy=true;
                bypassSide=false;
            }
            elapsed=0;
            lastString=-1;
            up=true;
        }
        if (controls.mpe!=next.mpe) {
            for (auto& bend:wheels) bend=0;
            wheel=0;
        }
        if (!touring() && (next.player!=controls.player || next.mode!=controls.mode)) {
            hand.lastSingle=-1;
            hand.previousBeat=hand.lastCross=-100;
            if (playerLoop() && !track->player) {
                // Keep the written grip while bypassed so a new player can
                // join a held chord on the next subdivision without a restart.
                if (next.player==asWritten) hand.rhythm=false;
                else if (controls.player==asWritten) {
                    for (const auto& s:hand.strings) if (s.inGrip) {
                        hand.beginGrip();
                        hand.step=1+int(std::floor((hand.beat-hand.origin)*4));
                        hand.next=hand.pocket(next.player,hand.origin+.25*hand.step,next.mode,next.groove);
                        hand.rhythm=true;
                        break;
                    }
                }
            } else if (!playerLoop() && next.player==asWritten) hand.clearGrip();
        }
        const bool retime=!touring() && next.groove!=controls.groove;
        controls=next;
        if (retime) retimeStroke();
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
        if (!track || playerLoop()) hand.colour(p,performer(),performanceMode());
        if (part>=0?sceneBypass:bypassSide) p.sideModes=0;
        return p;
    }
    void setClock(bool running,double bpm,double beat,double bar,double length,bool wrap=false) {
        auto& h=hand;
        bool fresh=freshInput;
        freshInput=false;
        if (playerLoop()) return; // The internal score owns its tempo and phase.
        bool sync=running && std::isfinite(beat) && bpm>0 && std::isfinite(bpm);
        // A host may deliver the downbeat in the callback before the play
        // flag or PPQ becomes valid. Adopt only that callback's new input.
        bool starting=fresh && !wrap && running && !h.synced && (!h.running || sync);
        // A seek, loop wrap or stop invalidates future contacts. Release
        // only strings owned by the interpreter, preserving the room tail.
        if (!starting && (wrap || h.running!=running || h.synced!=sync || (sync && std::abs(beat-h.beat)>.025))) {
            for (int i=0;i<6;++i)
                if (h.strings[i].owner && h.strings[i].owner==voices[i].serial)
                    voices[i].off();
            lastString=-1;
            resetHand(beat,wrap && sync && h.synced);
        }
        h.running=running;
        h.synced=sync;
        double priorBpm=h.bpm;
        if (bpm>0 && std::isfinite(bpm)) h.bpm=std::clamp(bpm,1.,1000.);
        h.bar=std::isfinite(bar)?bar:0;
        h.barLength=length>0?length:4;
        if (starting && sync) {
            // Translate from the free-running clock without replaying the
            // first stroke. Keep elapsed time even if the BPM just arrived.
            auto translate=[&](double t) { return beat+(t-h.beat)*h.bpm/priorBpm; };
            if (h.rhythm) {
                h.origin=translate(h.origin);
                h.next=h.pocket(performer(),h.origin+.25*h.step,performanceMode(),grooveAmount());
            }
            if (h.previousKey>=0) h.previousBeat=translate(h.previousBeat);
            h.lastCross=translate(h.lastCross);
            for (auto& s:h.strings) {
                if (s.single) s.singleStart=translate(s.singleStart);
                if (s.queued) s.attack=translate(s.attack);
                if (s.gated) s.release=translate(s.release);
            }
        }
        if (sync) h.beat=beat;
    }
    // Resolve direction only once the mapper has chosen physical strings.
    void pick(const Grip& strings,int mode) {
        int low=6, high=-1;
        for (int j=0;j<size;++j) if (strings[j]>=0) {
            low=std::min(low,strings[j]);
            high=std::max(high,strings[j]);
        }
        if (lead<0) {
            if (cue) up=cue==2;
            else if (mode==3) {
                if (low>lastString) up=false;
                else if (high<lastString) up=true;
                else up=!up;
            } else up=mode?mode==2:!up;
            cue=0;
        }
        if (high>=0) lastString=up?low:high;
    }
    Technique connection(const Grip& held,Fingering& bias) const {
        int i=hand.lastSingle;
        if (i<0 || size!=1 || cue || pedal || lead>=0) return Technique::pick;
        const auto& a=voices[i];
        const auto& prev=hand.strings[i];
        // Internal score IDs match releases uniquely, even on the same string.
        bool sameLine=a.note.channel==group[0].channel ||
                      (playerLoop() && a.note.channel>=100000 && group[0].channel>=100000);
        if (!sameLine || !prev.single || prev.owner!=a.serial || !a.live() || a.stopped || prev.queued ||
            a.release<0 || a.release>rate*.028 ||
            a.note.key!=mapper.open[i]+a.fret) return Technique::pick;
        for (int occupied:held) if (occupied>=0) return Technique::pick;
        const bool tapped=prev.technique==Technique::tap;
        // Taps move the other hand. Slides move the fretting hand itself.
        bias.position=prev.technique==Technique::slide?a.fret:hand.anchor;
        bias.string=i;
        int target=mapper.continuation(group[0],i,selected().patch.damping==2);
        if (target<0) return Technique::pick;
        auto technique=hand.transition(performer(),performanceMode(),a.fret,target,
                                       hand.beat-prev.singleStart,tapped);
        // A tapped return belongs on the same string. For an ordinary
        // descent below the hand, compare a pull with crossing a string.
        if (technique==Technique::pull && !tapped && target<bias.position && i>0) {
            int lower=mapper.continuation(group[0],i-1,selected().patch.damping==2);
            if (lower>=0 && bias.travel(i-1,lower)<bias.travel(i,target))
                return Technique::pick;
        }
        return technique;
    }
    void interpret(const Grip& strings,Technique technique) {
        auto& h=hand;
        auto p=performer();
        h.clearGrip();
        int count=0;
        for (int j=0;j<size;++j) count+=strings[j]>=0;
        if (count && !track && group[0].channel<=16) freshInput=true;
        dropped+=size-count;
        bool chord=count>=2;
        auto patchSettings=patch(0);
        int direction=int(patchSettings.stroke);
        if (!direction && chord) direction=1;
        if (!direction && (p==romantic || p==minimalist)) direction=3;
        int mode=performanceMode();
        if (p==driver && mode==2 && !patchSettings.stroke) direction=1;
        if (technique==Technique::pick) pick(strings,direction);
        double at=h.pocket(p,h.beat,mode,grooveAmount());
        h.lastSingle=-1;
        for (int j=0;j<size;++j) {
            int i=strings[j];
            if (i<0) continue;
            pending[i]={};
            auto& s=h.strings[i];
            // A thin stroke may not touch every newly reserved string.
            if (s.owner && s.owner==voices[i].serial && voices[i].live()) voices[i].off();
            s={};
            s.source=group[j];
            s.fret=s.source.key-mapper.open[i];
            s.inGrip=chord;
            if (chord) continue;
            bool bass=s.source.key+12*selected().patch.octave<51;
            s.single=s.queued=true;
            s.singleStart=h.beat;
            s.attack=at;
            h.lastSingle=i;
            s.mode=mode;
            s.technique=technique;
            if (technique==Technique::pick) h.anchor=s.fret;
            double balance=technique==Technique::pick?patchSettings.balance/200:0;
            bool repeated=h.previousKey==s.source.key && h.beat-h.previousBeat<=1.25;
            s.force=s.source.velocity*h.accent(p,s.source.key,bass,mode)*(1+(up?balance:-balance));
            s.palm=Performance::palmFor(p,bass,h.alternate,repeated,mode);
            if (!bass || technique==Technique::slide) s.expression=p;
            if (technique==Technique::slide)
                s.slideFrom=voices[i].fret-s.fret+voices[i].shiftNow;
            if (p==architect && mode==1 && !bass && s.fret>0)
                s.bendHeight=s.source.velocity>=.85?2.:1.;
            s.gate=h.singleGate(p,mode,bass);
            if (s.source.fill!=BendFill::none) {
                s.gate=s.palm=0;
                s.technique=Technique::pick;
                s.expression=asWritten;
            }
        }
        if (chord) {
            h.origin=h.beat;
            h.beginGrip();
            h.rhythm=true;
            h.step=1;
            h.next=h.pocket(p,h.origin+.25,mode,grooveAmount());
            lastString=h.stroke(p,mode,0,at,up);
        }
        size=0;
        lead=-1;
    }
    int playHand(int frames) {
        auto& h=hand;
        double perBeat=rate*60/h.bpm;
        double now=h.beat+.5/perBeat;
        auto limit=[&](double at) {
            if (at>now && at<h.beat+frames/perBeat)
                frames=std::min(frames,std::max(1,int(std::round((at-h.beat)*perBeat))));
        };
        // Round generated repeats up to the next sample. Rounding both
        // the original onset and a relative interval to nearest can fire
        // a repeat one sample before the matching grid-aligned note-off.
        // Leave exact boundaries and the incoming attack untouched.
        const double roundUp=(.5-1e-5)/perBeat;
        if (h.rhythm && h.next+roundUp<=now) {
            int step=h.step%8;
            bool reverse=step==2 || step==3 || step==6 || step==7;
            int last=h.stroke(performer(),performanceMode(),step,h.next,reverse);
            if (last>=0) { lastString=last; up=reverse; }
            h.next=h.pocket(performer(),h.origin+.25*++h.step,performanceMode(),grooveAmount());
        }
        if (h.rhythm) limit(h.next+roundUp);
        for (int i=0;i<6;++i) {
            auto& s=h.strings[i];
            auto& a=voices[i];
            if (s.gated && s.release<=now) {
                if (s.owner==a.serial) a.off();
                s.gated=false;
            }
            if (s.queued && s.attack<=now) {
                Note n=s.source;
                activity.stroke=true;
                if (n.channel>=100000) activity.audition=true;
                n.velocity=s.force;
                s.queued=false;
                s.owner=++serial;
                a.strike(n,s.fret,patch(i),selected(),controls.economy,rate,serial,s.palm,s.technique);
                s.gated=s.gate>0;
                s.release=s.attack+s.gate;
            }
            if (s.queued) limit(s.attack);
            if (s.gated) limit(s.release);
        }
        return frames;
    }
    void on(Note n) {
        // The score compiler reserves IDs from 100000 for internal events.
        if (n.channel>=100000) activity.audition=true;
        else activity.input=true;
        if (n.key<28 || n.key>88 || size+(lead>=0)>=6) { ++dropped; return; }
        bool interpreted=performer()!=asWritten && ((!track && n.channel<=16) || (playerLoop() && n.channel>=100000));
        if ((size || lead>=0) && interpreted!=playerGroup) { wait=0; flush(); }
        if (!size && lead<0) {
            playerGroup=interpreted;
            span=0;
            wait=int(std::round(selected().patch.gather*rate*.001));
            gap=patch(0).gap;
            if (interpreted || (n.channel<100000 && n.pin>=0)) wait=0;
            if (selected().firstKey && wait && n.channel<100000) {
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
        for (int i=0;i<6;++i) {
            const auto& s=hand.strings[i];
            if ((hand.rhythm && s.inGrip) || s.queued) held[i]=s.fret;
            else if (pending[i].wait) held[i]=pending[i].fret;
            else held[i]=voices[i].live() && voices[i].release<0?voices[i].fret:-1;
        }
        auto bias=playerGroup?hand.fingering(performer(),performanceMode()):Fingering{};
        auto technique=playerGroup?connection(held,bias):Technique::pick;
        Grip strings{};
        if (technique!=Technique::pick) strings[0]=hand.lastSingle;
        else {
            // Start tapping figures near fifth position, leaving space for
            // both lower pull-offs and the reach of the tapping hand.
            if (playerGroup && performer()==tapper && size==1 && group[0].pin<0 &&
                !bias.position && (hand.lastSingle<0 || hand.beat-hand.previousBeat>1.25) &&
                std::all_of(held.begin(),held.end(),[](int f){return f<0;}))
                bias.position=5;
            strings=mapper.assign(group,size,held,selected().patch.damping==2,lead,bias);
        }
        lastCount=size+(lead>=0);
        lastSpan=span;
        if (playerGroup) {
            playerGroup=false;
            interpret(strings,technique);
            return;
        }
        auto p=patch(0);
        pick(strings,int(p.stroke));
        const bool writtenLoop=playerLoop() && !touring() && group[0].channel>=100000;
        if (writtenLoop) {
            hand.clearGrip();
            hand.origin=hand.beat;
        }
        int rank=0;
        for (int k=0;k<6;++k) {
            int i=up?5-k:k;
            for (int j=0;j<size;++j) if (strings[j]==i) {
                hand.strings[i]={};
                Note n=group[j];
                if (writtenLoop && size>1) {
                    auto& s=hand.strings[i];
                    s.source=n;
                    s.fret=n.key-mapper.open[i];
                    s.inGrip=true;
                }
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
        for (auto& s:hand.strings) if (s.source.matches(key,ch)) {
            // A short written note can end before its displaced attack.
            // Retain that note's length but cancel unplayed chord strokes.
            if (s.queued && s.single) {
                double duration=std::max(hand.beat-s.singleStart,hand.bpm/(60*rate));
                s.gate=s.gate?std::min(s.gate,duration):duration;
            } else s.inGrip=s.queued=s.gated=false;
        }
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
    double effectTempo() const {
        if (!touring()) return playerLoop()?track->bpm:hand.bpm;
        // The score compiler uses a separate tempo for each sixteenth.
        auto end=std::upper_bound(std::begin(tourSteps)+1,std::end(tourSteps)-1,frame/rate);
        return 15./(*end-end[-1]);
    }
    void render(float* l,float* r,int length) {
        while (length>0) {
            int frames=schedule(std::min(length,128));
            flush();
            frames=playHand(frames);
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
            bool tail=(space && space->tail) || (effects && effects->active());
            if (effects && (signal || tail))
                effects->set(part>=0?scene.fx:controls.fx,effectTempo(),signal && !previousSignal && !tail);
            previousSignal=signal;
            if (signal || tail || wait || !initialized || controls.level*trim!=smoothed.volume) advance(frames);
            if (signal || tail) process(l,r,frames,active,count,signal);
            else {
                tone={}; amp={};
                std::fill_n(l,frames,0.f);
                std::fill_n(r,frames,0.f);
                gain+=(smoothed.volume*.01-gain)*(1-std::exp(-frames/(.01*rate)));
            }
            if (touring()) tourClick.render(l,r,frames,frame,rate,controls.level);
            l+=frames; r+=frames; length-=frames;
            elapsed+=frames/rate;
            hand.beat+=frames*hand.bpm/(60*rate);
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
        double glide=1-std::exp(-frames/(.008*rate));
        // Switchback uses disposable section settings. Do not write them
        // into the host or the user's A/B slots while auditioning.
        int pickup=part>=0?scene.pickup:controls.pickup;
        double palm=part>=0?scene.palmMute*.01:controls.palm;
        double attack=part>=0?scene.contactSounds*.5:controls.attackContact;
        double lift=part>=0?scene.contactSounds*.25:controls.fretLift;
        double dl[6],dr[6];
        double bar=(part>=0?sceneWhammy:whammy)?wheels[0]*(wheels[0]<0?p.bendDown:p.bendUp):0;
        constexpr double spread[]={-.055,-.030,-.010,.015,.035,.055};
        for (int j=0;j<count;++j) {
            int i=active[j];
            auto& a=voices[i];
            if (a.release<0) a.bend=controls.mpe && a.note.channel>1 && a.note.channel<=16?wheels[a.note.channel]*memberRange:0;
            double target=bar*(1+spread[i]*p.bendSpread*.01)+a.bend;
            shifts[i]+=(target-shifts[i])*(a.age?glide:1.);
            const auto& intent=hand.strings[i];
            bool automatic=intent.owner==a.serial && intent.expression!=asWritten && !bar && !a.bend;
            double age=a.age/rate;
            double motion=automatic?Performance::motion(intent,age):0.;
            const bool fill=a.note.fill!=BendFill::none && a.fret>0;
            if (fill) {
                automatic=true;
                motion=Performance::fillBend(a.note.fill,(a.age-std::max(0,a.release))*1000./rate);
            }
            double finger=intent.slideFrom?0.:motion;
            // A wheel changes the vibrato on a held bend, never its destination.
            // Use the smoothed distance to the fret to limit shallow releases.
            double held=finger+(target>0?std::max(0.,shifts[i]):0.);
            FingerVibrato::Shape shape;
            auto source=FingerVibrato::idle;
            if (!fill && a.release<0 && !a.sustained) {
                if (wheel>0) {
                    source=FingerVibrato::wheel;
                    shape={p.vibRate,wheel*p.vibDepth*.01,.064};
                } else if (automatic) {
                    source=FingerVibrato::player;
                    shape=Performance::vibrato(intent.expression,intent.mode);
                }
            }
            double vibrato=a.vibrato.move(source,shape,a.serial,a.note.key,age,frames/rate,held);
            double shift=shifts[i]+motion+vibrato;
            // Track the MPE member independently of the global whammy.
            // Keep tracking while bypassed so enabling on a held bend is quiet.
            if (a.fret>0) a.grind.move(vibrato,a.bend,automatic,finger,glide,frames/rate,!a.age);
            Patch local=p;
            if (spreadMods) {
                Patch values=patch(i);
                for (auto& m:selected().mods) {
                    if (!m.key) break;
                    if (m.pattern) local.*m.key=values.*m.key;
                }
            }
            // A displaced hammer, pull or tap can follow a note-off in the
            // same MIDI slice. Avoid a separate fret-lift buzz in that gap.
            bool joining=intent.queued && intent.technique!=Technique::pick;
            a.prepare(i,local,rate,frames,std::clamp(shift,-48.,48.),controls.touch || (part>=0?sceneManual:manual),
                      palm,joining || fill?0:lift,attack,pickup,fill?1.:controls.fretGrind);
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
        tone.set(part>=0?scene.tone:controls.tone,rate);
        amp.set(part>=0?scene.amp:controls.amp,rate);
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
            tone.tick(x,y);
            amp.tick(x,y);
            if (effects) effects->tick(x,y,signal);
            if (roomActive) {
                space->tick(x,y,signal || (effects && effects->active()));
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
