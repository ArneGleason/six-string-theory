#pragma once
#include <cmath>
#include <iostream>
#include <iomanip>
#include <vector>
#include <stdexcept>

// Test host only. Measure audio, without reading the instrument's pitch state.
namespace pitchcheck {
constexpr int rate=48000, block=128;
constexpr double e4=329.62755691, b3=246.94165063;

// Find the peak of a Hann-windowed Fourier projection near a fundamental.
// A coarse scan keeps an unbent note inside the search for the small bends.
inline double frequency(const std::vector<double>& samples,double centre) {
    auto power=[&](double hz) {
        double sum=0,prev=0,coeff=2*std::cos(juce::MathConstants<double>::twoPi*hz/rate);
        for (double x:samples) {
            double next=x+coeff*sum-prev;
            prev=sum;
            sum=next;
        }
        return sum*sum+prev*prev-coeff*sum*prev;
    };
    double best=0,hz=0;
    for (int i=-15;i<=15;++i) {
        double p=power(centre+i);
        if (p>best) { best=p; hz=centre+i; }
    }
    if (!(best>1)) throw std::runtime_error("No measurable fundamental");
    double lo=hz-1,hi=hz+1;
    for (int k=0;k<24;++k) {
        double x=(2*lo+hi)/3,y=(lo+2*hi)/3;
        if (power(x)>power(y)) hi=y;
        else lo=x;
    }
    return (lo+hi)*.5;
}

struct Render {
    juce::AudioPluginInstance& plugin;
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> buffer{2,block};
    explicit Render(juce::AudioPluginInstance& p):plugin(p) {}
    void tick() {
        buffer.clear();
        plugin.processBlock(buffer,midi);
        midi.clear();
    }
    void start(bool pair) {
        midi.addEvent(juce::MidiMessage::noteOn(2,64,juce::uint8(95)),0);
        if (pair) midi.addEvent(juce::MidiMessage::noteOn(16,59,juce::uint8(95)),0);
    }
    void bend(int channel,int value) {
        midi.addEvent(juce::MidiMessage::pitchWheel(channel,value),0);
    }
    std::vector<double> capture(int rampSteps=0) {
        if (!rampSteps) for (int i=0;i<48;++i) tick(); // 128 ms for pitch glide
        std::vector<double> samples;
        for (int i=0;i<(rampSteps?rampSteps:150);++i) {
            if (rampSteps) bend(2,8193+i);
            tick();
            for (int n=0;n<block;++n)
                samples.push_back(.5*(buffer.getSample(0,n)+buffer.getSample(1,n)));
        }
        for (size_t i=0;i<samples.size();++i)
            samples[i]*=.5-.5*std::cos(juce::MathConstants<double>::twoPi*i/(samples.size()-1));
        return samples;
    }
    void stop() {
        midi.addEvent(juce::MidiMessage::controllerEvent(1,120,0),0);
        tick();
    }
};

inline bool measure(const char* label,const std::vector<double>& audio,double base,double cents,double tolerance=.5) {
    double hz=frequency(audio,base*std::exp2(cents/1200));
    double measured=1200*std::log2(hz/base);
    std::cout<<std::fixed<<std::setprecision(4)<<label<<","<<base<<","<<hz<<","<<cents<<","<<measured<<std::endl;
    return std::abs(measured-cents)<tolerance;
}

inline bool run(juce::AudioPluginInstance& plugin,juce::AudioProcessorParameter& mpe,
                juce::AudioProcessorParameter& quality) {
    Render r(plugin);
    bool ok=true;
    std::cout<<"case,reference_hz,measured_hz,expected_cents,measured_cents\n";
    constexpr int step=84; // round(0.49 * 8191 / 48)
    constexpr double small=4800.*step/8191;
    for (int eco:{0,1}) {
        std::cout<<(eco?"Economy":"Full")<<std::endl;
        quality.setValueNotifyingHost(float(eco));
        mpe.setValueNotifyingHost(1);
        r.start(true);
        auto initial=r.capture();
        double high=frequency(initial,e4),low=frequency(initial,b3);
        ok &= measure("centre",initial,e4,0);
        ok &= measure("second centre",initial,b3,0);
        // The window over the moving pitch should peak near the midpoint.
        // Allow 3 cents for the 8 ms glide and envelope variation.
        auto ramp=r.capture(step);
        ok &= measure("ch2 during ramp",ramp,high,small*.5,3);
        ok &= measure("ch16 during ramp",ramp,low,0);
        auto bent=r.capture();
        ok &= measure("ch2 ramp up",bent,high,small);
        ok &= measure("ch16 held",bent,low,0);
        r.bend(16,8192-2048);
        auto both=r.capture();
        ok &= measure("ch2 held",both,high,small);
        ok &= measure("ch16 down",both,low,-1200);
        r.bend(2,8192);
        r.bend(16,8192);
        auto reset=r.capture();
        ok &= measure("return",reset,high,0);
        r.stop();
        for (int direction:{1,-1}) {
            r.start(false);
            r.tick();
            r.bend(2,direction>0?16383:0);
            ok &= measure(direction>0?"ch2 upper limit":"ch2 lower limit",r.capture(),high,direction*4800.);
            r.bend(2,8192);
            r.stop();
        }
        // Wire Bloom's global Up is 6 st, with 35% spread on high E.
        r.start(false);
        r.bend(1,8192+step);
        ok &= measure("ch1 global",r.capture(),high,small/8*1.01925);
        r.bend(1,8192);
        r.stop();
        mpe.setValueNotifyingHost(0);
        r.start(true);
        r.bend(2,8192+step);
        auto shared=r.capture();
        ok &= measure("MIDI high E",shared,high,small/8*1.01925);
        ok &= measure("MIDI B",shared,low,small/8*1.01225);
        r.bend(2,8192);
        r.stop();
    }
    return ok;
}
}
