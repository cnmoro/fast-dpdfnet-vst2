#!/usr/bin/env bash
set -euo pipefail
: "${ORT_SDK:?Set ORT_SDK to the extracted ONNX Runtime universal2 1.22.0 SDK}"
: "${AU_SDK:?Set AU_SDK to the AudioUnitSDK-1.3.0 checkout}"
root=$(cd "$(dirname "$0")/../.." && pwd)
out=${1:?Specify an output directory}
bundle="$out/FastDPDFNet.component"
contents="$bundle/Contents"
mkdir -p "$contents"/{MacOS,Frameworks,Resources}
tmp=$(mktemp -d)
trap 'rm -f "$tmp/fft.o"; rmdir "$tmp"' EXIT
arch=(-arch arm64 -arch x86_64 -mmacosx-version-min=14.0)
xcrun clang "${arch[@]}" -O2 -c "$root/src/kissfft/kiss_fft.c" -o "$tmp/fft.o"
xcrun clang++ "${arch[@]}" -std=c++20 -O2 -fvisibility=hidden -bundle \
    -I"$AU_SDK/include" -I"$ORT_SDK/include" "$AU_SDK"/src/AudioUnitSDK/*.cpp \
    "$root/platform/macos/plugin.cpp" "$tmp/fft.o" \
    -framework AudioToolbox -framework CoreAudio -framework CoreFoundation -framework CoreMIDI \
    -o "$contents/MacOS/FastDPDFNet"
cp "$root/platform/macos/Info.plist" "$contents/"
cp "$root/dpdfnet_baseline_bt_fp32.onnx" "$contents/Resources/"
cp "$ORT_SDK/lib/libonnxruntime.1.22.0.dylib" "$contents/Frameworks/"
cp -R "$root/licenses" "$contents/Resources/"
cp "$AU_SDK/LICENSE.txt" "$contents/Resources/licenses/AudioUnitSDK.txt"
codesign -f -s - "$contents/Frameworks/libonnxruntime.1.22.0.dylib"
codesign -f -s - "$bundle"
codesign --verify --deep --strict "$bundle"
cp "$root/platform/macos/README.md" "$out/"
