// Native streaming port of fast-dpdfnet streamer.py (Apache-2.0).
#define ORT_API_MANUAL_INIT
#include <onnxruntime_cxx_api.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#include <cstring>
#include <array>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <memory>
#include <mutex>
#include <vector>
#include "kissfft/kiss_fft.h"
#include "constants.h"

namespace fs = std::filesystem;
constexpr double pi = 3.14159265358979323846;
#ifdef _WIN32
extern "C" IMAGE_DOS_HEADER __ImageBase;
static fs::path moduleDir() {
    wchar_t path[32768];
    auto n = GetModuleFileNameW(reinterpret_cast<HMODULE>(&__ImageBase),path,32768);
    if (!n || n >= 32768) throw std::runtime_error("Plugin path unavailable");
    return fs::path(path).parent_path();
}
#else
static fs::path moduleDir() {
    static const int moduleAnchor=0;
    Dl_info info{};
    if (!dladdr(&moduleAnchor,&info) || !info.dli_fname)
        throw std::runtime_error("Cannot locate plugin bundle");
    return fs::canonical(info.dli_fname).parent_path();
}
#endif
static fs::path modelPath() {
#ifdef __APPLE__
    return moduleDir().parent_path()/"Resources"/"dpdfnet_baseline_bt_fp32.onnx";
#else
    return moduleDir()/"dpdfnet_baseline_bt_fp32.onnx";
#endif
}
struct RuntimeLibrary {
#ifdef _WIN32
    HMODULE dll;
    RuntimeLibrary() {
        dll = LoadLibraryExW((moduleDir()/L"FastDPDFNetRuntime.dll").c_str(),nullptr,
                                 LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!dll) throw std::runtime_error("Cannot load FastDPDFNetRuntime.dll");
        auto get = reinterpret_cast<decltype(&OrtGetApiBase)>(GetProcAddress(dll,"OrtGetApiBase"));
        const auto* api = get ? get()->GetApi(ORT_API_VERSION) : nullptr;
        if (!api) { FreeLibrary(dll); throw std::runtime_error("Incompatible ONNX Runtime"); }
        Ort::InitApi(api);
    }
    ~RuntimeLibrary() { FreeLibrary(dll); }
#else
    void* library{};
    RuntimeLibrary() {
#ifdef __APPLE__
        auto path=moduleDir().parent_path()/"Frameworks"/"libonnxruntime.1.22.0.dylib";
#else
        auto path=moduleDir()/"libonnxruntime.so.1.22.0";
#endif
        library=dlopen(path.c_str(),RTLD_NOW|RTLD_LOCAL);
        if (!library) throw std::runtime_error(dlerror());
        auto get=reinterpret_cast<decltype(&OrtGetApiBase)>(dlsym(library,"OrtGetApiBase"));
        const auto* api=get ? get()->GetApi(ORT_API_VERSION) : nullptr;
        if (!api) { dlclose(library); throw std::runtime_error("Incompatible ONNX Runtime"); }
        Ort::InitApi(api);
    }
    ~RuntimeLibrary() { dlclose(library); }
#endif
};
static std::shared_ptr<RuntimeLibrary> acquireRuntime() {
    static std::mutex mutex;
    static std::weak_ptr<RuntimeLibrary> shared;
    std::lock_guard<std::mutex> lock(mutex);
    auto runtime=shared.lock();
    if (!runtime) { runtime=std::make_shared<RuntimeLibrary>(); shared=runtime; }
    return runtime;
}
struct Tensor {
    std::vector<float> data;
    Tensor(Ort::MemoryInfo& mem, std::vector<Ort::Value>& values, std::vector<int64_t> shape) {
        size_t size=1;
        for (auto d : shape) size*=d;
        data.resize(size);
        values.push_back(Ort::Value::CreateTensor<float>(mem,data.data(),size,shape.data(),shape.size()));
    }
};
class Denoiser {
    Ort::Env env{ORT_LOGGING_LEVEL_ERROR,"FastDPDFNet"};
    Ort::Session session{nullptr};
    Ort::MemoryInfo mem = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator,OrtMemTypeDefault);
    std::vector<Ort::Value> inValues, outValues;
    std::vector<Tensor> inputs, outputs;
    const char* inNames[12]={"erb_feat","spec_feat","spec_scaled","erb_c0_buf","df_c0_buf","h_enc","h_erb","h_df","df_convp_buf","mask_spec_buf","coefs_buf","df_spec_buf"};
    const char* outNames[10]={"spec_e","erb_c0_buf_out","df_c0_buf_out","h_enc_out","h_erb_out","h_df_out","df_convp_buf_out","mask_spec_buf_out","coefs_buf_out","df_spec_buf_out"};
    using Plan=std::unique_ptr<kiss_fft_state,decltype(&free)>;
    Plan forward{kiss_fft_alloc(320,0,nullptr,nullptr),free}, inverse{kiss_fft_alloc(320,1,nullptr,nullptr),free};
    float window[320], erb[32], spec[96], tail[160]{}, overlap[160]{};
