#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <vector>
#include <stdexcept>
using namespace condense;

static void measure(const char* name,double value,double target,double tolerance){
    std::cout<<name<<","<<std::fixed<<std::setprecision(5)<<value<<"\n";
#ifndef BASELINE
    if(!std::isfinite(value)||std::abs(value-target)>tolerance) throw std::runtime_error(name);
#endif
}
static double cutoff(int rate,float hz,bool high){
    Params p;
    p.listen=true;p.hpOn=high;p.lpOn=!high;
    if(high)p.hp=hz;else p.lp=hz;
    Engine e;e.prepare(rate);
    std::vector<float> signal(rate);
    for(int i=0;i<rate;++i) signal[i]=float(std::sin(6.283185307179586*hz*i/rate));
    float* channel=signal.data();
    e.process(&channel,1,nullptr,0,rate,p);
    double sum=0;
    for(int i=rate/2;i<rate;++i) sum+=double(signal[i])*signal[i];
    return 10*std::log10(4*sum/rate);
}
int main(){
    std::cout<<"metric,value\n";
    Params p;p.style=3;p.threshold=-36;p.ratio=20;p.knee=24;
    double worst=0;
    for(int i=0;i<=6000;++i){
        float x=-60+.01f*i;
        worst=std::max(worst,double(reduction(p,x+.01f)-reduction(p,x))-.01);
    }
    measure("max_output_drop_per_0.01dB",worst,0,1e-5);
    for(int sr:{44100,48000,96000,192000}){
        std::cout<<"sample_rate,"<<sr<<"\n";
        measure("hp_100_dB",cutoff(sr,100,true),-3.0103,.005);
        measure("lp_8000_dB",cutoff(sr,8000,false),-3.0103,.005);
        Engine e;e.prepare(sr);
        p=Params{};p.autoGain=true;
        float sample=.5f;float* a=&sample;
        Meter m;
        for(int i=0;i<12*sr;++i){
            sample=.5f;m=e.process(&a,1,nullptr,0,1,p);
            if(i==sr/100-1)measure("attack_10ms_fraction",m.gr/reduction(p,20*std::log10(.5f)),1-std::exp(-1.),.002);
        }
        measure("auto_12s_error_dB",20*std::log10(sample/.5),0,.1);
        const auto held=m.autoDb;
        for(int i=0;i<sr;++i){sample=0;m=e.process(&a,1,nullptr,0,1,p);}
        measure("auto_silence_drift_dB",m.autoDb-held,0,.001);
    }
    // Pulse train and independent 90 Hz key. RMS measured over the last four seconds.
    for(int style=0;style<4;++style){
        Engine e;e.prepare(48000);
        p=Params{};p.style=style;p.autoGain=true;p.threshold=-22;
        double dry=0,wet=0;
        std::vector<float> block(480);
        for(int frame=0;frame<1600;++frame){
            for(int j=0;j<480;++j){
                const double t=frame*.01+j/48000.;
                block[j]=float(.65*std::sin(6.283185307179586*220*t)*std::exp(-14*std::fmod(t,.5)));
                if(frame>=1200) dry+=block[j]*block[j];
            }
            auto* audio=block.data();
            e.process(&audio,1,nullptr,0,480,p);
            if(frame>=1200) for(float x:block) wet+=x*x;
        }
        std::cout<<"burst_style,"<<style<<"\n";
        measure("burst_rms_error_dB",10*std::log10(wet/dry),0,.4);
    }
    for(bool compensate:{false,true}){
        Engine e;e.prepare(48000);
        p=Params{};p.external=true;p.attack=2;p.release=120;p.autoGain=compensate;p.threshold=-24;
        double high=0,low=0;
        for(int i=0;i<48000*16;++i){
            const double t=i/48000.;
            float x=.12f, k=float(.8*std::sin(6.283185307179586*90*t)*std::exp(-35*std::fmod(t,.5)));
            float* main=&x;const float* key=&k;
            e.process(&main,1,&key,1,1,p);
            if(i>=48000*15){ high=std::max(high,double(x));low=low==0?x:std::min(low,double(x)); }
        }
        measure(compensate?"duck_depth_auto_dB":"duck_depth_dB",20*std::log10(high/low),13,4);
    }
#ifndef BASELINE
    for(int style=0;style<4;++style)for(float ratio:{1.f,2.f,4.f,20.f})for(float knee:{0.f,6.f,24.f}){
        p.style=style;p.ratio=ratio;p.knee=knee;p.threshold=-36;
        float prev=0;
        for(int i=0;i<=6000;++i){
            const auto v=reduction(p,-60+.01f*i);
            if(v<prev-.00001f || v>prev+.01001f)throw std::runtime_error("non-monotone transfer");
            prev=v;
        }
    }
#endif
}
