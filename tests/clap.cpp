#include <clap/clap.h>
#include <dlfcn.h>
#include <iostream>
#include <array>
#include <cmath>

static void check(bool ok,const char* s) {
    if(!ok){ std::cerr<<s<<'\n'; std::exit(1); }
}
int main(int argc,char** argv){
    check(argc==2,"Pass path to CLAP binary");
    void* lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
    if(!lib){std::cerr<<dlerror()<<'\n';return 1;}
    auto* entry=static_cast<const clap_plugin_entry_t*>(dlsym(lib,"clap_entry"));
    check(entry && entry->init(argv[1]),"Entry");
    auto* factory=static_cast<const clap_plugin_factory_t*>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));
    check(factory && factory->get_plugin_count(factory)==1,"Factory");
    const auto* desc=factory->get_plugin_descriptor(factory,0);
    clap_host_t host{CLAP_VERSION,nullptr,"Condense tests","Confine Project","","1",
        [](const clap_host_t*,const char*)->const void*{return nullptr;},
        [](const clap_host_t*){},[](const clap_host_t*){},[](const clap_host_t*){}};
    const auto* plugin=factory->create_plugin(factory,&host,desc->id);
    check(plugin && plugin->init(plugin),"Plugin init");
    auto* ports=static_cast<const clap_plugin_audio_ports_t*>(plugin->get_extension(plugin,CLAP_EXT_AUDIO_PORTS));
    check(ports && ports->count(plugin,true)>=1 && ports->count(plugin,false)==1,"Audio ports");
    check(plugin->activate(plugin,48000,1,512) && plugin->start_processing(plugin),"Activate");
    std::array<float,512> left{},right{},key{},outL{},outR{};
    left.fill(.5f);right.fill(.5f);
    float* main[]={left.data(),right.data()},*side[]={key.data(),key.data()},*out[]={outL.data(),outR.data()};
    clap_audio_buffer_t inputs[]={{main,nullptr,2,0,0},{side,nullptr,2,0,0}},outputs[]={{out,nullptr,2,0,0}};
    clap_input_events_t inEvents{nullptr,[](const clap_input_events_t*)->uint32_t{return 0;},
        [](const clap_input_events_t*,uint32_t)->const clap_event_header_t*{return nullptr;}};
    clap_output_events_t outEvents{nullptr,[](const clap_output_events_t*,const clap_event_header_t*){return true;}};
    clap_process_t process{};
    process.frames_count=512; process.audio_inputs=inputs; process.audio_outputs=outputs;
    process.audio_inputs_count=ports->count(plugin,true); process.audio_outputs_count=1;
    process.in_events=&inEvents; process.out_events=&outEvents;
    check(process.audio_inputs_count<=2,"Extra ports");
    for(int i=0;i<32;++i){
        process.steady_time=i*512;
        check(plugin->process(plugin,&process)!=CLAP_PROCESS_ERROR,"Processing");
    }
    check(outL.back()>0 && outL.back()<.35f && outL.back()==outR.back(),"Compressed stereo output");
    std::cout<<desc->name<<" CLAP 0.5 -> "<<outL.back()<<"\n";
    plugin->stop_processing(plugin);plugin->deactivate(plugin);plugin->destroy(plugin);
    entry->deinit();dlclose(lib);
}
