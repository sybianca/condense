#include "Processor.h"
#include <iostream>
#include <cmath>

static void check(bool valid,const char* message) {
    if(!valid) { std::cerr<<message<<'\n'; std::exit(1); }
}
int main(int argc,char** argv){
    juce::ScopedJuceInitialiser_GUI gui;
    condense::Processor p;
    check(p.getBypassParameter()!=nullptr,"Bypass missing");
    for(int i=0;i<6;i++) {
        p.loadPreset(i);
        check(p.getCurrentProgram()==i,"Preset mismatch");
    }
    p.loadPreset(1);
    juce::MemoryBlock state;
    p.monitoring=true;
    p.getStateInformation(state);
    p.loadPreset(3);
    p.monitoring=true;
    p.setStateInformation(state.getData(),int(state.getSize()));
    check(p.params().style==1 && p.params().mix==25 && !p.params().listen,"Restore failed");
    auto layout=p.getBusesLayout();
    layout.inputBuses.set(1,juce::AudioChannelSet::mono());
    check(p.setBusesLayout(layout),"Sidechain rejected");
    p.loadPreset(4);
    p.prepareToPlay(48000,2048);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> audio(3,2048);
    for(int i=0;i<2048;i++) {
        audio.setSample(0,i,.3f); audio.setSample(1,i,.3f); audio.setSample(2,i,.9f);
    }
    p.processBlock(audio,midi);
    check(audio.getSample(0,2000)<.2f && audio.getSample(2,2000)==.9f,"Sidechain routing");
    condense::Meter m; int count=0;
    while(p.popMeter(m))++count;
    check(count==4,"Meter cadence");
    p.loadPreset(0);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
    check(editor && editor->getWidth()==1000,"Editor layout");
    if(argc>1) {
        juce::AudioBuffer<float> signal(3,480);
        for(int i=0;i<400;++i) {
            for(int j=0;j<480;++j){
                const auto t=(480*i+j)/48000.;
                const auto v=float(.64*std::exp(-std::fmod(t,.5)*15)*std::sin(2*3.14159265*155*t));
                signal.setSample(0,j,v); signal.setSample(1,j,v); signal.setSample(2,j,0);
            }
            p.processBlock(signal,midi);
            if(i%100==99) juce::Timer::callPendingTimersSynchronously();
        }
        juce::Thread::sleep(100);
        juce::Timer::callPendingTimersSynchronously();
        auto image=editor->createComponentSnapshot(editor->getLocalBounds());
        juce::FileOutputStream stream(juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]));
        stream.setPosition(0);stream.truncate();
        check(juce::PNGImageFormat().writeImageToStream(image,stream),"Snapshot failed");
    }
    for(auto* c:editor->getChildren()) {
        auto* button=dynamic_cast<juce::TextButton*>(c);
        if(button && button->getButtonText().startsWith("Side Chain")){
            button->onClick();
            check(editor->getHeight()==706,"Expand drawer");
            button->onClick();
            check(editor->getHeight()==647,"Collapse drawer");
        }
    }
    editor.reset();p.releaseResources();
    std::cout<<"Processor checks passed\n";
}
