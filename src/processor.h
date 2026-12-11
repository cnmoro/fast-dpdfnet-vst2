#pragma once
#include "denoiser.h"
#include "resampler.h"
#include <numeric>
class Processor {
public:
    int latency=0;
    std::shared_ptr<RuntimeLibrary> runtime=acquireRuntime();
    Denoiser engine;
    Resampler down,up;
    std::vector<float> input,output,modelInput,modelOutput;
    size_t pos=0;
    bool ready=false;
    void configure(float rate) {
        ready=false;
        if (!(rate >= 8000 && rate <= 192000)) { latency=0; return; }
        int hz=int(rate);
        if(rate!=hz || hz%25) {latency=0; return;}
        // At 22.05 kHz two 10 ms frames make an integral host block.
        const int blocksPerSecond=std::gcd(hz,100);
        const int n=hz/blocksPerSecond;
        const int modelSamples=16000/blocksPerSecond;
        modelInput.resize(modelSamples); modelOutput.resize(modelSamples);
        input.assign(n,0); output.assign(n,0);
        down.configure(n,modelSamples); up.configure(modelSamples,n);
        latency=n+down.delay+int(std::lround((320+up.delay)*double(hz)/16000));
        reset(); ready=true;
    }
    void reset() {
        pos=0; engine.reset(); down.reset(); up.reset();
        std::fill(input.begin(),input.end(),0.f); std::fill(output.begin(),output.end(),0.f);
    }
    void render(const float* in,float* out,int n,bool add) {
        for(int i=0;i<n;++i) {
            const float dry=in[i];
            float sample=dry;
            if(ready) {
                input[pos]=dry;
                sample=output[pos++];
                if(pos==input.size()) {
                    pos=0;

                    try {
                        down.run(input.data(),modelInput.data());
                        for (size_t k=0; k<modelInput.size(); k+=160)
                            engine.run(modelInput.data()+k,modelOutput.data()+k);
                        up.run(modelOutput.data(),output.data());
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


