#include "Engine.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>

using condense::Engine;
using condense::Meter;
using condense::Params;

static Meter run(Engine& engine, Params const& p, int rate, int milliseconds, float level) {
    constexpr int block = 10;
    std::array<float, 1920> audio{};
    Meter meter{};
    const int frames = rate * milliseconds / 1000;
    for (int offset = 0; offset < frames; offset += block) {
        const int n = std::min(block, frames - offset);
        std::fill_n(audio.data(), n, level);
        float* channels[] = {audio.data()};
        meter = engine.process(channels, 1, nullptr, 0, n, p);
    }
    return meter;
}

static void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

int main() {
    constexpr float level = 0.5f;
    std::cout << "sample_rate,plateau_ms,gr_plateau_100ms_db,gr_plateau_500ms_db,gr_plateau_1000ms_db,gr_plateau_end_db,gr_silence_100ms_db,gr_silence_500ms_db,gr_silence_1000ms_db\n";
    for (int rate : {44100, 48000, 96000, 192000}) {
        Params p;
        p.style = 2;
        p.threshold = -30;
        p.ratio = 4;
        p.knee = 6;
        float shortTail=0;
        for (int plateau : {100, 3000}) {
            Engine engine;
            engine.prepare(rate);
            Meter at100{}, at500{}, at1000{}, end{};
            at100 = run(engine, p, rate, 100, level);
            if (plateau > 100) {
                at500 = run(engine, p, rate, 400, level);
                at1000 = run(engine, p, rate, 500, level);
                end = run(engine, p, rate, plateau - 1000, level);
            } else end = at100;
            const Meter s100 = run(engine, p, rate, 100, 0.0f);
            const Meter s500 = run(engine, p, rate, 400, 0.0f);
            const Meter s1000 = run(engine, p, rate, 500, 0.0f);
            require(std::isfinite(end.gr) && end.gr > 0.1f, "Optical plateau GR missing");
            require(s100.gr <= end.gr + 0.05f, "GR increased after silence");
            require(s500.gr <= s100.gr + 0.05f, "GR did not release by 500 ms");
            require(s1000.gr <= s500.gr + 0.05f, "GR did not release by 1000 ms");
            if(plateau==100) shortTail=s1000.gr;
            else require(s1000.gr>2*shortTail,"Sustained excitation must recover more slowly");
#ifndef BASELINE
            require(s100.gr < (plateau==100 ? 10.f : 14.f), "Initial recovery too slow");
            require(s1000.gr > (plateau==100 ? .9f : 3.f), "Lost optical tail");
#endif
            std::cout << rate << ',' << plateau << ',' << std::fixed << std::setprecision(5)
                      << at100.gr << ',' << at500.gr << ',' << at1000.gr << ','
                      << end.gr << ',' << s100.gr << ',' << s500.gr << ',' << s1000.gr << '\n';
        }
    }
}
