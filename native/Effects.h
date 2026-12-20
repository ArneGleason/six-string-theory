#pragma once
#include "Bank.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace sst {
inline double effectBlend(double dry,double wet,double mix) {
    // Nearly equal power through the middle. Leave the endpoints exact.
    return (dry+mix*(wet-dry))*(1+1.66*mix*(1-mix));
}

// Four swept first-order allpasses. Small component offsets spread the
// two cancellation notches. Feedback returns through a soft limiting stage.
struct Phaser {
    struct Sweep { double depth, speed, stereo; };
    static constexpr Sweep styles[]={{0,0,0},{66,.14,0},{81,.43,0},{57,1.38,0},{81,.37,1}};
    static_assert(std::size(styles)==std::size(phasePresetNames));
    struct Channel {
        double memory[4]{}, coefficient[4]{}, step[4]{}, feedback=0;
        void tune(double center,double rate,bool first) {
            constexpr double spread[]={.91,1.04,.98,1.09};
            for (int i=0;i<4;++i) {
                const double t=std::tan(3.141592653589793*std::min(.41,center*spread[i]/rate));
                const double target=(t-1)/(t+1);
                if (first) coefficient[i]=target;
                step[i]=(target-coefficient[i])/16;
            }
        }
        void tick(double& sample,double mix) {
            double v=sample+.24*feedback;
            for (int i=0;i<4;++i) {
                const double k=coefficient[i]+=step[i];
                const double y=k*v+memory[i];
                memory[i]=v-k*y;
                v=y;
            }
            feedback=v/std::sqrt(1+1.6*v*v);
            sample=effectBlend(sample,.91*v,mix);
        }
    } left,right;
    double phase=0,speed=0,depth=0,mix=0,stereo=0;
    int countdown=0,tail=0;
    bool tuned=false;
    void tick(double& l,double& r,const Sweep& p,double amount,double rate,bool input,double slew) {
        if (!amount && !mix) return;
        if (!tuned) {
            depth=p.depth;
            speed=p.speed;
            stereo=p.stereo;
        }
        if (input) tail=int(.16*rate);
        else if (tail) --tail;
        if (!countdown) {
            countdown=16;
            depth+=(p.depth-depth)*slew;
            speed+=(p.speed-speed)*slew;
            stereo+=(p.stereo-stereo)*slew;
            // Exponential sweep in octaves. Stereo shifts the second LFO
            // by a quarter cycle without inverting either audio channel.
            auto center=[&](double t) {
                return 680*std::exp2(.019*depth*std::sin(6.283185307179586*t));
            };
            left.tune(center(phase),rate,!tuned);
            right.tune(center(phase+.25*stereo),rate,!tuned);
            tuned=true;
        }
        phase+=speed/rate;
        if (phase>=1) phase-=1;
        --countdown;
        const double step=1/(rate*.018);
        mix+=std::clamp(amount-mix,-step,step);
        left.tick(l,mix);
        right.tick(r,mix);
        if (mix<=0) { *this={}; }
    }
};

