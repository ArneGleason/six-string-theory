#pragma once
#include "Bank.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sst {
// The demo has its own straight quarter-note reference, downstream of the
// guitar rig. A short pitched knock, a rim resonance and filtered noise
// give each scene a different accent without sampling or a second clock.
struct TourClick {
    struct Kit { double low, rim, skin, air, ring, level; };
    static constexpr Kit kits[]={
        { 91, 648,.47,.31,.064,1.00}, {159,1040,.17,.32,.039,.81},
        {111, 778,.51,.56,.043, .87}, {128,1190,.16,.22,.045,.80},
        {114, 448,.19,.24,.066, .80}, {126, 530,.24,.28,.053,.83},
        { 83, 384,.56,.42,.076,1.08}, { 98, 404,.48,.51,.069,.91},
        { 78, 718,.66,.55,.048,1.09}, {106, 887,.28,.42,.042,.86},
        {168, 643,.15,.27,.052, .76}, {141, 507,.09,.16,.083,.66},
        { 91, 482,.48,.33,.084, .89}, { 85, 621,.73,.81,.058,1.18},
        { 91, 648,.47,.31,.064,1.00}, {129, 444,.08,.13,.071,.68}
    };
    static_assert(sizeof(kits)/sizeof(Kit)*64+1==sizeof(tourSteps)/sizeof(double));
    bool enabled=true;
    int beat=0,age=0;
    uint32_t seed=0;
    double lp=0,slow=0,prev=0,mix=1;
    void seek(int section) {
        beat=16*std::max(0,section);
        age=0;
        mix=enabled?1.:0.;
    }
    void render(float* l,float* r,int frames,int64_t frame,double rate,double volume) {
        // Let the final harmonics ring on their own.
        constexpr int last=63*4;
        constexpr double accent[]={1,.8,.72,.84},fade[]={1,.71,.52,.39};
        constexpr double turn=6.283185307179586;
        while (frames>0 && beat<last) {
            const int64_t at=std::llround(tourSteps[beat*4]*rate);
            const int64_t next=std::llround(tourSteps[(beat+1)*4]*rate);
            if (frame>=next) { ++beat; age=0; continue; }
            const int n=int(std::min<int64_t>(frames,next-frame));
            const auto& k=kits[beat/16];
            const bool back=beat%2;
            const double tau=back?k.ring*.64:k.ring, duration=std::min(.29,6*tau);
            if (!age) {
                seed=373+beat*4*31;
                lp=slow=prev=0;
            }
            const double hz=(back?(k.skin>.4?185:k.low*1.6):k.low)*(beat%4==2?1.06:1);
            const double level=volume*.01*.18*k.level*accent[beat%4]*(beat/4==62?fade[beat%4]:1.);
            for (int j=0;j<n && frame+j-at<rate*duration;++j) {
                const double t=(frame+j-at)/rate;
                seed=seed*1664525u+1013904223u;
                const double noise=seed/2147483648.-1;
                lp+=.45*(noise-lp);
                slow+=.05*(lp-slow);
                const double hit=std::exp(-t/.002);
                const double wood=std::sin(turn*(k.rim*t+.085*(1-hit)))+.46*std::sin(turn*k.rim*1.618*t);
                const double knock=std::sin(turn*hz*(t+k.skin*.009*(1-std::exp(-t/.006))));
                const double head=(knock+.36*std::sin(turn*hz*1.57*t)*std::exp(-t/.022))*std::exp(-t/tau);
                const double brush=(lp-slow)*std::exp(-t/(back?.034:.013))*k.air*(back?1.55:.53);
                const double tap=(back?.37:.20)*wood*std::exp(-t/(back?.012:.006))+.65*(noise-prev)*hit;
                prev=noise;
                mix+=std::clamp(double(enabled)-mix,-1/(rate*.003),1/(rate*.003));
                const float x=float(level*mix*std::tanh(1.38*((back?.5:.72)*head+tap+brush))
                                    *std::min(1.,t/.00035)*std::min(1.,(duration-t)*200));
                l[j]+=x; r[j]+=x;
            }
            frame+=n; age+=n; l+=n; r+=n; frames-=n;
        }
    }
};
}
