# FastDPDFNet for Linux

Extract the tarball into a directory owned by your user. Keep its files together and run one of the commands below **from the extracted directory**. Leave it running during the call. Choose **FastDPDFNet Mic** (internal name `fastdpdfnet_mic`) as the microphone in the calling app. Ctrl-C stops the route.

## Agent setup

**Copy this instruction and paste it into your agent.**

~~~text
Install FastDPDFNet on this Linux computer and configure a working virtual microphone. Carry out the procedure at https://github.com/cnmoro/fast-dpdfnet-vst2/blob/native-audio/platform/linux/README.md#agent-setup, test the audio path, and tell me which input to use and how to undo the setup.
~~~

1. Work in the logged-in user's session. Record the current default input and identify the physical microphone. Check the running server with `LC_ALL=C pactl info`. Use the PipeWire route for “PulseAudio (on PipeWire …)” and the PulseAudio route for native PulseAudio. For PipeWire without pactl, use `wpctl status -n` and `pw-cli info 0`.
2. Check architecture and dependencies. Download the Linux package from the [v1.1.0 release](https://github.com/cnmoro/fast-dpdfnet-vst2/releases/tag/v1.1.0), verify the release asset's SHA-256 digest and extract the entire directory to a stable user-owned location. Reuse a matching installation. For incompatible binaries, follow the source build below. Install missing dependencies for the detected backend.
3. Start the matching launcher below with the physical source name as its second argument. Use its absolute path in a user service or desktop login item to keep the route running after setup and across logins. Reuse an existing service or route and verify a stop/start cycle.
4. Confirm `fastdpdfnet_mic` appears in the server's source list. Select **FastDPDFNet Mic** in the requested calling app, or make it the default capture source if no app was named. Keep the launcher pinned to the physical input. Check signal activity on the virtual source while the physical input has audio.
5. Report the active backend, microphone, verification result, and exact steps to stop the service, remove its startup entry and restore the previous input. If only device discovery could be verified, say so.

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

