#include "Engine.h"
#include <iostream>
#include <vector>
#include <cstdlib>
// Offline diagnostic: 48 kHz mono float32 frames on stdin/stdout.
int main(int argc,char** argv){
    if(argc!=2) return 1;
    condense::Params p;
    p.style=std::atoi(argv[1]);
    p.threshold=-24;p.ratio=4;p.attack=10;p.release=150;
    condense::Engine e;e.prepare(48000);
    std::vector<float> x(512);
    for(;;){
        std::cin.read(reinterpret_cast<char*>(x.data()),x.size()*sizeof(float));
        auto n=std::cin.gcount();
        if(!n) break;
        float* audio=x.data();
        if(p.style>=0)e.process(&audio,1,nullptr,0,int(n/sizeof(float)),p);
        std::cout.write(reinterpret_cast<char*>(x.data()),n);
    }
}
