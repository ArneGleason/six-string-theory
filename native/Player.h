#pragma once
#include "Mapper.h"
#include "Plate.h"
#include "FingerVibrato.h"

namespace sst {
// Append-only host choice order. Zero keeps the original picking path.
enum Player { asWritten, driver, minimalist, fingerpicker, romantic, funk, tapper, architect };
inline constexpr const char* playerNames[] = {
    "As written", "The Driver", "The Minimalist", "The Fingerpicker", "The Romantic", "The Funk Player", "The Tapper", "The Architect"
};

// The host automates one three-position slot. The editor shows the name
// for the current player without changing the recorded slot on a switch.
struct Style {
    const char* name;
    double swing, breath, vibrato, palm;
    int reach;          // left-hand interval in frets
    double connect;     // longest onset spacing in quarter notes
};
inline constexpr Style styles[][3]={
    {{"Mode off",0,0,0,0,0,0},{},{}},
    {{"Backbeat",.060,0,1,1,2,.28},{"Tight Chug",.012,0,.5,1.2,1,.20},{"Punk Drive",.036,0,.65,.22,0,0}},
    {{"Call & Reply",.037,.052,1,1,2,.38},{"Long Gaps",.016,.080,.5,.55,1,.30},{"Walking Bass",.065,0,.6,1.25,3,.54}},
    {{"Thumb & Treble",.020,0,1,1,2,.40},{"Travis Roll",.048,0,.8,1.55,2,.30},{"Harp Ripple",.008,.035,1.2,.12,3,.52}},
    {{"Slow Bloom",.014,.041,1,0,3,.55},{"Singing Lead",.025,.025,1.32,0,2,.42},{"Legato",.005,0,.68,0,4,.80}},
    {{"Sixteenth Pocket",.028,0,1,1,1,.27},{"Scratch",.043,0,.25,1.3,0,0},{"Offbeat Stabs",.072,0,.55,.6,2,.30}},
    {{"Wide Reach",.008,0,.8,.35,4,.52},{"Fusion",.032,.015,1.2,.18,4,.70},{"Metal",0,0,.6,1,3,.38}},
    {{"Crosscut",0,0,0,1,0,0},{"Split Bend",.013,0,.32,0,0,0},{"Glissando",0,0,.85,0,9,1.25}}
};
static_assert(std::size(styles)==std::size(playerNames));

struct Performance {
    struct String {
        Note source;
        int fret=0;
        bool queued=false, inGrip=false;
        double attack=0, force=0, gate=0, release=0, singleStart=0, palm=0;
        double slideFrom=0, bendHeight=0;
        bool single=false;
        bool gated=false;
        int owner=0;
        Player expression=asWritten;
        int mode=0;
        Technique technique=Technique::pick;
    } strings[6];

    // All times here are host quarter notes. Compute each stroke from the
    // original position so rounding to samples never accumulates.
    double beat=0, bpm=120, bar=0, barLength=4, origin=0, next=0;
    bool running=false, synced=false, rhythm=false;
    int step=0, previousKey=-1;
    double previousBeat=-100;
    bool alternate=false;
    int lastSingle=-1, anchor=0;

    // A held grip has one subdivision even through a tempo ramp.
    // At a faster punk tempo the same hand plays eighths instead.
    bool doubleTime=false;
    void beginGrip() { doubleTime=bpm<=120; }

    // Keep the sound controls as the centre of the player's travel.
    // The pick moves independently of fretting pressure. Both follow
    // the performance clock, so a loop starts with the same gesture.
    void colour(Patch& patch,Player p,int mode) const {
        if (p!=driver && p!=funk) return;
        auto cycle=[&](double cycles){return std::sin(2*pi*cycles*beat);};
        double travel=0;
        if (p==driver && mode==2) {
            travel=6.3*cycle(.73);
            patch.edge=std::clamp(patch.edge+19*cycle(1.14),0.,100.);
            patch.pressure=std::clamp(patch.pressure+32.5*cycle(.43),0.,100.);
        } else if (p==driver && mode==1) travel=3.4*cycle(1.24);
        else if (p==funk && mode==0) travel=5.4*cycle(.56);
        else return;
        patch.position=std::clamp(patch.position+travel,3.,48.);
    }