public:
    Denoiser() {
        if (!forward || !inverse) throw std::bad_alloc();
        Ort::SessionOptions opts;
        opts.SetIntraOpNumThreads(1); opts.SetInterOpNumThreads(1);
        session=Ort::Session(env,modelPath().c_str(),opts);
        std::vector<std::vector<int64_t>> shapes={{1,1,1,32},{1,2,1,96},{1,1,161,2},{1,1,2,32},{1,2,2,96},{1,1,256},{2,1,256},{2,1,256},{1,64,4,96},{1,2,161,2},{1,2,96,5,2},{1,4,161,2}};
        for(auto& shape:shapes) inputs.emplace_back(mem,inValues,shape);
        for(size_t i=2;i<shapes.size();++i) outputs.emplace_back(mem,outValues,shapes[i]);
        for(int i=0;i<320;++i) window[i]=float(sin(pi/2*pow(sin(pi*(i+.5)/320),2)));
        reset();
        float silence[160]{};
        run(silence,silence); // Initialize runtime workspaces before the first audio callback.
        reset();
    }
    void reset() {
        std::copy_n(initialErb,32,erb); std::copy_n(initialSpec,96,spec);
        std::fill_n(tail,160,0.f); std::fill_n(overlap,160,0.f);
        for(auto& t:inputs) std::fill(t.data.begin(),t.data.end(),0.f);
    }
    void run(const float* x,float* y) {
        kiss_fft_cpx td[320]{}, freq[320]{};
        for(int i=0;i<160;++i) {
            td[i].r=tail[i]*window[i]; td[i+160].r=x[i]*window[i+160]; tail[i]=x[i];
        }
        kiss_fft(forward.get(),td,freq);
        float bands[32]{};
        for(int k=0;k<161;++k) {
            float re=freq[k].r/320, im=freq[k].i/320, power=re*re+im*im;
            inputs[2].data[2*k]=re; inputs[2].data[2*k+1]=im;
            for(int b=0;b<32;++b) bands[b]+=power*filterBank[k*32+b];
            if(k<96) {
                spec[k]=.98f*spec[k]+.02f*sqrtf(power);
                float scale=1/sqrtf(spec[k]+1e-12f);
                inputs[1].data[k]=re*scale; inputs[1].data[96+k]=im*scale;
            }
        }
        for(int b=0;b<32;++b) {
            float level=10*log10f(bands[b]+1e-10f);
            erb[b]=.98f*erb[b]+.02f*level;
            inputs[0].data[b]=(level-erb[b])*.025f;
        }
        session.Run(Ort::RunOptions{nullptr},inNames,inValues.data(),12,outNames,outValues.data(),10);
        for(int i=1;i<10;++i) std::copy(outputs[i].data.begin(),outputs[i].data.end(),inputs[i+2].data.begin());
        for(int k=0;k<=160;++k) {
            freq[k]={outputs[0].data[2*k],outputs[0].data[2*k+1]};
            if(k>0 && k<160) freq[320-k]={freq[k].r,-freq[k].i};
        }
        kiss_fft(inverse.get(),freq,td);
        for(int i=0;i<160;++i) {
            y[i]=overlap[i]+td[i].r*window[i]/320;
            overlap[i]=td[i+160].r*window[i+160]/320;
        }
    }
};


