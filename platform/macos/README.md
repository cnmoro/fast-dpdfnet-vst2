# FastDPDFNet for macOS

Requires macOS 14 or later. The AUv2 component contains native Apple Silicon and Intel binaries, the CPU runtime, and the model. The build is ad-hoc signed. It has no Apple Developer ID notarization.

1. Copy **FastDPDFNet.component** to `~/Library/Audio/Plug-Ins/Components/`. Create the directory if needed.
2. Restart your AU host and rescan Audio Units. For a command-line validation run `auval -v aufx Fdpn Cnmr`. If local security policy prevents loading downloaded plug-ins, build from source or use a signing identity trusted by your organization.
3. Install [BlackHole 2ch](https://github.com/ExistentialAudio/BlackHole). In an AU host such as Audio Hijack, connect **Input Device (your physical microphone) → Audio Unit (cnmoro: FastDPDFNet) → Output Device (BlackHole 2ch)**. Grant microphone permission to the host and start the session.
4. Select **BlackHole 2ch** as the microphone in the calling app. Keep the AU host running. Keep ordinary speaker output on your headphones or speakers to avoid feeding it to the virtual microphone.

The component also works as a mono or stereo insert in an AU host. Each channel maintains its own inference state. At 48 kHz the plug-in contributes about 33 ms of latency, plus device and host buffering.

## Build

Install Xcode with its command-line tools. Extract the [ONNX Runtime 1.22.0 universal2 SDK](https://github.com/microsoft/onnxruntime/releases/download/v1.22.0/onnxruntime-osx-universal2-1.22.0.tgz). From the repository root:

~~~sh
git clone --depth 1 --branch AudioUnitSDK-1.3.0 https://github.com/apple/AudioUnitSDK.git build/AudioUnitSDK
AU_SDK="$PWD/build/AudioUnitSDK" ORT_SDK="/path/to/onnxruntime-osx-universal2-1.22.0" bash platform/macos/build.sh build/mac
~~~
