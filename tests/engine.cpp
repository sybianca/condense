#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <cstdlib>
#include <limits>
#include <vector>
using namespace condense;
void check(bool pass,const char* name) {
    if(!pass){ std::cerr<<"FAIL "<<name<<'\n'; std::exit(1); }
}
struct Rig {
    Engine engine;
    std::vector<float> l,r,key;
    explicit Rig(int rate=48000): l(rate), r(rate), key(rate) {engine.prepare(rate);}
    Meter run(Params p,float level=.5f,float sc=.75f,int block=512){
        std::fill(l.begin(),l.end(),level); std::fill(r.begin(),r.end(),level*.1f);
        std::fill(key.begin(),key.end(),sc);
        Meter m;
        for(int i=0;i<int(l.size());i+=block){
            float* main[]={l.data()+i,r.data()+i};
            const float* side[]={key.data()+i};
            m=engine.process(main,2,side,1,std::min(block,int(l.size())-i),p);
        }
        return m;
    }
};
int main(){
    Params p;
    check(std::abs(reduction(p,-6)-9)<.001f,"VCA 4:1");
    for(int style=0;style<4;++style){
        p.style=style;
        for(float knee:{0.f,6.f,24.f}){
            p.knee=knee; float last=0;
            for(int i=-6000;i<=0;i++){
                float gr=reduction(p,.01f*i);
                check(gr>=last-.001f && gr-last<.03f,"continuous knee");
                last=gr;
            }
        }
        for(int sr:{44100,48000,96000,192000}){
            Rig a(sr),b(sr);
            p.knee=6;
            auto m=a.run(p,.5f,0,1);
            b.run(p,.5f,0,2048);
            check(m.gr>1 && m.gr<=p.range,"compression");
            check(a.l==b.l,"block invariance");
            for(float x:a.l) check(std::isfinite(x),"finite");
            p.bypass=true;p.output=12;
            a.run(p);
            check(a.l.back()==.5f,"settled bypass");
            p.bypass=false;p.output=0;
        }
    }
    Rig rig; p=Params{};
    auto m=rig.run(p);
    check(std::abs(rig.l.back()*.1f-rig.r.back())<.00001f,"stereo link");
    const auto wet=rig.l.back();
    p.mix=25; rig.engine.reset();rig.run(p);
    check(std::abs(rig.l.back()-(.375f+.25f*wet))<.00001f,"linear parallel");
    p.mix=0;rig.engine.reset();rig.run(p);check(rig.l.back()==.5f,"dry");
    p.mix=100;p.external=true;rig.engine.reset();
    check(rig.run(p,.5f,0).gr==0,"silent external");
    check(rig.run(p,.5f,1).gr>m.gr,"external key");
    check(std::abs(rig.l.back()*.1f-rig.r.back())<.00001f,"mono key linked");
    p.hpOn=true;p.hp=200;rig.engine.reset();
    check(rig.run(p).gr<.1f,"HP rejects DC");
    p=Params{};p.autoGain=true;rig.engine.reset();m=rig.run(p);
    check(m.autoDb>0 && m.autoDb<=12,"bounded auto gain");
    check(std::abs(rig.run(p,0).autoDb-m.autoDb)<.02f,"hold during silence");
    p=Params{};p.range=2;rig.engine.reset();check(rig.run(p).gr<=2.001f,"range");
    p.bypass=true;p.output=12;rig.engine.reset();rig.run(p);
    check(rig.l.front()==.5f,"initial bypass");
    // One bad sample must not outlive itself, in the programme or in the key.
    for(float bad:{std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity(),
                   -std::numeric_limits<float>::infinity(),std::numeric_limits<float>::max()})
        for(int style=0;style<4;++style) for(bool external:{false,true}) {
            p=Params{};p.style=style;p.external=external;p.hpOn=p.lpOn=p.autoGain=true;p.hp=20;
            Engine clean,hit; clean.prepare(48000);hit.prepare(48000);
            float a=0,b=0,worst=0;
            for(int i=0;i<48000*2;++i) {
                const float x=.5f*float(std::sin(.0288*i));
                a=b=x; float keyA=x,keyB=x;
                if(i==24000) (external?keyB:b)=bad;
                float* mainA=&a;float* mainB=&b;const float* sideA=&keyA;const float* sideB=&keyB;
                clean.process(&mainA,1,&sideA,1,1,p);
                hit.process(&mainB,1,&sideB,1,1,p);
                if(i!=24000) check(std::isfinite(b),"finite after bad sample");
                if(i>=48000*2-4800) worst=std::max(worst,std::abs(a-b));
            }
            const bool huge=bad==std::numeric_limits<float>::max();
            check(huge || worst<.02f,"recovery after bad sample");
        }
    // Auto Gain on a steady 0.5 (-6 dB), 4.5 dB of reduction at a -12 dB threshold.
    const auto autoParams=[](float threshold,bool on){
        Params q;q.threshold=threshold;q.autoGain=on;return q;
    };
    const auto peak=[](const Rig& rig){float v=0;for(float x:rig.l)v=std::max(v,std::abs(x));return v;};
    {
        Rig a;
        const float first=a.run(autoParams(-12,true)).autoDb;
        for(int i=0;i<11;++i) a.run(autoParams(-12,true));
        const float settled=a.run(autoParams(-12,true)).autoDb;
        check(settled>3 && std::abs(first-settled)<.3f,"auto gain settles within one second");
        const float level=a.l.back();
        a.engine.reset();
        a.run(autoParams(-12,true));
        check(std::abs(20*std::log10(a.l.back()/level))<.05f,"auto gain survives reset");
        a.engine.prepare(48000);
        a.run(autoParams(-12,true));
        check(std::abs(20*std::log10(a.l.back()/level))<.05f,"auto gain survives prepare");
        a.engine.reset();
        check(a.run(autoParams(0,true)).autoDb<.2f && peak(a)<.52f,"changed while stopped");
    }
    for(bool bypass:{false,true}) {
        Rig a;
        for(int i=0;i<6;++i) a.run(autoParams(-36,true));
        auto idle=autoParams(0,bypass);idle.bypass=bypass;
        // Blocks shorter than the 5 ms fade, then two seconds to measure the new settings.
        for(int i=0;i<2;++i) a.run(idle,.5f,.75f,16);
        a.run(autoParams(0,true));
        check(peak(a)<.53f,"no stale auto gain jump");
    }
    std::cout<<"Engine checks passed\n";
}
