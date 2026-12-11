# FastDPDFNet microphone noise suppression

Real-time speech denoising on the CPU for Windows, macOS, and Linux. The plugins share the same C++ streaming processor and FP32 model. The model runs at 16 kHz in 10 ms frames, with host-rate conversion and about 33 ms of algorithmic and plug-in buffering delay at 48 kHz.

| Platform | Download | How to use it |
| --- | --- | --- |
| Windows x64 | [VST2 ZIP](https://github.com/cnmoro/fast-dpdfnet-vst2/releases/download/v1.1.0/FastDPDFNet-VST2-x64.zip) | Load the DLL in Equalizer APO. [Português](LEIA-ME.txt) |
| macOS 14+ (Apple Silicon and Intel) | [Universal Audio Unit ZIP](https://github.com/cnmoro/fast-dpdfnet-vst2/releases/download/v1.1.0/FastDPDFNet-macOS-universal.zip) | Load the AU in your audio host and route its output to a virtual microphone such as BlackHole. [Setup and build](platform/macos/README.md) |
| Linux x86-64 | [LV2 / LADSPA tarball](https://github.com/cnmoro/fast-dpdfnet-vst2/releases/download/v1.1.0/FastDPDFNet-Linux-x64.tar.gz) | Extract and run one of the commands below. [Dependencies and build](platform/linux/README.md) |

## Set up your microphone with an agent

**Copy this instruction and paste it into your agent** on the Mac or Linux computer where you use your microphone.

~~~text
Install and configure FastDPDFNet as my microphone on this computer. Detect my OS and follow the matching agent setup guide below. Perform the installation, audio routing and verification yourself. Keep the route running after you finish. Reuse existing installations and handle routine choices. If a system permission needs my approval, pause for that step and then continue.

macOS: https://github.com/cnmoro/fast-dpdfnet-vst2/blob/native-audio/platform/macos/README.md#agent-setup
Linux: https://github.com/cnmoro/fast-dpdfnet-vst2/blob/native-audio/platform/linux/README.md#agent-setup
~~~

### Linux virtual microphone

From the extracted directory, run the command for your audio server:

~~~sh
./fastdpdfnet-mic pipewire
# Native PulseAudio
./fastdpdfnet-mic pulseaudio
~~~

Keep the launcher open and select **FastDPDFNet Mic** in your calling app. Either command accepts a physical source name as a second argument. Ctrl-C removes the virtual microphone. The native PulseAudio route runs independently of PipeWire.

### Guia rápido em português

- **Linux:** extraia o pacote, entre na pasta extraída e execute o comando correspondente ao servidor de áudio, conforme mostrado acima. No Discord, Zoom ou OBS, escolha **FastDPDFNet Mic** como entrada. Para identificar o servidor, consulte a linha de nome do servidor em `pactl info`. Se aparecer “PulseAudio (on PipeWire)”, use `pipewire`; para PulseAudio nativo, use `pulseaudio`.
- **macOS:** copie **FastDPDFNet.component** para `~/Library/Audio/Plug-Ins/Components/` e reabra o host de Audio Units. No Audio Hijack, conecte o microfone físico ao efeito **cnmoro: FastDPDFNet** e a saída do efeito ao **BlackHole 2ch**. Selecione BlackHole como entrada no aplicativo da chamada. O componente tem assinatura ad hoc e o pacote inclui os binários Intel e Apple Silicon.
- **Windows:** siga o [guia do Equalizer APO em português](LEIA-ME.txt).

## Install in Equalizer APO

1. Extract the entire FastDPDFNet folder from the ZIP into the VSTPlugins folder of your Equalizer APO installation.
2. In the Configuration Editor, select your microphone capture device, add **Plugins → VST plugin**, and open **FastDPDFNet.dll**. Keep the runtime DLL and ONNX model next to it.
3. Save the configuration and record a short sample. Toggle the effect to compare. If the capture device is missing, enable it in the Equalizer APO Device Selector first.

For a default installation, the filter line inside the capture device selection is:

~~~text
VSTPlugin: Library "C:\Program Files\EqualizerAPO\VSTPlugins\FastDPDFNet\FastDPDFNet.dll"
~~~

## Audio and performance

The model operates at 16 kHz, giving a useful speech bandwidth up to about 8 kHz. The plugin handles variable host block sizes and includes streaming sample-rate conversion. It accepts integer rates from 8 to 192 kHz divisible by 25 and the Windows VST2 passes audio through at unsupported rates.

| Host sample rate | Plugin delay |
| --- | --- |
| 16 kHz | 30 ms |
| 44.1 kHz | 33.02 ms |
| 48 or 96 kHz | 33 ms |

In an offline VST host test on a Ryzen 9 9950X3D, a single 48 kHz stream ran at RTF 0.029 (about 34× real time). The aligned output had a correlation of 0.99916 with the reference speech sample, and 128- and 479-sample host blocks produced identical output. Audio driver and device buffering add to the plugin delay. Live capture in Equalizer APO has yet to be verified.

## Windows build and test

Use an x64 Visual Studio 2022 Developer Command Prompt with the C++ toolchain. Extract the [ONNX Runtime 1.22.0 Windows x64 SDK](https://github.com/microsoft/onnxruntime/releases/download/v1.22.0/onnxruntime-win-x64-1.22.0.zip) and run from the repository root:

~~~bat
src\build.cmd "C:\deps\onnxruntime-win-x64-1.22.0"
~~~

The command writes FastDPDFNet.dll in the repository root. The bundled FastDPDFNetRuntime.dll is the SDK's lib/onnxruntime.dll under a plugin-specific name. The model and generated feature constants are included.

To run the audio regression test, use x64 Python with NumPy and the reference WAVs from the pinned upstream revision:

~~~bat
git clone https://github.com/suyash-singh101/fast-dpdfnet.git reference
git -C reference checkout 87b4d587038bf1c64cc5473da5c1af39cd970329
python -m pip install numpy
python tests/test_vst.py reference/docs/audio
~~~

## Model and attribution

The native processor ports the streaming pipeline from [fast-dpdfnet](https://github.com/suyash-singh101/fast-dpdfnet/tree/87b4d587038bf1c64cc5473da5c1af39cd970329). The [DPDFNet](https://github.com/ceva-ip/DPDFNet) model is by Ceva. The FP32 model was exported from the [sherpa-onnx baseline checkpoint](https://github.com/k2-fsa/sherpa-onnx/releases/download/speech-enhancement-models/dpdfnet_baseline.onnx) using the upstream batched exporter. To regenerate it in the upstream conversion environment:

~~~bat
fast-dpdfnet optimize --mode bt --model dpdfnet_baseline.onnx --output-dir models
~~~

The plugin includes KissFFT 131.1.0 and Microsoft ONNX Runtime 1.22.0. See [LICENSE](LICENSE) and [third-party licenses and notices](licenses/).