    // Keep the seven-note crossing and the two pick directions independent
    // of the eight-step rhythm grid. A new grip on the next eighth
    // continues the line. A rest starts a fresh downstroke.
    int crossStep=0;
    double lastCross=-100;
    int crosscutPulse(double at) {
        double spacing=at-lastCross;
        lastCross=at;
        crossStep=spacing>0 && spacing<.75?(crossStep+1)%14:0;
        return crossStep;
    }
    static double crosscutAccent(int pulse) {
        constexpr double weight[]={1.02,.94,.97,.93,.96,.95,.93};
        return weight[pulse%7]*(pulse%2?.97:1.);
    }
    static int crosscutString(int count,int pulse) {
        // Return to an inner string between excursions. Never strike the
        // same string twice in a row on an unchanged multi-string grip.
        if (count<3) return count==2?pulse%2:0;
        constexpr int ranks[][7]={
            {0,1,2,1,0,2,1},
            {0,2,1,2,3,2,1},
            {0,1,2,3,4,3,1},
            {0,1,2,3,5,4,2}
        };
        return ranks[count-3][pulse%7];
    }

    Fingering fingering(Player p,int mode) const {
        Fingering bias;
        // Crossing costs are measured against squared frets of hand travel.
        // Preserve a connected phrase more readily than a picked one.
        if (p==romantic) bias.crossing=mode==2?2.5:1.5;
        if (p==tapper) bias.crossing=6;
        if (p==fingerpicker) bias.openCost=mode==2?-6:-3; // ringing open strings
        if (p==funk) bias.openCost=5; // left-hand damping
        if (p==architect && mode==1) bias.openCost=8; // leave room to bend
        return bias;
    }
    // Only called for adjacent notes on an available physical string.
    Technique transition(Player p,int mode,int from,int to,double spacing,bool tapped) const {
        const auto& style=styles[p][mode];
        int delta=to-from;
        if (!delta || spacing<=0 || spacing>style.connect+1e-8) return Technique::pick;
        if (p==architect && mode==2)
            return from && to && std::abs(delta)<=style.reach ? Technique::slide : Technique::pick;
        if (tapped && delta<0 && std::abs(to-anchor)<=style.reach)
            return Technique::pull;
        if (p==tapper && delta>0 && !tapped) {
            // A climbing arpeggio can exceed the hand span in several small steps.
            int span=to-anchor;
            int threshold=mode==0?6:mode==1?5:4;
            if (span>=threshold && span<=16 && to>=7 && delta>=2) return Technique::tap;
        }
        if (tapped || std::abs(delta)>style.reach || (to && std::abs(to-anchor)>4))
            return Technique::pick;
        return delta>0?Technique::hammer:Technique::pull;
    }

