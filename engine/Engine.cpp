#include "Engine.h"
#include <algorithm>
#include <cmath>

namespace condense {
namespace {
constexpr float kFloorDb = -100.0f;
constexpr float kDbFloorAmp = 1.0e-8f;
float clampf(float v, float lo, float hi) noexcept { return std::max(lo, std::min(hi, v)); }
float dbToAmp(float db) noexcept { return std::pow(10.0f, db * 0.05f); }
float ampToDb(float a) noexcept { return 20.0f * std::log10(std::max(a, kDbFloorAmp)); }
float coeff(float ms, double sr) noexcept {
    const float samplesMs = std::max(0.01f, ms) * static_cast<float>(sr * 0.001);
    return std::exp(-1.0f / samplesMs);
}
float transfer(const Params& p, float inputDb) noexcept {
    const float over=inputDb-p.threshold;
    float knee=clampf(p.knee,0,24);
    const float slope=1.0f-1.0f/clampf(p.ratio,1,20);
    if(p.style==3) {
        // Integrate a linear GR slope. Output slope stays in [1/ratio, 1].
        const float span=12.f+.5f*knee;
        const float x=std::max(0.f,over+.5f*knee);
        const float area=x<span ? .5f*x*x/span : x-.5f*span;
        return std::min(p.range,slope*area);
    }
    if(p.style==1) knee*=.72f; else if(p.style==2) knee*=1.25f;
    float gr=0;
    if (knee>0 && over > -knee*0.5f && over < knee*0.5f) {
        const float x=over+knee*0.5f;
        gr=slope*x*x/(2.0f*knee);
    } else if (over>=knee*0.5f || knee==0) gr=std::max(0.0f,over)*slope;
    return clampf(gr,0,clampf(p.range,0,60));
}
// First-order antiderivative averaging on the nonlinear residual only.
// The dry path and linear part of the wet signal remain sample aligned.
double fetResidual(double x, double previous) noexcept {
    const double midpoint=(x+previous)*.5;
    const double delta=x-previous;
    if(std::abs(delta)<1.e-5)
        return .5*std::tanh(2*midpoint)-midpoint;
    const auto primitive=[](double v) {
        const double a=2*std::abs(v);
        return .25*(a+std::log1p(std::exp(-2*a)));
    };
    return (primitive(x)-primitive(previous))/delta-midpoint;
}
float lerp(float a,float b,float t) noexcept { return a+(b-a)*t; }
// One NaN or infinity would stay in the filters and averages for ever. The +120 dB
// limit is out of reach of real signals, which pass through unchanged.
float sane(float x) noexcept { return std::isfinite(x) ? clampf(x,-1.e6f,1.e6f) : 0.f; }
bool sameReduction(const Params& a,const Params& b) noexcept {
    return a.style==b.style && a.threshold==b.threshold && a.ratio==b.ratio
        && a.attack==b.attack && a.release==b.release && a.knee==b.knee && a.range==b.range
        && a.external==b.external && a.hpOn==b.hpOn && a.lpOn==b.lpOn
        && (!a.hpOn || a.hp==b.hp) && (!a.lpOn || a.lp==b.lp);
}
}

float reduction(const Params& p, float db) noexcept { return transfer(p, db); }

// RBJ low/high-pass biquads, Q = 1/sqrt(2). Coefficients shared by the two keys.
void Engine::Filter::tune(double hz,double rate,bool high) noexcept {
    hz=std::min(hz,.49*rate);
    if(frequency==hz) return;
    frequency=hz;
    const double w=6.283185307179586*hz/rate;
    const double c=std::cos(w), alpha=std::sin(w)*.7071067811865476;
    const double norm=1/(1+alpha);
    b0=b2=.5*(high?1+c:1-c)*norm;
    b1=(high?-2:2)*b0;
    a1=-2*c*norm;
    a2=(1-alpha)*norm;
}
float Engine::Filter::tick(float x,BiquadState& state) const noexcept {
    const double y=b0*x+state.z1;
    state.z1=b1*x-a1*y+state.z2;
    state.z2=b2*x-a2*y;
    return float(y);
}

void Engine::prepare(double sampleRate) noexcept {
    sampleRate_=std::max(8000.0,sampleRate);
    reset();
}
void Engine::reset() noexcept {
    hp_={}; lp_={};
    channel_={}; smoothed_=Params{}; initialized_=false;
    opticalMix_=fetMix_=0;
    bypassMix_=listenMix_=autoMix_=colour_=0;
    power_=envelope_=opticalSlow_=0;
}

void Engine::restartEstimate(const Params& p) noexcept {
    dryPower_=wetPower_=autoDb_=autoAge_=0;
    estimated_=p;
}

Meter Engine::process(float* const* audio, int channels, const float* const* side,
                      int sideChannels, int samples, const Params& target) noexcept {
    Meter meter{};
    if (!audio || samples<=0 || channels<=0) return meter;
    channels=std::min(channels,2);
    const bool listen=target.listen && !target.bypass;
    const float drive=target.style==1 ? .085f : (target.style==3 ? .025f : 0.f);
    if (!initialized_) {
        smoothed_=target;
        opticalMix_=target.style==2; fetMix_=target.style==1;
        bypassMix_=target.bypass; listenMix_=listen; autoMix_=target.autoGain; colour_=drive;
        // Settings changed while stopped: the previous estimate no longer applies.
        if(!sameReduction(estimated_,target)) restartEstimate(target);
        initialized_=true;
    }
    const float step=float(1.0/(.005*sampleRate_));
    const float smoothing=1-coeff(8,sampleRate_);
    const double rmsStep=-std::expm1(-1.0/(.012*sampleRate_));
    const double chargeStep=-std::expm1(-1.0/(.35*sampleRate_));
    const double autoStep=-std::expm1(-1.0/(2*sampleRate_));
    const auto ramp=[step](float& x,float goal) { x+=clampf(goal-x,-step,step); };
    bool changed=!sameReduction(estimated_,target), measured=false;
    float peakIn=0,peakOut=0,peakDet=0,peakGr=0;
    auto& p=smoothed_;
    p.style=target.style; p.hpOn=target.hpOn; p.lpOn=target.lpOn;
    for (int i=0;i<samples;++i) {
        const auto smooth=[smoothing](float& x,float goal) {
            const float next=x+(goal-x)*smoothing;
            x=next==x ? goal : next;
        };
        smooth(p.threshold,target.threshold); smooth(p.ratio,target.ratio);
        smooth(p.attack,target.attack); smooth(p.release,target.release);
        smooth(p.knee,target.knee); smooth(p.range,target.range);
        smooth(p.mix,target.mix); smooth(p.makeup,target.makeup); smooth(p.output,target.output);
        smooth(p.hp,target.hp); smooth(p.lp,target.lp); smooth(colour_,drive);
        ramp(bypassMix_,target.bypass); ramp(listenMix_,listen); ramp(autoMix_,target.autoGain);
        // Measure new settings afresh, but only while the correction is inaudible.
        if(changed && ((!target.autoGain && autoMix_<=0) || (target.bypass && bypassMix_>=1))) {
            restartEstimate(target); changed=false;
        }
        float inputPeak=0, keyPeak=0, det[2]{};
        for(int c=0;c<channels;++c) {
            audio[c][i]=sane(audio[c][i]);
            inputPeak=std::max(inputPeak,std::abs(audio[c][i]));
        }
        // A stereo key can drive a mono track. A mono key is mirrored for stereo monitoring.
        const int keys=target.external ? std::clamp(sideChannels,1,2) : channels;
        if(p.hpOn) hp_.tune(p.hp,sampleRate_,true);
        if(p.lpOn) lp_.tune(p.lp,sampleRate_,false);
        for(int c=0;c<keys;++c){
            const float key=target.external ? (side && c<sideChannels && side[c] ? sane(side[c][i]) : 0.f) : audio[c][i];
            auto& state=channel_[c];
            det[c]=key;
            if(p.hpOn) det[c]=hp_.tick(det[c],state.hp); else state.hp={};
            if(p.lpOn) det[c]=lp_.tick(det[c],state.lp); else state.lp={};
            keyPeak=std::max(keyPeak,std::abs(det[c]));
        }
        if(keys==1) det[1]=det[0];
        power_+=(double(keyPeak)*keyPeak-power_)*rmsStep;
        const float level=p.style>=2 ? float(std::sqrt(power_)) : keyPeak;
        const float wanted=transfer(p,ampToDb(level));
        // The slow cell charges over sustained passages and discharges over
        // several release periods. Keep it warm across style changes.
        const double slowStep=wanted>opticalSlow_ ? chargeStep : 1-coeff(6*p.release,sampleRate_);
        opticalSlow_+=(wanted-opticalSlow_)*slowStep;
        ramp(opticalMix_,p.style==2);
        ramp(fetMix_,p.style==1);
        float attack=p.attack,release=p.release;
        if(p.style==1){
            attack=.016f+.20f*attack;
            release*=.62f*(1.f+std::min(1.f,float(envelope_/18))*.35f);
        } else if(p.style==2){
            attack*=1.2f;
            release*=.65f;
        } else if(p.style==3){ attack*=1.35f; release*=1.35f; }
        envelope_+=(wanted-envelope_)*(1-coeff(wanted>envelope_?attack:release,sampleRate_));
        const float tail=float(std::max(0.,opticalSlow_-envelope_));
        const float gr=float(envelope_)+.58f*opticalMix_*tail;
        // Estimate energy lost on the wet path before manual gain and Mix.
        // Freeze both accumulators and the correction while the programme is silent.
        // Keep estimating while Auto Gain is off or bypassed: a frozen estimate would
        // come back as a gain jump. The averaging window starts at about a third of the
        // elapsed time and widens to 2 s, so a new estimate settles within a second.
        const float attenuation=dbToAmp(-gr);
        if(inputPeak>.00031623f) {
            measured=true;
            double energy=0;
            for(int c=0;c<channels;++c) energy+=double(audio[c][i])*audio[c][i];
            energy=std::min(energy,16.); // A glitch must not dominate the average for minutes.
            const double elapsed=1/sampleRate_;
            const double settle=std::max(autoStep,std::min(1.,3*elapsed/(autoAge_+.1)));
            autoAge_=std::min(autoAge_+elapsed,10.);
            dryPower_+=(energy-dryPower_)*settle;
            wetPower_+=(energy*attenuation*attenuation-wetPower_)*settle;
            const double correction=10*std::log10(dryPower_/std::max(wetPower_,1e-20));
            autoDb_+=(std::clamp(correction,0.,12.)-autoDb_)*settle;
        }
        const float gain=attenuation*dbToAmp(float(autoDb_)*autoMix_+p.makeup);
        const float outGain=dbToAmp(p.output);
        const float amount=colour_*clampf(gr/12,0,1);
        for(int c=0;c<channels;++c){
            const float dry=audio[c][i];
            float colored=dry;
            if(amount>0) {
                const float direct=fetMix_<1 ? .5f*std::tanh(2*dry)-dry : 0.f;
                const float averaged=fetMix_>0 ? float(fetResidual(dry,channel_[c].previous)) : 0.f;
                colored+=amount*lerp(direct,averaged,fetMix_);
            }
            channel_[c].previous=dry;
            const float processed=lerp(dry,colored*gain,p.mix*.01f)*outGain;
            const float monitor=channels==1 && keys==2 ? .5f*(det[0]+det[1]) : det[c];
            const float signal=lerp(processed,monitor,listenMix_);
            const float out=bypassMix_>=1 ? dry : lerp(signal,dry,bypassMix_);
            audio[c][i]=out;
            peakOut=std::max(peakOut,std::abs(out));
        }
        peakIn=std::max(peakIn,inputPeak); peakDet=std::max(peakDet,keyPeak); peakGr=std::max(peakGr,gr);
    }
    // Off or bypassed, a change stays pending until the estimate restarts.
    if(measured && target.autoGain && !target.bypass) estimated_=target;
    const auto db=[](float v){return std::max(kFloorDb,ampToDb(v));};
    return {db(peakIn),db(peakDet),target.bypass?0.f:peakGr,db(peakOut),
            target.autoGain&&!target.bypass?float(autoDb_):0.f};
}
}
