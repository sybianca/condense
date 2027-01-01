#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <cstdlib>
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
    std::cout<<"Engine checks passed\n";
}
