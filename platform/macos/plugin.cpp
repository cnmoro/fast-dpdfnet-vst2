#include <AudioUnitSDK/AUEffectBase.h>
#include "../../src/processor.h"

class Channel final : public ausdk::AUKernelBase {
public:
    Processor processor;
    explicit Channel(ausdk::AUEffectBase& effect) : AUKernelBase(effect) {
        processor.configure(GetSampleRate());
        if (!processor.ready) throw std::runtime_error("Unsupported sample rate");
    }
    void Reset() override { processor.reset(); }
    void Process(const Float32* in, Float32* out, UInt32 frames, bool& silent) override {
        processor.render(in,out,frames,false);
        if (silent) silent=std::all_of(out,out+frames,[](float sample){return sample==0.f;});
    }
};
class FastDPDFNet final : public ausdk::AUEffectBase {
public:
    explicit FastDPDFNet(AudioComponentInstance instance) : AUEffectBase(instance,true) {}
    std::unique_ptr<ausdk::AUKernelBase> NewKernel() override { return std::make_unique<Channel>(*this); }
    UInt32 SupportedNumChannels(const AUChannelInfo** out) override {
        static const AUChannelInfo layouts[]={{1,1},{2,2}};
        if (out) *out=layouts;
        return 2;
    }
    Float64 GetLatency() override {
        auto channel=static_cast<Channel*>(GetKernel(0));
        return channel ? channel->processor.latency/GetSampleRate() : 0;
    }
};
AUSDK_COMPONENT_ENTRY(ausdk::AUBaseFactory, FastDPDFNet)
