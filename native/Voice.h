#pragma once
#include "Mapper.h"
#include "FingerVibrato.h"
#include "Pickup.h"
#include <cstdint>

namespace sst {
// Same fixed weights as the browser. No per-partial pow in the callback.
inline const auto feedbackFloor=[] {
    std::array<double,33> values{};
    for (int k=1;k<=32;++k) values[k]=.075/std::pow(k,1.8);
    return values;
}();

// Contact near the fretting end. The two quality settings have different
// numbers of active modes, hence different effective masses at this point.
inline const auto fretContact=[] {
    struct Shape { double weight[32]{}, position[32]{}, norm16=0, norm32=0; } shape;
    for (int j=0;j<32;++j) {
        int k=j+1;
        shape.weight[j]=std::sin(pi*k*.91)*std::exp(-.001*k*k);
        shape.position[j]=shape.weight[j]/k;
        shape.norm32+=sq(shape.weight[j]);
        if (k==16) shape.norm16=shape.norm32;
    }
    return shape;
}();

struct FretLift {
    int left=0, length=0;
    double mix=0;
    bool touching=false;
    double dq[32]{},dv[32]{};

    void start(double rate,double amount) {
        mix=amount;
        length=left=int(std::round(.015*rate));
        touching=false;
        std::fill_n(dq,32,0.);
        std::fill_n(dv,32,0.);
    }
    void tick(int count,const double* q,double* v,const double* c,const double* s) {
        const auto& f=fretContact;
        // Track the part of each impulse left out of the audible string.
        // Contact detection still sees the full collision at every setting.
        double displacement=0,speed=0;
        for (int j=0;j<count;++j) {
            displacement+=f.position[j]*(q[j]+dq[j]);
            speed+=f.weight[j]*(v[j]+dv[j]);
        }
        double gap=.0025+.070*sq(1.-double(left)/length);
        if (displacement<gap) touching=false;
        if (!touching && displacement>=gap && speed>0) {
            touching=true;
            double impulse=1.1*speed/(count==16?f.norm16:f.norm32);
            for (int j=0;j<count;++j) {
                v[j]-=mix*impulse*f.weight[j];
                dv[j]-=(1-mix)*impulse*f.weight[j];
            }
        }
        --left;
        if (mix<1) for (int j=0;j<count;++j) {
            double x=dq[j], y=dv[j];
            dq[j]=c[j]*x+s[j]*y;
            dv[j]=c[j]*y-s[j]*x;
        }
    }
};

// Lateral travel across a fret feeds the low modes and rubs a small
// amount of energy into the upper ones. Pitch itself is left untouched.
struct FretGrind {
    double member=0, previous=0, playerPitch=0, speed=0, amount=0, impulse=0;
    bool playing=false;
    uint32_t seed=1;

