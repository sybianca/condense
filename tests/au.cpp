#include <AudioToolbox/AudioToolbox.h>
#include <dlfcn.h>
#include <iostream>
#include <algorithm>
#include <cstdlib>

static void check(OSStatus err,const char* action){
    if(err){ std::cerr<<action<<" returned "<<err<<'\n'; std::exit(1); }
}
static OSStatus input(void*, AudioUnitRenderActionFlags*,const AudioTimeStamp*,UInt32,UInt32 frames,AudioBufferList* data){
    for(UInt32 c=0;c<data->mNumberBuffers;++c)
        std::fill_n(static_cast<float*>(data->mBuffers[c].mData),frames,.5f);
    return noErr;
}
int main(int argc,char** argv){
    if(argc!=2) return 1;
    auto* lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
    if(!lib){std::cerr<<dlerror();return 1;}
    auto factory=reinterpret_cast<AudioComponentFactoryFunction>(dlsym(lib,"CondenseAUFactory"));
    if(!factory) {std::cerr<<dlerror();return 1;}
    AudioComponentDescription desc{'aufx','Cnds','Cnfp',0,0};
    auto component=AudioComponentRegister(&desc,CFSTR("Confine Project: Condense Test"),0x100,factory);
    if(!component) { std::cerr<<"Registration failed";return 1; }
    AudioUnit unit=nullptr;
    check(AudioComponentInstanceNew(component,&unit),"Open");
    AURenderCallbackStruct cb{input,nullptr};
    check(AudioUnitSetProperty(unit,kAudioUnitProperty_SetRenderCallback,kAudioUnitScope_Input,0,&cb,sizeof(cb)),"Input");
    check(AudioUnitInitialize(unit),"Initialize");
    float left[512]{},right[512]{};
    struct Buffers{ UInt32 count; AudioBuffer data[2]; } output{2,{{1,sizeof(left),left},{1,sizeof(right),right}}};
    AudioTimeStamp time{};time.mFlags=kAudioTimeStampSampleTimeValid;
    for(int i=0;i<32;++i){
        time.mSampleTime=512*i;
        AudioUnitRenderActionFlags flags=0;
        check(AudioUnitRender(unit,&flags,&time,0,512,reinterpret_cast<AudioBufferList*>(&output)),"Render");
    }
    std::cout<<"Audio Unit 0.5 -> "<<left[511]<<"\n";
    check(AudioUnitUninitialize(unit),"Uninitialize");
    check(AudioComponentInstanceDispose(unit),"Dispose");
    return left[511]>0 && left[511]<.35f && left[511]==right[511] ? 0 : 1;
}
