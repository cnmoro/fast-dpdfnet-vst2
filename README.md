# FastDPDFNet VST2

An unofficial Windows x64 VST2 effect for real-time microphone noise suppression with FastDPDFNet. It processes one microphone channel using the FP32 DPDFNet model, in 10 ms frames, entirely on the CPU.

[Download the Windows x64 plugin (ZIP)](https://github.com/cnmoro/fast-dpdfnet-vst2/raw/refs/heads/main/dist/FastDPDFNet-VST2-x64.zip) · [Instruções em português](LEIA-ME.txt)

## Install in Equalizer APO

1. Extract the entire FastDPDFNet folder from the ZIP into the VSTPlugins folder of your Equalizer APO installation.
2. In the Configuration Editor, select your microphone capture device, add **Plugins → VST plugin**, and open **FastDPDFNet.dll**. Keep the runtime DLL and ONNX model next to it.
3. Save the configuration and record a short sample. Toggle the effect to compare. If the capture device is missing, enable it in the Equalizer APO Device Selector first.

For a default installation, the filter line inside the capture device selection is:

~~~text
VSTPlugin: Library "C:\Program Files\EqualizerAPO\VSTPlugins\FastDPDFNet\FastDPDFNet.dll"
~~~

## Audio and performance

The model operates at 16 kHz, giving a useful speech bandwidth up to about 8 kHz. The plugin handles variable host block sizes and includes streaming sample-rate conversion. It accepts integer rates from 8 to 192 kHz divisible by 100 and passes audio through at unsupported rates.

| Host sample rate | Plugin delay |
| --- | --- |
| 16 kHz | 30 ms |
| 44.1 kHz | 33.02 ms |
| 48 or 96 kHz | 33 ms |

In an offline VST host test on a Ryzen 9 9950X3D, a single 48 kHz stream ran at RTF 0.029 (about 34× real time). The aligned output had a correlation of 0.99916 with the reference speech sample, and 128- and 479-sample host blocks produced identical output. Audio driver and device buffering add to the plugin delay. Live capture in Equalizer APO has yet to be verified.

## Build and test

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
