#include "denoiser.h"
#include "resampler.h"
#include <cstdint>
#include <cstdio>

// VST 2.4 effect ABI for a mono float processor on Windows x64.
struct Effect;
using Dispatch=intptr_t (*)(Effect*,int,int,intptr_t,void*,float);
using Process=void (*)(Effect*,float**,float**,int);
struct Effect {
    int magic=0x56737450;
    Dispatch dispatcher{};
    Process process{};
    void (*setParameter)(Effect*,int,float){};
    float (*getParameter)(Effect*,int){};
    int numPrograms=1,numParams=0,numInputs=1,numOutputs=1,flags=1<<4;
    intptr_t reserved1{},reserved2{};
    int initialDelay{},realQualities{},offQualities{};
    float ioRatio=1;
    void* object{}; void* user{};
    int uniqueID=0x4644504e,version=1000;
    Process processReplacing{};
    void (*processDoubleReplacing)(Effect*,double**,double**,int){};
    char future[56]{};
};
static_assert(sizeof(Effect)==192);
class Plugin {
public:
    Effect effect;
    std::shared_ptr<RuntimeLibrary> runtime=acquireRuntime();
    Denoiser engine;
    Resampler down,up;
    std::vector<float> input,output;
    size_t pos=0;
    bool ready=false;
    void configure(float rate) {
        ready=false;
        int hz=int(rate);
        if(rate!=hz || hz<8000 || hz>192000 || hz%100) {effect.initialDelay=0; return;}
        int n=hz/100;
        input.assign(n,0); output.assign(n,0);
        down.configure(n,160); up.configure(160,n);
        effect.initialDelay=3*n+down.delay+int(std::lround(up.delay*double(n)/160));
        reset(); ready=true;
    }
    void reset() {
        pos=0; engine.reset(); down.reset(); up.reset();
        std::fill(input.begin(),input.end(),0.f); std::fill(output.begin(),output.end(),0.f);
    }
    void render(float* in,float* out,int n,bool add) {
        for(int i=0;i<n;++i) {
            const float dry=in[i];
            float sample=dry;
            if(ready) {
                input[pos]=dry;
                sample=output[pos++];
                if(pos==input.size()) {
                    pos=0;
                    float frame[160],clean[160];
                    try {
                        down.run(input.data(),frame);
                        engine.run(frame,clean);
                        up.run(clean,output.data());
                    } catch (...) {
                        ready=false;
                        sample=dry;
                    }
                }
            }
            if(add) out[i]+=sample; else out[i]=sample;
        }
    }
};
static void process(Effect* e,float** in,float** out,int n,bool add) noexcept {
    auto& p=*static_cast<Plugin*>(e->object);
    // Preserve the microphone signal if inference fails.
    p.render(in[0],out[0],n,add);
}
static intptr_t dispatch(Effect* e,int op,int,intptr_t val,void* ptr,float opt) noexcept {
    auto& p=*static_cast<Plugin*>(e->object);
    try {
        switch(op) {
        case 1: delete &p; return 1; // effClose
        case 5: strcpy_s(static_cast<char*>(ptr),24,"Denoise"); return 1;
        case 10: p.configure(opt); return 1;
        case 11: return 1; // Handles arbitrary host block sizes.
        case 12: if(val) p.reset(); return 1;
        case 35: return 1; // kPlugCategEffect
        case 45: case 48: strcpy_s(static_cast<char*>(ptr),32,"FastDPDFNet"); return 1;
        case 47: strcpy_s(static_cast<char*>(ptr),32,"FastDPDFNet project"); return 1;
        case 49: return 1000;
        case 58: return 2400;
        default: return 0;
        }
    } catch (...) { p.ready=false; return 0; }
}
extern "C" __declspec(dllexport) Effect* VSTPluginMain(Dispatch) noexcept {
    try {
        auto p=std::make_unique<Plugin>();
        p->configure(44100);
        auto& e=p->effect;
        e.object=p.get(); e.dispatcher=dispatch;
        e.setParameter=[](Effect*,int,float){};
        e.getParameter=[](Effect*,int){return 0.f;};
        e.processReplacing=[](Effect* e,float** i,float** o,int n){process(e,i,o,n,false);};
        e.process=[](Effect* e,float** i,float** o,int n){process(e,i,o,n,true);};
        p.release(); return &e;
    } catch(const std::exception& ex) { OutputDebugStringA(ex.what()); return nullptr; }
}

