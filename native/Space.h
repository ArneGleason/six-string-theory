#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace sst {
// Eight delay lines, sized once at prepareToPlay. Resetting age invalidates
// old taps without clearing memory in the render callback.
struct Space {
    struct Line {
        std::vector<float> data;
        int length=0, early=0, index=0;
        double low=0, gain=0;
    } lines[8];
    static constexpr double paths[]={23.17,26.89,29.81,32.71,36.53,39.43,43.13,47.47};
    double rate=48000, amount=0, mix=0, absorb=0;
    int room=0, next=0, age=0, tail=0, life=0;
    void prepare(double sr) {
        rate=sr;
        for (int i=0;i<8;++i) lines[i].data.resize(size_t(std::ceil(rate*paths[i]*.0015)));
        reset();
    }
    void reset(bool silent=true) {
        room=next;
        tail=age=0;
        mix=room && silent?amount:0;
        if (!room) return;
        constexpr double rooms[][3]={{.36,.32,4100},{.62,.77,5700},{1,1.55,6900},{1.46,3.1,7700}};
        auto& props=rooms[room-1];
        absorb=1-std::exp(-6.283185307179586*props[2]/rate);
        life=int(std::ceil(rate*props[1]*1.6));
        for (int i=0;i<8;++i) {
            auto& l=lines[i];
            l.length=std::max(1,int(std::round(paths[i]*rate*props[0]*.001)));
            l.early=std::max(1,int(std::round(l.length*(.32+.043*i))));
            l.index=0;
            l.low=0;
            l.gain=std::pow(.001,l.length/(rate*props[1]))/std::sqrt(8.);
        }
    }
    void set(int id,double wet,bool silent=true) {
        amount=wet;
        next=wet?id:0;
        if (!tail) reset(silent);
    }
    void tick(double& left,double& right,bool signal) {
        if (signal) tail=life;
        if (!tail) return;
        double step=1/(rate*.024);
        mix+=std::clamp((room==next?amount:0)-mix,-step,step);
        if (mix<=0) { reset(false); return; }
        double wl=0,wr=0,h[8];
        for (int j=0;j<8;++j) {
            auto& l=lines[j];
            int tap=l.index-l.early;
            double x=age<l.length?0:l.data[l.index];
            double early=age<l.early?0:l.data[tap<0?tap+l.length:tap];
            h[j]=l.low+=absorb*(x-l.low);
            double v=.68*l.low+.32*early;
            wl+=(j&2)?-v:v;
            wr+=(j&4)?-v:v;
        }
        for (int stride=1;stride<8;stride*=2) for (int i=0;i<8;i+=2*stride)
            for (int j=i;j<i+stride;++j) {
                double a=h[j],b=h[j+stride];
                h[j]=a+b;
                h[j+stride]=a-b;
            }
        for (int j=0;j<8;++j) {
            auto& l=lines[j];
            double input=signal?(j&1?right:left)*(j&2?-.5:.5):0;
            l.data[l.index]=float(input+l.gain*h[j]);
            if (++l.index==l.length) l.index=0;
        }
        if (age<lines[7].length) ++age;
        double dry=1-mix*mix;
        left=left*dry+(wl+.19*wr)*.44*mix;
        right=right*dry+(wr+.19*wl)*.44*mix;
        if (!signal && --tail==0) reset();
    }
};
}
