# FastDPDFNet for macOS

Requires macOS 14 or later. The AUv2 component contains native Apple Silicon and Intel binaries, the CPU runtime, and the model. The build is ad-hoc signed. It has no Apple Developer ID notarization.

1. Copy **FastDPDFNet.component** to `~/Library/Audio/Plug-Ins/Components/`. Create the directory if needed.
2. Restart your AU host and rescan Audio Units. For a command-line validation run `auval -v aufx Fdpn Cnmr`. If local security policy prevents loading downloaded plug-ins, build from source or use a signing identity trusted by your organization.
3. Install [BlackHole 2ch](https://github.com/ExistentialAudio/BlackHole). In an AU host such as Audio Hijack, connect **Input Device (your physical microphone) → Audio Unit (cnmoro: FastDPDFNet) → Output Device (BlackHole 2ch)**. Grant microphone permission to the host and start the session.
4. Select **BlackHole 2ch** as the microphone in the calling app. Keep the AU host running. Keep ordinary speaker output on your headphones or speakers to avoid feeding it to the virtual microphone.

The component also works as a mono or stereo insert in an AU host. Each channel maintains its own inference state. At 48 kHz the plug-in contributes about 33 ms of latency, plus device and host buffering.

## Agent setup

**Copy this instruction and paste it into your agent.**

~~~text
Install FastDPDFNet on this Mac and configure it as my microphone for calls. Carry out the procedure at https://github.com/cnmoro/fast-dpdfnet-vst2/blob/native-audio/platform/macos/README.md#agent-setup, including the AU host and BlackHole routing. Test the virtual input and tell me how to use and undo the setup.
~~~

1. Check for macOS 14 or later. Record the current physical input and speaker or headphone output. Download the universal AU ZIP from the [v1.1.0 release](https://github.com/cnmoro/fast-dpdfnet-vst2/releases/tag/v1.1.0), verify its release asset SHA-256 digest and install the complete component as described above. Reuse a matching installation. Confirm `auval -v aufx Fdpn Cnmr` succeeds. Follow the source build below if local policy requires a locally built component.
2. Install BlackHole 2ch from the official project linked above if missing and confirm it appears in Audio MIDI Setup. Reuse an installed AUv2 host that supports separate input and output devices, or install a compatible free host. Configure the host using its automation interface or UI.
3. Create or reuse a saved session with **physical microphone → cnmoro: FastDPDFNet → BlackHole 2ch**. Start processing. Keep the host running, configure the session to reopen at login and verify it works after reopening. Keep system playback on the original speakers or headphones.
4. Select BlackHole 2ch as the microphone in the requested calling app, or as the default input if no app was named. Keep the host's input pinned to the physical microphone. Check signal activity at both the host input and BlackHole capture device while the microphone has audio.
5. Report the host, saved session, selected device, test result and how to stop the route, remove its login item and restore the previous input. If macOS requests an administrator password or microphone permission, let the user complete that prompt and then resume. Distinguish AU validation from a successful virtual microphone test.

## Build

Install Xcode with its command-line tools. Extract the [ONNX Runtime 1.22.0 universal2 SDK](https://github.com/microsoft/onnxruntime/releases/download/v1.22.0/onnxruntime-osx-universal2-1.22.0.tgz). From the repository root:

~~~sh
git clone --depth 1 --branch AudioUnitSDK-1.3.0 https://github.com/apple/AudioUnitSDK.git build/AudioUnitSDK
AU_SDK="$PWD/build/AudioUnitSDK" ORT_SDK="/path/to/onnxruntime-osx-universal2-1.22.0" bash platform/macos/build.sh build/mac
~~~
