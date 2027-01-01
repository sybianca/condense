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
    const auto set=[&p](const char* id,float value){
        auto* param=p.state.getParameter(id);
        param->setValueNotifyingHost(param->convertTo0to1(value));
    };
    for(int i=0;i<6;i++) { p.loadPreset(i); check(!p.presetModified(),"Preset reported as edited"); }
    set("bypass",1);p.loadPreset(2);
    check(p.params().bypass && !p.presetModified(),"Preset changed bypass");
    set("bypass",0);set("autoGain",1);
    check(p.presetModified(),"Edit not reported");
    for(const char* id:{"hpOn","lpOn","external","bypass","autoGain"}) {
        auto* param=p.state.getParameter(id);
        for(float on:{0.f,1.f}) {
            param->setValueNotifyingHost(on);
            juce::MemoryBlock saved;
            p.getStateInformation(saved);
            for(float between:{.2f,.8f}) {
                param->setValueNotifyingHost(between);
                check(param->getValue()==(between<.5f?0.f:1.f),"Switch between positions");
                p.setStateInformation(saved.getData(),int(saved.getSize()));
                check(param->getValue()==on,"Switch not restored");
            }
        }
        param->setValueNotifyingHost(0);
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
    {
        juce::ComboBox* box=nullptr;
        for(auto* c:editor->getChildren()) if(auto* found=dynamic_cast<juce::ComboBox*>(c)) box=found;
        check(box && box->getText()=="Drum Glue","Preset title");
        // Repeated: one call may serve the scope timer and leave the editor timer pending.
        const auto tick=[]{ for(int i=0;i<4;++i) { juce::Thread::sleep(40); juce::Timer::callPendingTimersSynchronously(); } };
        set("threshold",-40);tick();
        check(box->getText().endsWith("edited"),"Edited title");
        box->setSelectedId(1,juce::sendNotificationSync); // What choosing it in the menu does.
        check(p.params().threshold==-18 && box->getText()=="Drum Glue","Reload current preset");
        set("threshold",-40);tick();
        box->setSelectedId(1,juce::sendNotificationAsync);tick();
        check(box->getSelectedId()==1,"Refresh discarded a pending choice");
        p.loadPreset(0);tick();
    }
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