// Each write gets a time in quarter notes. The read head follows the
// musical distance to that write, even across tempo changes or loop wraps.
// Keep the echo clock continuous, independent of seeks in the host PPQ.
struct Echo {
    struct Style { double beats,feedback; };
    static constexpr Style styles[]={
        {0,0},{1./6,.06},{.5,.26},{.75,.35},{.75,.46},{2./3,.39},{1,.56}
    };
    static_assert(std::size(styles)==std::size(delayPresetNames));
    struct Tap { double beat=0,l=0,r=0; };
    std::vector<Tap> line;
    int index=0,read=0,count=0,preset=0;
    double beat=0,until=0,mix=0,absorb=0;
    double low[2]{},high[2]{};
    void reset() {
        index=read=count=preset=0;
        beat=until=mix=0;
        low[0]=low[1]=high[0]=high[1]=0;
    }
    void prepare(double rate) {
        // One full quarter at 20 BPM. Fold very slow tempos by octaves.
        line.resize(size_t(std::ceil(3*rate))+3);
        absorb=1-std::exp(-6.283185307179586*2700/rate);
        reset();
    }
    bool active() const { return beat<until; }
    int next(int i) const { return i+1==int(line.size())?0:i+1; }
    Tap tap(double target) {
        if (count<2) return {};
        if (target<line[read].beat) {
            // Interpolate against silence before the first write. Otherwise
            // a fractional tap or roundoff can swallow the first transient.
            const auto& start=line[read];
            const double weight=1+(target-start.beat)/(line[next(read)].beat-start.beat);
            return weight>0?Tap{target,weight*start.l,weight*start.r}:Tap{};
        }
        // Normally zero, one or two advances. Bound the search even if a
        // tempo jump skips a large part of the buffer.
        int n=next(read);
        if (n!=index && line[n].beat<=target) {
            read=n;
            n=next(read);
            if (n!=index && line[n].beat<=target) {
                int length=int(line.size()),lo=0,hi=(index-read+length)%length;
                while (hi-lo>1) {
                    int mid=(lo+hi)/2;
                    if (line[(read+mid)%length].beat<=target) lo=mid;
                    else hi=mid;
                }
                read=(read+lo)%length;
                n=next(read);
            }
        }
        const auto& a=line[read];
        if (n==index) return a;
        const auto& b=line[n];
        const double t=(target-a.beat)/(b.beat-a.beat);
        return {target,a.l+t*(b.l-a.l),a.r+t*(b.r-a.r)};
    }
    double tape(double x,int ch) {
        // Each repeat passes through the record/playback filters again.
        low[ch]+=absorb*(x-low[ch]);
        high[ch]+=.024*absorb*(low[ch]-high[ch]);
        const double band=low[ch]-high[ch];
        return band/std::sqrt(1+5*band*band);
    }
    void tick(double& l,double& r,int mode,double amount,double dt,double step,bool input) {
        if ((!amount && !mix) || line.empty()) return;
        if (!preset) preset=mode;
        // Fade the old pattern out before recycling its history.
        const double target=preset==mode?amount:0;
        mix+=std::clamp(target-mix,-step,step);
        if (mix<=0) { reset(); return; }
        const auto& style=styles[preset];
        auto e=tap(beat-style.beats);
        double a=l,b=r;
        if (preset==4) {
            // Ping-pong. First return on the left, successive echoes cross.
            a=.5*(l+r)+style.feedback*e.r;
            b=style.feedback*e.l;
        } else {
            if (preset==1 || preset==3) e.l=e.r=.5*(e.l+e.r);
            if (preset==6) { e.l=tape(e.l,0); e.r=tape(e.r,1); }
            a+=style.feedback*e.l;
            b+=style.feedback*e.r;
        }
        line[index]={beat,a,b};
        index=next(index);
        if (count<int(line.size())-1) ++count;
        else if (index==read) read=next(read);
        l=effectBlend(l,e.l,mix);
        r=effectBlend(r,e.r,mix);
        if (input || std::max(std::abs(a),std::abs(b))>1.e-5) until=beat+style.beats+.01;
        beat+=dt;
        if (!active()) reset();
    }
};

struct Effects {
    Phaser phaser;
    Echo delay;
    double rate=48000,slew=0,step=0,dt=0,phaseMix=0,delayMix=0;
    int phaseMode=0,delayMode=0;
    void prepare(double sr) {
        rate=sr;
        slew=1-std::exp(-16/(.025*rate));
        step=1/(rate*.018);
        delay.prepare(rate);
        reset();
    }
    void reset() { phaser={}; delay.reset(); }
    bool active() const { return phaser.tail || delay.active(); }
    void set(const FxSettings& p,double bpm,bool first=false) {
        phaseMode=std::clamp(int(p.phasePreset),0,int(std::size(Phaser::styles))-1);
        delayMode=std::clamp(int(p.delayPreset),0,int(std::size(Echo::styles))-1);
        // Full Amount reaches the deepest phaser notches and equal echo
        // balance. The dry instrument stays audible across the whole range.
        phaseMix=phaseMode?p.phaseAmount*.005:0;
        delayMix=delayMode?p.delayAmount*.005:0;
        if (!(bpm>0 && std::isfinite(bpm))) bpm=120;
        while (bpm<20) bpm*=2;
        dt=bpm/(60*rate);
        if (first) { phaser.mix=phaseMix; delay.mix=delayMix; }
    }
    void tick(double& l,double& r,bool signal) {
        phaser.tick(l,r,Phaser::styles[phaseMode],phaseMix,rate,signal,slew);
        delay.tick(l,r,delayMode,delayMix,dt,step,signal || phaser.tail);
    }
};
}
