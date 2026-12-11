// Render mono float32 PCM through the installed Audio Unit at 16 kHz.
#include <AudioToolbox/AudioToolbox.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

static void check(OSStatus status) {
    if (status) { std::fprintf(stderr,"AudioUnit status %d\n",int(status)); std::exit(1); }
}
struct Input { float data[479]; };
static OSStatus supply(void* user,AudioUnitRenderActionFlags*,const AudioTimeStamp*,UInt32,
                       UInt32 frames,AudioBufferList* buffers) {
    auto input=static_cast<Input*>(user);
    buffers->mBuffers[0]={1,frames*UInt32(sizeof(float)),input->data};
    return noErr;
}
int main() {
    AudioComponentDescription desc={'aufx','Fdpn','Cnmr',0,0};
    auto component=AudioComponentFindNext(nullptr,&desc);
    if (!component) return 1;
    AudioUnit unit;
    check(AudioComponentInstanceNew(component,&unit));
    AudioStreamBasicDescription fmt{};
    fmt.mSampleRate=16000; fmt.mFormatID=kAudioFormatLinearPCM;
    fmt.mFormatFlags=kAudioFormatFlagsNativeFloatPacked|kAudioFormatFlagIsNonInterleaved;
    fmt.mChannelsPerFrame=1; fmt.mFramesPerPacket=1; fmt.mBitsPerChannel=32;
    fmt.mBytesPerFrame=fmt.mBytesPerPacket=4;
    for(auto scope:{kAudioUnitScope_Input,kAudioUnitScope_Output})
        check(AudioUnitSetProperty(unit,kAudioUnitProperty_StreamFormat,scope,0,&fmt,sizeof(fmt)));
    Input input{};
    AURenderCallbackStruct callback={supply,&input};
    check(AudioUnitSetProperty(unit,kAudioUnitProperty_SetRenderCallback,kAudioUnitScope_Input,0,&callback,sizeof(callback)));
    check(AudioUnitInitialize(unit));
    AudioTimeStamp t{}; t.mFlags=kAudioTimeStampSampleTimeValid;
    float output[479];
    while (size_t n=std::fread(input.data,sizeof(float),479,stdin)) {
        AudioBufferList list{1,{{1,UInt32(n*sizeof(float)),output}}};
        AudioUnitRenderActionFlags flags=0;
        check(AudioUnitRender(unit,&flags,&t,0,UInt32(n),&list));
        if (std::fwrite(list.mBuffers[0].mData,sizeof(float),n,stdout)!=n) return 1;
        t.mSampleTime+=n;
    }
    check(AudioUnitUninitialize(unit)); check(AudioComponentInstanceDispose(unit));
}
