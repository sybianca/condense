#include "Engine.h"
#include <cmath>
#include <complex>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace condense;
namespace {
constexpr double pi = 3.14159265358979323846;

void row(const char* name, double value) {
    std::cout << name << ',' << std::fixed << std::setprecision(7) << value << '\n';
}

float attackAt(double sr) {
    Engine engine;
    engine.prepare(sr);
    Params p;
    p.style = 1;
    p.external = true;
    p.threshold = -36.f;
    p.ratio = 4.f;
    p.knee = 0.f;
    p.attack = 10.f;
    float audioSample = .2f;
    float keySample = 0.f;
    float* audio = &audioSample;
    const float* key = &keySample;
    for (int i = 0; i < int(sr * .03); ++i)
        engine.process(&audio, 1, &key, 1, 1, p);
    keySample = .5f;
    Meter meter;
    const int count = int(sr * .01);
    for (int i = 0; i < count; ++i) {
        audioSample=.2f;
        meter = engine.process(&audio, 1, &key, 1, 1, p);
    }
    const float wanted = reduction(p, 20.f * std::log10(keySample));
    return meter.gr / wanted;
}

double aliasAmplitude(int style, double sr, double freq=11000.) {
    Engine engine;
    engine.prepare(sr);
    Params p;
    p.style = style;
    p.external = true;
    p.threshold = -36.f;
    p.ratio = 4.f;
    p.knee = 0.f;
    p.attack = 1.f;
    p.release = 20.f;

    const int warm = int(sr * .2);
    const int count = int(sr);
    std::vector<float> audio(size_t(warm + count));
    std::vector<float> key(audio.size(), .8f);
    for (int i = 0; i < warm + count; ++i)
        audio[size_t(i)] = float(.8 * std::sin(2.0 * pi * freq * i / sr));
    float* channel = audio.data();
    const float* side = key.data();
    engine.process(&channel, 1, &side, 1, warm, p);
    channel = audio.data() + warm;
    side = key.data() + warm;
    engine.process(&channel, 1, &side, 1, count, p);
    // At 48 kHz, the third harmonic (33 kHz) folds to 15 kHz.
    const double aliasFreq = 3.0 * freq - sr;
    std::complex<double> sum{};
    for (int i = 0; i < count; ++i) {
        const double phase = 2.0 * pi * aliasFreq * i / sr;
        sum += double(audio[size_t(warm + i)]) * std::complex<double>(std::cos(phase), -std::sin(phase));
    }
    return 2.0 * std::abs(sum) / count;
}
}

int main() {
    std::cout << "metric,value\n";
    for (double sr : {48000.0, 96000.0}) {
        const double attack = attackAt(sr);
        row(sr == 48000.0 ? "fet_attack_fraction_48k" : "fet_attack_fraction_96k", attack);
#ifdef BASELINE
        constexpr double tau=.0035;
#else
        constexpr double tau=.002016;
#endif
        if (!std::isfinite(attack) || std::abs(attack - (1.0 - std::exp(-.01 / tau))) > .015)
            throw std::runtime_error("FET attack envelope out of range");
    }
    const double plain = aliasAmplitude(0, 48000.0);
    const double fet = aliasAmplitude(1, 48000.0);
    row("alias_15k_style0_48k", plain);
    row("alias_15k_fet_48k", fet);
    const double audible=aliasAmplitude(1,48000.,1000.);
    row("third_3k_fet_48k",audible);
    if (!std::isfinite(fet) || plain>1.e-7 || !(audible>.00025 && audible<.0004))
        throw std::runtime_error("Missing or unexpected coloration");
#ifndef BASELINE
    if(fet>.00006) throw std::runtime_error("Excessive third harmonic alias");
#endif
}