    static double arch(double x) {
        return .5-.5*std::cos(6.283185307179586*x);
    }
    double pocket(Player p,double b,int mode,double groove) const {
        if (!synced) return b;
        // Positive displacements only. Live MIDI cannot arrive in advance.
        const auto& style=styles[p][mode];
        return b+groove*(style.swing*arch(b)+style.breath*arch((b-bar)/barLength));
    }
    double accent(Player p,int key,bool bass,int mode) {
        bool fresh=beat-previousBeat>1.25 || beat<previousBeat;
        bool repeated=key==previousKey && !fresh;
        alternate=!fresh && !alternate;
        previousBeat=beat;
        previousKey=key;
        double pulse=synced?arch(beat):double(alternate);
        if (p==architect) {
            if (mode==0) return crosscutAccent(crosscutPulse(beat));
            return fresh?1.:mode==1?.97:.88;
        }
        if (p==tapper) return (fresh?1.09:alternate?.91:1.)-(mode==1?.09:.03)*pulse;
        if (p==driver && mode==2) return alternate?.98:1.14;
        if (p==funk && mode==2) return .74+.44*pulse;
        if (p==driver) return (alternate?.87:1.12)-.14*pulse;
        if (p==minimalist) return (repeated?.77:.99)-.16*pulse;
        if (p==fingerpicker) return (bass?1.06:.91)-(alternate?.09:0);
        if (p==romantic) return fresh?.87:1.04-.06*pulse;
        return (alternate?.79:1.06)+.12*pulse;
    }
    // Score accents in milliseconds after reaching the half-step.
    static double fillBend(BendFill fill,double ms) {
        struct Stroke { double start,length,crest,depth; };
        constexpr Stroke answer[]={{68,203,.56,.205},{274,173,.42,.355},{453,151,.48,.265}};
        constexpr Stroke turn[]={{43,181,.46,.158},{231,151,.37,.113}};
        const bool wide=fill==BendFill::wide;
        const double rise=wide?82:76;
        ms-=wide?15:12;
        if (ms<rise) {
            double t=std::max(0.,ms/rise);
            return t*t*(3-2*t);
        }
        ms-=rise;
        auto strokes=wide?answer:turn;
        for (int i=0;i<(wide?3:2);++i) {
            auto& s=strokes[i];
            if (ms>=s.start && ms<s.start+s.length)
                return 1+FingerVibrato::excursion((ms-s.start)/s.length,s.crest,s.depth,1.);
        }
        return 1;
    }
    static FingerVibrato::Shape vibrato(Player p,int mode) {
        // Age in seconds. Shape each held melody note independently.
        constexpr double onset[]={0,.51,.32,.61,.21,.73,.37,.36};
        constexpr double depth[]={0,.15,.23,.09,.35,.07,.22,.19};
        constexpr double speed[]={0,5.9,5.1,4.8,5.4,6.1,5.8,5.15};
        return {speed[p],styles[p][mode].vibrato*depth[p],onset[p]*(p==romantic && mode==1?.6:1.)};
    }
    // A pitch destination belongs to the phrase even when CC1 takes
    // over its vibrato. Slides do not store lateral string tension.
    static double motion(const String& s,double age) {
        if (s.expression!=architect) return 0;
        double shift=0;
        auto ease=[](double t) {
            t=std::clamp(t,0.,1.);
            return t*t*(3-2*t);
        };
        if (s.slideFrom) {
            double duration=.045+.014*std::abs(s.slideFrom);
            shift+=s.slideFrom*(1-ease(age/duration));
        }
        if (s.bendHeight) {
            // Start in tune, lean up after the attack and let the note settle.
            shift+=s.bendHeight*ease((age-.055)/.19)*(1-ease((age-.49)/.24));
        }
        return shift;
    }
    // Same normalized travel as the host control. Let accented notes through
    // and lean into repeated bass notes or the quiet parts of a funk stroke.
    static double palmFor(Player p,bool bass,bool light,bool repeated,int mode) {
        if (p==architect) return mode==0 && bass?.05:0.;
        if (p==driver && mode==1) return bass?(light?.99:.87):.63;
        if (p==funk && mode==1) return light?1.:.81;
        if (p==tapper) return bass?(repeated?.94:.66)*styles[p][mode].palm:0.;
        return std::min(1.,styles[p][mode].palm*basePalm(p,bass,light,repeated));
    }
    static double basePalm(Player p,bool bass,bool light,bool repeated) {
        switch (p) {
            case driver:       return bass ? (repeated?.94:light?.72:.18) : (light?.44:0.);
            case minimalist:   return bass ? (repeated?.54:.27) : 0.;
            case fingerpicker: return bass ? .35 : 0.;
            case romantic:     return 0.;
            case funk:         return light ? .98 : (bass?.64:.22);
            default:           return 0.;
        }
    }
    double singleGate(Player p,int mode,bool bass) const {
        if (p==architect && mode==0) return .52;
        if (p==driver && mode) return mode==1?.19:.37;
        if (p==funk) return mode==0?.19:mode==1?.085:.24;
        if (p==minimalist && mode==1) return .38;
        if (p==driver && bass) return alternate?.24:.42;
        return 0;
    }
    void clearGrip() {
        rhythm=false;
        for (auto& s:strings) s.inGrip=false;
    }
    // One grip survives between strokes. An upstroke touches the highest
    // strings first, even when notes arrived in a different MIDI order.
    int stroke(Player p,int mode,int index,double at,bool& reverse) {
        int count=0,top=-1,bottom=128;
        for (auto& s:strings) if (s.inGrip) {
            ++count;
            bottom=std::min(bottom,s.source.key);
            if (s.fret>0) top=std::max(top,s.source.key);
        }
        bool bent=false;
        if (!count) { rhythm=false; return -1; }
        // On low grips, Tight Chug turns the second eighth of the
        // beat into two palm-muted bass strokes.
        bool gallop=p==driver && mode==1 && bottom<=43 && index%4>=2;
        if (gallop) reverse=false;
        int pulse=0;
        if (p==driver && mode==2) {
            if (!doubleTime && index%2) return -1;
            // Anchor the accents to musical time, including rearticulated
            // chords. The groove offset is much smaller than half a step.
            pulse=int(std::llround(at*(doubleTime?4:2)) & 7);
            reverse=false;
        }
        if (p==architect && mode==0) {
            // The shared scheduler ticks in sixteenths. Each guitar owns
            // alternate ticks, measured from its own chord onset.
            if (index%2) return -1;
            pulse=crosscutPulse(at);
            reverse=pulse%2!=0;
        }
        int rank=0, played=0, last=-1;
        for (int k=0;k<6;++k) {
            auto& s=strings[reverse?5-k:k];
            if (!s.inGrip) continue;
            int low=reverse?count-1-rank:rank, high=count-1-low;
            ++rank;
            double strength=1, gap=0, gate=0;
            bool hit=false;
            switch (p) {
                case driver:
                    if (mode==2) {
                        constexpr double accent[]={1.22,.70,1.04,.82,1.16,.78,.96,.87};
                        constexpr int depth[]={6,2,3,3,6,2,3,4};
                        hit=low<depth[pulse];
                        strength=accent[pulse]*(low==0?1.:low==1?.91:low==2?.79:.61);
                        gap=pulse%2?.003:.0045;
                        gate=(doubleTime?.25:.5)*(pulse%2?.78:.92);
                        break;
                    }
                    if (mode==1) {
                        if (gallop) {
                            hit=low==0;
                            strength=index%2?.57:.76;
                            gate=.18;
                            break;
                        }
                        hit=index%2==0 && (low<2 || index==4);
                        strength=index==0?1.16:index==4?1.03:.81;
                        gap=.002;
                        gate=.18;
                        break;
                    }
                    hit=index==0 || (index==4 && high<4) || ((index==2 || index==6) && high<3);
                    strength=index==0?1.13:index==4?.97:index==2?.61:.74;
                    gap=reverse?.008:.006;
                    gate=index==0?.39:index==6?.32:.21;
                    break;
                case minimalist:
                    if (mode) {
                        hit=mode==1?(index==0 && low==0) || (index==5 && high==0):
                            index%2==0 && low==(index/2)%std::min(count,3);
                        strength=low==0?1.02:.79;
                        gate=mode==1?.48:.41;
                        break;
                    }
                    hit=(index==0 && low<std::min(2,count-1)) || (index==2 && high<2) || (index==6 && high<3);
                    strength=index==0?1.03:index==2?.78:.60;
                    gap=.013;
                    gate=index==2?.82:index==6?.42:0;
                    break;
                case fingerpicker:
                    if (mode) {
                        int mid=(count-1)/2;
                        int travis[]={0,count-1,mid,count-2,0,count-2,mid,count-1};
                        int phase=index%std::max(1,2*(count-1));
                        int ripple=std::min(phase,2*(count-1)-phase);
                        hit=low==(mode==1?travis[index]:ripple);
                        strength=low==0?1.04:high==0?.94:.76;
                        break;
                    }
                    hit=(index==0 && (low==0 || high==0)) || (index==2 && low==count/2) ||
                        (index==4 && low==(count-1)/2) || (index==5 && high==0) || (index==6 && high==1);
                    strength=low==0?1.08:high==0?.92:.71;
                    gap=.016;
                    break;
                case romantic:
                    if (mode) {
                        hit=mode==1?(index==0 && (low==0 || high==0)) || (index==4 && high==0):
                            index==0 || (index==5 && high==0);
                        strength=high==0?1.06:.76;
                        gap=mode==1?.032:.009;
                        break;
                    }
                    hit=index==0;
                    strength=.88+.17*high/std::max(count-1,1);
                    gap=.019;
                    break;
                case architect:
                    if (mode==0) {
                        hit=low==crosscutString(count,pulse);
                        strength=crosscutAccent(pulse);
                        // Let the last string ring into the next attack.
                        gate=low==0?.52:.56;
                    } else if (mode==1) {
                        hit=index==0;
                        strength=s.source.key==top?1.:.78;
                        gap=.004;
                    } else {
                        hit=index==0 || (index==5 && high==0);
                        gap=.012;
                        strength=high==0?1.:.72;
                    }
                    break;
                case tapper: {
                    // Play a held grip as an arpeggio. Only written, connected
                    // single notes can ask the second hand to change a fret.
                    int rankToPlay=mode==0?index/2:mode==1?index*3+index/2:index;
                    hit=low==rankToPlay%count && (mode!=0 || index%2==0);
                    strength=index%4==0?1.08:mode==2?.94:.81;
                    gate=mode==2?.22:0;
                    break;
                }
                case funk:
                    if (mode) {
                        hit=mode==1?high<3:(index==0 && low==0) || ((index==2 || index==6) && high<4);
                        strength=mode==1?(index%4==2?1.04:.53):index==0?.54:1.12;
                        gate=mode==1?.071:.18;
                        gap=.002;
                        break;
                    }
                    hit=index==0 || ((index==3 || index==6 || index==7) && high<3) || (index==4 && low<2);
                    strength=index==0?1.04:index==3?1.13:index==7?.42:.76;
                    gap=.003;
                    gate=index==7?.066:.13;
                    break;
                default: break;
            }
            if (!hit) continue;
            // A chord takeover must not inherit an earlier player's gestures.
            s.mode=mode;
            s.expression=asWritten;
            s.bendHeight=0;
            if (p==architect && mode==1 && !bent && s.fret>0 && s.source.key==top) {
                s.expression=p;
                s.bendHeight=s.source.velocity>=.85?2.:1.;
                bent=true;
            }
            last=reverse?5-k:k;
            s.attack=at+played++*gap*bpm/60;
            s.force=s.source.velocity*strength;
            s.palm=palmFor(p,low==0,strength<.85,index!=0,mode);
            s.gate=gate;
            s.queued=true;
        }
        return last;
    }
};
}
