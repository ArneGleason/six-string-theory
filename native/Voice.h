#pragma once
#include "Mapper.h"
#include "Plate.h"
#include <cstdint>

namespace sst {
struct Voice {
    Note note;
    int serial=0;
    double force=0, point=0, focus=0, feed=0, shiftNow=0, damperPoint=0;
    int fret=0, primary=0, modes=0, release=-1;
    int64_t age=0;
    bool sustained=false, stopped=false;
    double q[48]{}, v[48]{}, c[48]{}, s[48]{}, pickup[48]{};
    double reference=0, contact=0, share=0, left=0, right=0;
    double start=0, end=0, last=0, outgoing=0, bend=0;
    double lastBase=0, lastStiff=0, lastSpacing=0, lastCurve=0, lastShare=0;
    double cosine[48]{}, sine[48]{};
    bool live() const { return modes!=0; }
    void off() {
        sustained=false;
        if (release<0) release=0;
    }
    void strike(Note n,int f,const Patch& p,bool economy,double rate,int number) {
        serial=number;
        force=n.velocity*p.force/80;
        point=p.position*.01;
        bool carry=live() && note.key==n.key && fret==f && primary==(economy?16:32);
        outgoing=live()?last:0;
        note=n;
        fret=f;
        age=0;
        contact=0;
        stopped=sustained=false;
        release=-1;
        lastBase=0;
        primary=economy?16:32;
        modes=primary+(economy?7:13);
        // Zero padding for groups of eight, including after a quality change.
        for (int j=modes;j%8;++j) q[j]=v[j]=c[j]=s[j]=pickup[j]=0;
        start=std::round(p.delay*.001*rate);
        end=std::round((p.delay+p.duration)*.001*rate);
        double width=(p.source?.032:.012)+(100-p.edge)*.0006;
        double energy=0,side=0;
        for (int j=0;j<modes;++j) {
            int k=j<primary?j+1:j-primary+4;
            double impulse=std::sin(pi*k*p.position*.01)*std::exp(-.5*sq(width*k))*n.velocity*p.force/80;
            if (!carry) q[j]=v[j]=0;
            if (p.source) v[j]+=.37*impulse/std::sqrt(k);
            else q[j]+=.56*impulse/k;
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
    void prepare(int i,const Patch& p,double rate,int frames,double shift,bool touch) {
        constexpr double offsets[]={-.0042,.0037,-.0032,.0028,-.0024,.0022};
        constexpr double sharpness[]={38,32,26,18,14,11};
        double t=age/rate;
        if (p.damper==3 && age>=start) { stopped=true; off(); }
        bool engaged=touch || (age>=start && (p.damper==1 || (p.damper==2 && age<end)));
        contact+=((engaged?p.amount*.01:0)-contact)*(1-std::exp(-frames/(rate*.004)));
        if (contact<1e-6) contact=0;
        double drag=160*sq(contact);
        double offset=offsets[i]*std::pow(p.intonation*.01,1.15);
        double length=std::exp2(-fret/12.);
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
        damperPoint=p.point;
        double ring=.12*std::pow(200,p.ring*.01);
        double stop=release<0 || stopped?0:(p.damping?155:36)*smooth((release/rate+.003)/.024);
        double footprint=.08*sq(contact*contact*contact);
        share=.0022*p.sideModes;
        bool retune=base!=lastBase || stiff!=lastStiff || p.spacing!=lastSpacing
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
                pickup[j]=std::sin(.21*pi*k)*(1-smooth((hz/rate-.37)/.09));
                if (j>=primary) pickup[j]*=share;
                else if (j>=3 && j<3+modes-primary) pickup[j]*=1-share;
            }
            double loss=6.91/ring+.0003*(1+p.loss*.18)*k*k+.002*p.loss*(k-1);
            double feedback=0;
            if (drive) {
                double goal=target*.30*(std::exp(-sq(k-centre)/.42)+.075/std::pow(k,1.8));
                double e=sq(q[j])+sq(v[j]);
                feedback=drive*(std::min(loss,9.)+(independent?9*speed:4.5)*(goal-e)/(goal+e+1e-20));
            }
            double finger=drag?drag*(sq(std::sin(pi*k*p.point*.01))+footprint):0;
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
        double sample=.42*(primary==16?rotate<23>():rotate<45>());
        if (age<32) sample=outgoing+(sample-outgoing)*(age+1)/32.;
        ++age;
        return last=sample;
    }
};
}