    void move(double vibrato,double bend,bool automatic,double player,double glide,double dt,bool first) {
        member+=first?bend-member:glide*(bend-member);
        double pitch=member+vibrato;
        // Handing off from a player gesture to the wheel is not finger travel.
        double travel=pitch-previous+(automatic && playing?player-playerPitch:0.);
        speed+=glide*((first?0:std::abs(travel)/dt)-speed);
        previous=pitch;
        playing=automatic;
        playerPitch=player;
    }
    void prepare(double level,double pressure,double rate,double loss,double energy) {
        amount=impulse=0;
        if (level<=0 || speed<.01 || energy<1.e-12) return;
        amount=level*(.76+.0024*pressure)*speed/(speed+5.);
        // Scale random forcing by sqrt(dt) and the remaining vibration.
        // Only the low modes supply the energy estimate.
        impulse=.136*amount*std::sqrt(6*energy*std::min(loss,5.)/rate);
    }
    void rub(double* v) {
        // One irregular contact projected near the fret. Both quality
        // settings carry these primary modes. No separate noise at output.
        seed^=seed<<13;
        seed^=seed>>17;
        seed^=seed<<5;
        double kick=(double(seed)/2147483648.-1)*impulse;
        for (int j=3;j<14;++j) v[j]+=kick*fretContact.weight[j];
    }
};

struct Voice {
    FretGrind grind;
    FingerVibrato vibrato;
    FretLift lift;
    Note note;
    int serial=0;
    double force=0, point=0, focus=0, feed=0, shiftNow=0, damperPoint=0;
    int fret=0, primary=0, modes=0, release=-1;
    int64_t age=0;
    bool sustained=false, stopped=false;
    double q[48]{}, v[48]{}, c[48]{}, s[48]{}, pickup[48]{};
    int pickupIndex=0, switchLeft=0, switchFrames=1;
    double previousPickup[48]{};
    double reference=0, contact=0, share=0, left=0, right=0;
    double start=0, end=0, bend=0;
    double fixedDelay=-1, fixedDuration=-1;
    void updateTiming(const Patch& p,double rate) {
        double delay=fixedDelay<0?p.delay:fixedDelay;
        double duration=fixedDuration<0?p.duration:fixedDuration;
        start=std::round(delay*.001*rate);
        end=std::round((delay+duration)*.001*rate);
    }
    // One millisecond through 192 kHz. Only the pickup continues, never
    // the old string's coupling or feedback. Bound work at higher rates.
    double tail[192]{};
    int fade=32;
    bool blending=false;
    double lastBase=0, lastStiff=0, lastSpacing=0, lastCurve=0, lastShare=0;
    double lastRing=-1,lastLoss=-1,lastFocus=-1;
    double losses[33]{},weights[33]{};
    double palmStyle=0, palmPressure=0, palmShape[33]{};
    int palmFret=-1;
    double cosine[48]{}, sine[48]{};
    // Only the pickup contribution is shaped. Keep the vibrating string
    // intact for subsequent fret changes, feedback and body coupling.
    int attackFrames=0;
    double edgeDepth=0,attackEdge[48]{};
    bool live() const { return modes!=0; }
    void off() {
        sustained=false;
        if (release<0) release=0;
    }
    // A fingertip first loads the string still held by the fretting hand.
    // Distances are fractions of the open scale. The previous fret can be
    // the result of a hammer-on earlier in the run.
    void tapImpact(double ratio) {
        const double inverseLength=std::exp2(fret/12.);
        // Small, repeatable landing and pressure differences between strikes.
        const double landing=.5+.5*std::sin(2.40*serial+.83*note.key);
        const double firmness=.5+.5*std::sin(1.77*serial+.43*fret);
        const double behind=std::min((.004+.009*landing)*inverseLength,.052*ratio);
        const double location=ratio+behind;
        const double width=(.013-.004*firmness)*inverseLength;
        const double travel=(.043-.010*firmness)*inverseLength;
        const double velocity=force*(.235+.085*firmness)*(1.-.14*landing);
        // Propagate the finger impulse briefly before the fret seats. The
        // usual change of length then retains only the bridge-side motion.
        for (int j=0;j<primary;++j) {
            const double w=pi*(j+1);
            const double push=velocity*std::sin(w*location)*std::exp(-.5*sq(w*width));
            const double dx=push*std::sin(w*travel), dv=push*std::cos(w*travel);
            q[j]+=dx;
            v[j]+=dv;
            // Partner modes start at the fourth partial in both qualities.
            int partner=primary+j-3;
            if (j>=3 && partner<modes) {
                q[partner]+=dx;
                v[partner]+=dv;
            }
        }
    }
    // Project the vibrating part shared by the old and new speaking lengths
    // onto the new modes. One spatial frequency is always an integer multiple
    // of pi, so each overlap needs only one precomputed sine.
    void changeFret(int next,Technique technique) {
        double ratio=std::exp2((fret-next)/12.);
        bool tap=technique==Technique::tap;
        if (tap) tapImpact(ratio);
        double oldSpan=std::min(1.,ratio), newSpan=std::min(1.,1./ratio);
        double gain=.80*std::sqrt(oldSpan*newSpan);
        double spatial[33]{};
        for (int k=1;k<=primary;++k) spatial[k]=std::sin(pi*k*std::min(oldSpan,newSpan));
        double oldQ[48],oldV[48];
        std::copy_n(q,modes,oldQ);
        std::copy_n(v,modes,oldV);
        for (int j=0;j<modes;++j) {
            int m=j<primary?j+1:j-primary+4;
            double u=pi*m*newSpan;
            q[j]=v[j]=0;
            for (int k=j<primary?0:primary;k<(j<primary?primary:modes);++k) {
                int h=k<primary?k+1:k-primary+4;
                double w=pi*h*oldSpan;
                double overlap=1;
                if (std::abs(u-w)>1e-8) {
                    if (newSpan==1) overlap=(m%2?1:-1)*spatial[h]*2*u/(u*u-w*w);
                    else overlap=(h%2?-1:1)*spatial[m]*2*w/(u*u-w*w);
                }
                v[j]+=gain*overlap*oldV[k];
                q[j]+=gain*overlap*oldQ[k]*u/w;
            }
            // A pull deflects the string sideways. A hammer adds velocity.
            if (technique==Technique::pull) q[j]+=.61*force*std::sin(pi*m*.85)/m;
            else if (!tap) v[j]+=.24*force*std::sin(pi*m*.925);
            double soft=1/(1+sq((tap?.145:.16)*m));
            q[j]*=soft;
            v[j]*=soft;
        }
    }
    void strike(Note n,int f,const Patch& p,const Sound& sound,bool economy,double rate,int number,
                double stylePressure=0,Technique technique=Technique::pick) {
        serial=number;
        force=n.velocity*p.force/80;
        point=p.position*.01;
        bool connected=technique!=Technique::pick && live() && !stopped && fret!=f;
        bool carry=connected || (live() && note.key==n.key && fret==f);
        if (!live()) { fade=32; blending=false; }
        else if (age) {
            Voice old=*this;
            blending=true;
            fade=std::clamp(int(std::round(rate*.001)),2,192);
            for (int j=0;j<fade;++j) tail[j]=old.tick();
        }
        // Partner modes follow the primaries in our packed representation.
        // Preserve the common modes when changing quality on a re-pick.
        if (carry && primary!=(economy?16:32)) {
            for (auto* state:{q,v}) {
                if (economy) std::copy_n(state+32,7,state+16);
                else {
                    std::copy_n(state+16,7,state+32);
                    std::fill(state+16,state+32,0.);
                    std::fill(state+39,state+45,0.);
                }
            }
        }
        vibrato={};
        grind={};
        grind.seed=(uint32_t(number)*2654435761u ^ uint32_t(n.key)*2246822519u) | 1u;
        note=n;
        palmStyle=stylePressure;
        lift.left=0;
        attackFrames=0;
        switchLeft=0;
        age=0;
        contact=n.harmonic?.78:0;
        stopped=sustained=false;
        release=-1;
        lastBase=0;
        lastRing=lastLoss=lastFocus=-1;
        primary=economy?16:32;
        modes=primary+(economy?7:13);
        // During a slide the vibrating length changes continuously via the
        // pitch trajectory. Carry the existing modes instead of landing a
        // second hammer. A small amount of finger friction renews the note.
        if (connected && technique==Technique::slide) {
            for (int j=0;j<modes;++j) {
                int k=j<primary?j+1:j-primary+4;
                v[j]+=.055*force*std::sin(pi*k*.91)/(1+.012*k*k);
            }
        } else if (connected) changeFret(f,technique);
        fret=f;
        // Zero padding for groups of eight, including after a quality change.
        for (int j=modes;j%8;++j) q[j]=v[j]=c[j]=s[j]=pickup[j]=0;
        // Modulated deadlines latch at contact. A manual timing edit
        // can still change a touch on a ringing string.
        fixedDelay=fixedDuration=-1;
        for (const auto& mod:sound.mods) {
            if (!mod.key) break;
            if (mod.key==&Patch::delay) fixedDelay=p.delay;
            if (mod.key==&Patch::duration) fixedDuration=p.duration;
        }
        updateTiming(p,rate);
        double width=(p.source?.032:.012)+(100-p.edge)*.0006;
        double energy=0,side=0;
        for (int j=0;j<modes;++j) {
            int k=j<primary?j+1:j-primary+4;
            if (!connected) {
                double impulse=std::sin(pi*k*p.position*.01)*std::exp(-.5*sq(width*k))*n.velocity*p.force/80;
                if (!carry) q[j]=v[j]=0;
                if (p.source) v[j]+=.37*impulse/std::sqrt(k);
                else q[j]+=.56*impulse/k;
            }
            (j<primary?energy:side)+=sq(q[j])+sq(v[j]);
        }
        double scale=std::min(1.,std::sqrt(.65/std::max(energy,1e-15)));
        double partner=std::min(scale,std::sqrt(.65/std::max(side,1e-15)));
        for (int j=0;j<modes;++j) {
            double gain=j<primary?scale:partner;
            q[j]*=gain; v[j]*=gain;
        }
        reference=std::max(.00001,energy*scale*scale);
    }
    void prepare(int i,const Patch& p,double rate,int frames,double shift,bool touch,
                 double palm=0,double fretLift=0,double attackContact=1,int selection=0,double grindLevel=0) {
        constexpr double offsets[]={-.0042,.0037,-.0032,.0028,-.0024,.0022};
        constexpr double sharpness[]={38,32,26,18,14,11};
        // Latch attacks and releases separately so automation can change
        // the ending of a ringing note without changing its attack.
        if (!age && attackContact<1) {
            attackFrames=int(std::round(rate*.014));
            edgeDepth=1-attackContact;
        }
        double t=age/rate;
        if (p.damper==3 && age>=start) { stopped=true; off(); }
        if (stopped) lift.left=0;
        else if (release==0 && fret>0 && fretLift>0) lift.start(rate,fretLift);
        bool engaged=touch || (age>=start && (p.damper==1 || (p.damper==2 && age<end)));
        // A natural harmonic starts with the fingertip already on a node.
        // Release the touch while the surviving partials are still ringing.
        bool node=note.harmonic && t<.082;
        contact+=((node?.78:engaged?p.amount*.01:0)-contact)*(1-std::exp(-frames/(rate*.004)));
        if (contact<1e-6) contact=0;
        double drag=160*sq(contact);
        double offset=offsets[i]*std::pow(p.intonation*.01,1.15);
        double length=std::exp2(-fret/12.);
        // A pick hits a string already under the palm. While it rings, slew
        // automation over 4 ms. The host can take any stroke up to full mute.
        const double targetPalm=.86*sq(palmStyle+(1-palmStyle)*palm);
        if (!age) palmPressure=targetPalm;
        else if (palmPressure!=targetPalm) {
            palmPressure+=(targetPalm-palmPressure)*(1-std::exp(-frames/(rate*.004)));
            if (std::abs(targetPalm-palmPressure)<1e-7) palmPressure=targetPalm;
        }
        if (palmPressure>0 && palmFret!=fret) {
            // Average sin² over the fixed contact area near the bridge.
            // Fill both quality ranges even if the first pick is in Economy.
            palmFret=fret;
            for (int k=1;k<=32;++k) {
                const double w=pi*k*.032/length;
                palmShape[k]=.5*(1-std::cos(2*pi*k*.027/length)*std::sin(w)/w);
            }
        }
        double sharp=sharpness[i]*std::pow(p.pressure*.01,1.05)*std::pow(fret/24.,.72);
        double base=440*std::exp2((note.key+12*p.octave-69+sharp*.01+shift)/12)*length*(1+offset)/(length+offset);
        double stiff=.000003*std::pow(600,p.stiffness*.01)/sq(length);
        double centre=p.path==2?1+(p.focus-1)*smooth((t-.32)/3.6):p.focus;
        bool independent=p.path==3;
        double target=independent?.65*sq(p.swell*.01):reference;
        double speed=independent?p.build:1;
        double drive=release>=0 || !p.path?0:p.feed*.01*smooth((t*speed-.04)/.32);
        focus=centre;
        feed=drive;
        shiftNow=shift;
        damperPoint=note.harmonic && (node || (!engaged && contact>0))?100./note.harmonic:p.point;
        if (lastRing!=p.ring || lastLoss!=p.loss) {
            lastRing=p.ring;
            lastLoss=p.loss;
            double ring=.12*std::pow(200,p.ring*.01);
            for (int k=1;k<=primary;++k)
                losses[k]=6.91/ring+.0003*(1+p.loss*.18)*k*k+.002*p.loss*(k-1);
        }
        double level=fret>0 && release<0 && !sustained && !engaged ? grindLevel*(1-palmPressure) : 0.;
        double energy=0;
        if (level>0) for (int j=0;j<3;++j) energy+=sq(q[j])+sq(v[j]);
        grind.prepare(level,p.pressure,rate,losses[1],std::min(energy,reference));
        if (drive && lastFocus!=centre) {
            lastFocus=centre;
            for (int k=1;k<=primary;++k)
                weights[k]=std::exp(-sq(k-centre)/.42)+feedbackFloor[k];
        }
        double stop=release<0 || stopped?0:(p.damping?155:36)*smooth((release/rate+.003)/.024);
        double footprint=.08*sq(contact*contact*contact);
        share=.0022*p.sideModes;
        bool switching=selection!=pickupIndex;
        if (switching && age) {
            // Start even a second switch from the audible mix, without
            // exciting the string or restarting the contact envelope.
            double old=smooth(double(switchLeft)/switchFrames);
            for (int j=0;j<modes;++j)
                previousPickup[j]=pickup[j]+old*(previousPickup[j]-pickup[j]);
            switchLeft=switchFrames=std::max(1,int(rate*.008));
        }
        pickupIndex=selection;
        bool retune=switching || base!=lastBase || stiff!=lastStiff || p.spacing!=lastSpacing
                    || p.upperBeats!=lastCurve || share!=lastShare;
        lastBase=base;
        lastStiff=stiff;
        lastSpacing=p.spacing;
        lastCurve=p.upperBeats;
        lastShare=share;
        double mid=p.pan*.01;
        double pan=mid+(i*.4-1)*p.width*.01*(1-std::abs(mid));
        left=std::sqrt(std::max(0.,1-pan));
        right=std::sqrt(std::max(0.,1+pan));
        for (int j=0;j<modes;++j) {
            int k=j<primary?j+1:j-primary+4;
            if (retune) {
                double main=base*k*std::sqrt((1+stiff*k*k)/(1+stiff));
                double hz=main;
                if (j>=primary) {
                    hz*=1+(.0035+.00025*k)*p.spacing*.01;
                    if (p.upperBeats) {
                        double excess=std::max(0.,hz-main-(p.upperBeats==1?6:3));
                        hz-=sq(excess)/((p.upperBeats==1?8:5)+excess);
                    }
                }
                double angle=2*pi*hz/rate;
                cosine[j]=std::cos(angle);
                sine[j]=std::sin(angle);
                double read=pickups[selection].read(i,k,length,hz);
                pickup[j]=read*(1-smooth((hz/rate-.37)/.09));
                if (j>=primary) pickup[j]*=share;
                else if (j>=3 && j<3+modes-primary) pickup[j]*=1-share;
                if (age<attackFrames) {
                    // Leave the fundamental intact, including high lead notes.
                    attackEdge[j]=smooth((k-1)/3.)*smooth((hz-650)/1300.);
                }
            }
            double loss=losses[k];
            double feedback=0;
            if (drive) {
                double goal=target*.30*weights[k];
                double e=sq(q[j])+sq(v[j]);
                feedback=drive*(std::min(loss,9.)+(independent?9*speed:4.5)*(goal-e)/(goal+e+1e-20));
            }
            // Return only a fraction of the natural decay. Never cancel
            // damping, lift, or the loss budget used by the sustainer.
            if (j<3 && grind.amount>0)
                loss-=grind.amount*.58*std::clamp(loss-std::max(0.,feedback),0.,4.);
            if (palmPressure>0)
                loss+=palmPressure*(8+270*palmShape[k]+10*palmPressure);
            double finger=drag?drag*(sq(std::sin(pi*k*damperPoint*.01))+footprint):0;
            double decay=std::exp((-loss-stop-finger-(stopped?155:0)+feedback)/rate);
            c[j]=cosine[j]*decay;
            s[j]=sine[j]*decay;
        }
    }
    // Fold paired weights into the pickup at control rate.
    template<int total>
    double rotate() {
        double lanes[8]{};
        for (int first=0;first<total;first+=8) {
            for (int k=0;k<8;++k) {
                int j=first+k;
                double x=q[j],y=v[j];
                q[j]=c[j]*x+s[j]*y;
                v[j]=c[j]*y-s[j]*x;
                lanes[k]+=v[j]*pickup[j];
            }
        }
        double sum=0;
        for (double x:lanes) sum+=x;
        return sum;
    }
    double tick() {
        if (grind.impulse) grind.rub(v);
        if (lift.left) lift.tick(primary,q,v,c,s);
        double sample=.42*(primary==16?rotate<23>():rotate<45>());
        if (switchLeft || age<attackFrames) {
            double old=switchLeft?smooth(double(switchLeft--)/switchFrames):0;
            double difference=0,edge=0;
            for (int j=0;j<modes;++j) {
                double delta=old*(previousPickup[j]-pickup[j]);
                difference+=v[j]*delta;
                if (age<attackFrames) edge+=v[j]*((pickup[j]+delta)*attackEdge[j]);
            }
            sample+=.42*difference;
            if (age<attackFrames) sample-=.42*edge*edgeDepth*(1-smooth(double(age)/attackFrames));
        }
        if (age<fade) {
            if (blending) {
                double mix=smooth(double(age)/(fade-1));
                sample=tail[age]*(1-mix)+sample*mix;
            } else sample*=(age+1)/32.;
        }
        ++age;
        return sample;
    }
};
}
