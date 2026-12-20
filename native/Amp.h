#pragma once
#include <algorithm>
#include <cmath>

namespace sst {
// One stereo combo. Restrict the bass before clipping, soften the power
// stage under sustained load and roll off the top through the cabinet.
// All state is local to the instrument. No IR files or model loader.
struct Amp {
    struct Band {
        struct Memory { double a=0,b=0; };
        double g=0,k=0,inverse=0,mix=0;
        void set(double hz,double q,double gain,double sr) {
            g=std::tan(3.141592653589793*std::min(hz/sr,.42));
            k=1/q;
            inverse=1/(1+g*(g+k));
            mix=k*gain;
        }
        double run(double x,Memory& s) const {
            double high=(x-(k+g)*s.a-s.b)*inverse;
            double band=s.a+g*high;
            s.a+=2*g*high;
            s.b+=2*g*band;
            return x+mix*band;
        }
    } box, hollow, presence, breakup;
    struct Channel {
        double bass=0, previous=0, dc=0, pole1=0, pole2=0, cone=0, edge=0;
        Band::Memory box,hollow,presence,breakup;
    } channels[2];
    double rate=0, amount=0, target=0, drive=1, makeup=1, blend=0;
    double low=0, blockDC=0, speaker=0, coneHz=0, edgeHz=0;
    double sag=0, attack=0, release=0, glide=0;
    void gain(double a) {
        amount=a;
        blend=std::min(1.,a*2.);
        double d=a*.1;
        drive=1+3*d+38*d*d*d;
        makeup=.78*(1+.85*d*d)/std::pow(drive,.67);
    }
    void set(double setting,double sampleRate) {
        target=std::clamp(setting,0.,10.);
        if (rate==sampleRate) return;
        rate=sampleRate;
        auto pole=[&](double hz){return 1-std::exp(-6.283185307179586*hz/rate);};
        // Nonlinear stages and anti-alias filter run at four times host rate.
        // Fixed small cab voicing. The peaks are wide so they colour a
        // range of notes without whistling at one particular pitch.
        box.set(112,1.18,.42,rate);
        hollow.set(510,1.16,-.32,rate);
        presence.set(1780,1.32,.41,rate);
        breakup.set(3180,2.1,.26,rate);
        low=pole(185);
        blockDC=pole(42./4);
        speaker=pole(4100./4);
        coneHz=pole(600);
        edgeHz=pole(1950);
        attack=pole(19);
        release=pole(1.75);
        glide=pole(15);
        gain(target);
    }
    double process(Channel& c,double x,double supply) const {
        c.bass+=low*(x-c.bass);
        double input=drive*(x-(.34+.044*amount)*c.bass);
        double step=(input-c.previous)*.25;
        for (int j=1;j<=4;++j) {
            double pre=std::tanh(c.previous+step*j+.14)-.139092447878458;
            c.dc+=blockDC*(pre-c.dc);
            double power=std::tanh((pre-c.dc)*1.46*supply);
            c.pole1+=speaker*(power-c.pole1);
            c.pole2+=speaker*(c.pole1-c.pole2);
        }
        c.previous=input;
        c.cone+=coneHz*(c.pole2-c.cone);
        c.edge+=edgeHz*(c.pole2-c.edge);
        double cab=c.pole2+.74*(c.edge-c.cone)-.21*(c.pole2-c.edge);
        cab=hollow.run(box.run(cab,c.box),c.hollow);
        cab=breakup.run(presence.run(cab,c.presence),c.breakup);
        return x+blend*(cab*makeup-x);
    }
    void tick(double& l,double& r) {
        if (amount!=target) {
            gain(std::abs(amount-target)<1e-5?target:amount+glide*(target-amount));
            if (amount==0) { channels[0]=channels[1]={}; sag=0; }
        }
        if (amount==0) return;
        double load=std::min(1.,drive*.5*(std::abs(l)+std::abs(r)));
        sag+=(load-sag)*(load>sag?attack:release);
        double supply=1-.36*sag;
        l=process(channels[0],l,supply);
        r=process(channels[1],r,supply);
    }
};
}
