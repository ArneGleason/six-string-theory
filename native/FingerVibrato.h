#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sst {
// One gesture per sounding string. Depth is the maximum excursion in
// semitones. Rate is the nominal number of pushes per second.
struct FingerVibrato {
    struct Shape { double rate=0, depth=0, onset=0; };
    enum Source { idle, player, wheel };
    Source source=idle;
    double phase=0, delay=0, interval=1, crest=.5, height=0, offset=0;
    uint32_t seed=1, cycle=0;

    double vary() {
        seed^=seed<<13;
        seed^=seed>>17;
        seed^=seed<<5;
        return seed/2147483648.-1;
    }
    void nextStroke() {
        // Choose the timing and reach once per stroke. The first movement
        // searches for the note before the hand settles into a rhythm.
        double strength=cycle==0?.67:cycle==1?.92:.84;
        height=std::clamp(strength+.125*vary(),.50,1.);
        interval=(cycle==0?1.12:1.)+.085*vary()+.15*(height-.85);
        crest=.46+.105*vary();
        ++cycle;
    }
    // Tension rises roughly with squared sideways displacement. A string
    // already bent through 'held' semitones can only give that much back.
    static double excursion(double phase,double crest,double depth,double held) {
        double x=phase<crest?phase/crest:(1-phase)/(1-crest);
        x=x*x*(3-2*x);
        if (held>0) {
            double a=std::sqrt(held);
            double dx=(std::sqrt(std::max(0.,held-depth))-a)*x;
            return dx*(2*a+dx);
        }
        // Slight preload rounds the bottom of each straight-note push.
        const double a=std::sqrt(.045), dx=std::sqrt(1.045)-a;
        return depth*dx*x*(2*a+dx*x);
    }
    double move(Source next,Shape shape,int serial,int key,double age,double dt,double held) {
        if (shape.depth<=0) next=idle;
        if (next==idle) {
            source=idle;
            if (offset==0) return 0;
            offset*=std::exp(-dt/.012);
            if (std::abs(offset)<1.e-7) offset=0;
        } else {
            if (source!=next) {
                source=next;
                phase=0;
                cycle=0;
                seed=(uint32_t(serial)*2654435761u ^ uint32_t(key)*2246822519u ^ uint32_t(age*1000))|1u;
                delay=std::max(0.,shape.onset*(1+.08*vary())-age);
                nextStroke();
            }
            double wait=std::min(dt,delay);
            delay-=wait;
            phase+=shape.rate*(dt-wait)/interval;
            if (phase>=1) {
                double overshoot=(phase-1)*interval;
                nextStroke();
                phase=overshoot/interval;
            }
            double target=excursion(phase,crest,shape.depth*height,held);
            offset+=(target-offset)*(1-std::exp(-dt/.004));
        }
        return held>0?std::clamp(offset,-held,0.):std::max(0.,offset);
    }
};
}
