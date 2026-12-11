#!/usr/bin/env bash
set -euo pipefail
: "${ORT_SDK:?Set ORT_SDK to the extracted ONNX Runtime 1.22.0 Linux CPU SDK}"
root=$(cd "$(dirname "$0")/../.." && pwd)
out=${1:?Specify an output directory}
bundle="$out/lv2/FastDPDFNet.lv2"
mkdir -p "$bundle"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/fft.o"; rmdir "$tmp"' EXIT
cc -O2 -fPIC -c "$root/src/kissfft/kiss_fft.c" -o "$tmp/fft.o"
c++ -std=c++17 -O2 -fPIC -fvisibility=hidden -fvisibility-inlines-hidden -shared -Wl,-z,defs -I"$ORT_SDK/include" "$root/platform/linux/plugin.cpp" "$tmp/fft.o" -ldl -pthread -o "$bundle/fastdpdfnet.so"
cp "$ORT_SDK/lib/libonnxruntime.so.1.22.0" "$root/dpdfnet_baseline_bt_fp32.onnx" "$root/platform/linux/manifest.ttl" "$bundle/"
cp "$root/platform/linux/pipewire.conf" "$root/platform/linux/fastdpdfnet-mic" "$out/"
chmod +x "$out/fastdpdfnet-mic"
cp -R "$root/licenses" "$out/"
cp "$root/platform/linux/README.md" "$out/"
