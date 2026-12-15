#pragma once
#include "Bank.h"
#include <cmath>
#include <array>
#include <algorithm>

namespace sst {
constexpr double pi=3.141592653589793;
inline double sq(double x) { return x*x; }
inline double smooth(double x) {
    x=std::clamp(x,0.,1.);
    return x*x*(3-2*x);
}

// Independent accumulators shorten the dependency chain of each dot product.
template<int N>
inline double dot(const double* a,const double* b) {
    double lanes[4]{};
    for (int j=0;j<N;++j) lanes[j%4]+=a[j]*b[j];
    return (lanes[0]+lanes[1])+(lanes[2]+lanes[3]);
}

// Modal rectangular plate. A lossless rotation couples each bridge
// to either its own bank or the shared bank at its physical mount.
struct Plate {
    static constexpr int modes=24;
    struct Bank {
        double q[modes]{}, v[modes]{};
        bool live=false;
    } banks[6];
    double port[12]{}, c[modes]{}, s[modes]{}, read[modes]{};
    double shape[6][modes]{}, send[6]{}, reflect[6]{}, back[6]{};
    int count=0;
    double low=0;
    std::array<double,5> geometry{};
    Plate() {
        double norm=0;
        for (int k=0;k<12;++k) norm+=sq(port[k]=1/std::sqrt(1.+k));
        for (auto& x:port) x/=std::sqrt(norm);
    }
    void prepare(const Patch& p,double rate) {
        count=p.body==0 ? 0 : p.body==1 ? 1 : 6;
        if (!count) return;
        std::array<double,5> next{p.substance,p.size,p.thickness,p.spread,p.coupling};
        if (geometry==next) return;
        geometry=next;
        constexpr double materials[][5]={{8e9,550,.29,.009,4},{2.4e9,1150,.38,.032,7},{70e9,2700,.33,.00055,1.8}};
        int index=p.substance<50?0:1;
        double t=p.substance/50-index;
        auto interpolate=[&](int j) {
            double x=materials[index][j], y=materials[index+1][j];
            return j==2 || j==4 ? x+t*(y-x) : x*std::pow(y/x,t);
        };
        double E=interpolate(0), rho=interpolate(1), nu=interpolate(2);
        double loss=interpolate(3), edge=interpolate(4);
        double h=p.thickness*.001, w=p.size*.01;
        double factor=pi*.5*h*std::sqrt(E/(12*rho*(1-nu*nu)))/(w*w);
        for (int j=0;j<modes;++j) {
            int m=j%6+1,n=j/6+1;
            double hz=factor*(m*m+sq(n/.72));
            if (!j) low=hz;
            double band=1-smooth((hz/rate-.35)/.1);
            double angle=2*pi*std::min(.45,hz/rate);
            double decay=std::exp(-(edge+pi*hz*loss+500*(1-band))/rate);
            c[j]=std::cos(angle)*decay;
            s[j]=std::sin(angle)*decay;
            read[j]=band*std::sin(.31*pi*m)*std::sin(.46*pi*n);
            double row=band*std::sin(.39*pi*n);
            for (int i=0;i<6;++i)
                shape[i][j]=row*std::sin(pi*m*(.47+(i*.2-.5)*.0084*p.spread));
        }
        double mobility=std::clamp(std::sqrt(.6/(rho*h*w*w*.72)),.35,2.);
        double strength=600*std::pow(p.coupling*.01,1.5)*mobility/rate;
        for (int i=0;i<6;++i) {
            double norm=0;
            for (double x:shape[i]) norm+=x*x;
            double angle=strength*std::sqrt(norm);
            send[i]=norm?std::sin(angle)/std::sqrt(norm):0;
            reflect[i]=std::cos(angle)-1;
            back[i]=norm?reflect[i]/norm:0;
        }
    }
    void exchange(int i,double* q) {
        auto& b=banks[count==1?0:i];
        b.live=true;
        double x=dot<12>(q,port), y=dot<modes>(b.v,shape[i]);
        double dx=reflect[i]*x-send[i]*y, dy=send[i]*x+back[i]*y;
        for (int j=0;j<12;++j) q[j]+=dx*port[j];
        for (int j=0;j<modes;++j) b.v[j]+=dy*shape[i][j];
    }
    bool active() {
        bool active=false;
        for (int i=0;i<count;++i) {
            auto& b=banks[i];
            if (!b.live) continue;
            double peak=0;
            for (int j=0;j<modes;++j) peak=std::max(peak,sq(b.v[j])+sq(b.q[j]));
            if (peak<1e-24) b={};
            else active=true;
        }
        return active;
    }
    double tick() {
        double sum=0;
        for (int i=0;i<count;++i) {
            auto& b=banks[i];
            if (!b.live) continue;
            for (int j=0;j<modes;++j) {
                double x=b.q[j], y=b.v[j];
                b.q[j]=c[j]*x+s[j]*y;
                b.v[j]=c[j]*y-s[j]*x;
            }
            sum+=dot<modes>(b.v,read);
        }
        return sum;
    }
};
}
