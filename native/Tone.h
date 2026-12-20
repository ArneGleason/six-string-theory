#pragma once
#include <algorithm>
#include <cmath>

namespace sst {
// Two stereo state-variable filters. Keep the body lift above the bass
// fundamentals and let the top develop a small shoulder as it rolls off.
struct Tone {
    struct Stage {
        double g=0, k=0, inverse=0, bandMix=0, highMix=0;
        struct State { double a=0, b=0; } state[2];
        void set(double frequency,double damping,double band,double high) {
            g=frequency;
            k=damping;
            inverse=1/(1+g*(g+k));
            bandMix=band;
            highMix=high;
        }
        double run(double x,int channel) {
            auto& s=state[channel];
            double high=(x-(k+g)*s.a-s.b)*inverse;
            double band=s.a+g*high;
            s.a+=2*g*high;
            s.b+=2*g*band;
            return x+bandMix*band+highMix*high;
        }
    } body, top;
    double rate=0, alpha=0, target=0, tilt=0, bodyG=0, targetG=0;
    void tune(double t,double g) {
        tilt=t;
        body.set(bodyG,1.5,-.18*t*1.5,0);
        // The shelf's high-frequency amplitude is r squared.
        double r=1+t*(t<0?.80:.35);
        double k=std::sqrt(2.)+.38*std::min(0.,t);
        top.set(g,k,k*(r-1),r*r-1);
    }
    void set(double dial,double sampleRate) {
        double t=std::clamp((dial-5)*.2,-1.,1.);
        if (rate==sampleRate && target==t) return;
        target=t;
        auto warp=[&](double hz) { return std::tan(3.141592653589793*std::min(.4,hz/sampleRate)); };
        targetG=warp(2050+(t<0?1050:150)*t);
        if (rate!=sampleRate) {
            rate=sampleRate;
            alpha=1-std::exp(-1/(.012*rate));
            bodyG=warp(330);
            tune(t,targetG);
        }
    }
    void tick(double& left,double& right) {
        if (tilt!=target) {
            if (std::abs(tilt-target)<1e-7) {
                if (target==0) { body={}; top={}; }
                tune(target,targetG);
            } else tune(tilt+alpha*(target-tilt),top.g+alpha*(targetG-top.g));
        }
        if (tilt==0) return;
        left=top.run(body.run(left,0),0);
        right=top.run(body.run(right,1),1);
    }
};
}
