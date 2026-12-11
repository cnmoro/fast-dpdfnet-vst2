#include "../../src/processor.h"
#include <ladspa.h>
#include <lv2/core/lv2.h>
#include <cstdio>

namespace {
struct Instance {
    Processor processor;
    const float* input{};
    float* output{};
    float* delay{};
};
void* create(double rate) noexcept {
    try {
        auto instance=std::make_unique<Instance>();
        instance->processor.configure(rate);
        if (!instance->processor.ready) return nullptr;
        return instance.release();
    } catch (const std::exception& e) {
        std::fprintf(stderr,"FastDPDFNet: %s\n",e.what());
        return nullptr;
    }
}
void connect(void* handle,unsigned long port,float* data) {
    auto& unit=*static_cast<Instance*>(handle);
    if (port==0) unit.input=data;
    if (port==1) unit.output=data;
    if (port==2) unit.delay=data;
}
void activate(void* h) { static_cast<Instance*>(h)->processor.reset(); }
void run(void* h,unsigned long n) {
    auto& unit=*static_cast<Instance*>(h);
    if (unit.delay) *unit.delay=static_cast<float>(unit.processor.latency);
    if (unit.input && unit.output) unit.processor.render(unit.input,unit.output,n,false);
}
void destroy(void* h) { delete static_cast<Instance*>(h); }
const LV2_Descriptor lv2={
    "https://github.com/cnmoro/fast-dpdfnet-vst2#denoiser",
    [](const LV2_Descriptor*,double rate,const char*,const LV2_Feature* const*) { return create(rate); },
    [](void* h,uint32_t p,void* data) { connect(h,p,static_cast<float*>(data)); },
    activate,[](void* h,uint32_t n) { run(h,n); },nullptr,destroy,nullptr
};
const LADSPA_PortDescriptor ports[]={LADSPA_PORT_INPUT|LADSPA_PORT_AUDIO,LADSPA_PORT_OUTPUT|LADSPA_PORT_AUDIO};
const char* const names[]={"Input","Output"};
const LADSPA_PortRangeHint hints[2]{};
const LADSPA_Descriptor ladspa={
    0x4644504e,"fastdpdfnet",0,"FastDPDFNet microphone denoiser","cnmoro","Apache-2.0",
    2,ports,names,hints,nullptr,
    [](const LADSPA_Descriptor*,unsigned long rate){ return create(rate); },
    connect,activate,run,nullptr,nullptr,nullptr,destroy
};
}
LV2_SYMBOL_EXPORT const LV2_Descriptor* lv2_descriptor(uint32_t index) { return index==0 ? &lv2 : nullptr; }
extern "C" __attribute__((visibility("default"))) const LADSPA_Descriptor* ladspa_descriptor(unsigned long index) {
    return index==0 ? &ladspa : nullptr;
}
