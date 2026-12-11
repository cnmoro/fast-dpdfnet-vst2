# FastDPDFNet for Linux

Extract the tarball into a directory owned by your user. Keep its files together and run one of the commands below **from the extracted directory**. Leave it running during the call. Choose **FastDPDFNet Mic** (internal name `fastdpdfnet_mic`) as the microphone in the calling app. Ctrl-C stops the route.

## PipeWire

~~~sh
./fastdpdfnet-mic pipewire
~~~

Uses the PipeWire native filter-chain and the session manager to connect the system's microphone. Requires PipeWire with the LADSPA filter-chain backend, its command-line tools and a running session manager such as WirePlumber. To pin a physical source, use `wpctl status -n` or `pactl list short sources` and pass its node name as a second argument. The packaged LV2 bundle can also be loaded directly by an LV2 host.

## Native PulseAudio

~~~sh
pactl list short sources
./fastdpdfnet-mic pulseaudio
# Or select a microphone explicitly
./fastdpdfnet-mic pulseaudio alsa_input.usb-EXAMPLE.mono-fallback
~~~

Requires PulseAudio 15+ with pactl and its standard null-sink, LADSPA-sink, loopback and remap-source modules. It takes audio from the selected capture source, sends it through the LADSPA denoiser into a private null sink, and exposes the processed monitor as a selectable source. The launcher tracks the modules it creates and unloads them on normal exit. The route uses only PulseAudio. For a PulseAudio compatibility server provided by PipeWire, use the PipeWire command above.

## Build from source

Install a C++17 compiler, LV2 and LADSPA development headers (Debian/Ubuntu: `g++ lv2-dev ladspa-sdk`). Extract the official ONNX Runtime 1.22.0 Linux CPU SDK for the target architecture. From the repository root:

~~~sh
ORT_SDK="/path/to/onnxruntime-linux-x64-1.22.0" bash platform/linux/build.sh build/linux
cd build/linux
./fastdpdfnet-mic pipewire
~~~

The distributed Linux binary is x86-64, built on Ubuntu 24.04. On older distributions or another CPU architecture, build locally with a compatible ONNX Runtime SDK. The algorithm adds about 33 ms at 48 kHz. Device, server and routing buffers add to the total.

