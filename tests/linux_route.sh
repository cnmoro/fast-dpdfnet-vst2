#!/usr/bin/env bash
# Integration test for use in a disposable Linux container with its own user D-Bus session.
set -euo pipefail
backend=${1:?pipewire or pulseaudio}
package=${2:?path to extracted Linux package}
fixtures=${3:?path to upstream docs/audio}
scratch=$(mktemp -d)
export XDG_RUNTIME_DIR="$scratch/run" XDG_CONFIG_HOME="$scratch/config" HOME="$scratch/home"
mkdir -m 700 "$XDG_RUNTIME_DIR" "$HOME" "$XDG_CONFIG_HOME"
pids=()
cleanup() {
    for ((i=${#pids[@]}-1;i>=0;i--)); do kill "${pids[i]}" 2>/dev/null || true; done
    wait || true
}
trap cleanup EXIT
if [[ $backend = pipewire ]]; then
    pipewire >"$scratch/pipewire.log" 2>&1 & pids+=("$!")
    wireplumber >"$scratch/wireplumber.log" 2>&1 & pids+=("$!")
    pipewire-pulse >"$scratch/pipewire-pulse.log" 2>&1 & pids+=("$!")
else
    pulseaudio -n --load=module-native-protocol-unix --daemonize=no --exit-idle-time=-1 >"$scratch/pulse.log" 2>&1 & pids+=("$!")
fi
for ((i=0;i<100;i++)); do pactl info >/dev/null 2>&1 && break; sleep .1; done
pactl info | grep 'Server Name'
pactl load-module module-null-sink sink_name=fixture_sink channels=1 rate=48000
# Make the synthetic input an actual source node as seen by the session manager.
pactl load-module module-remap-source source_name=fixture_input master=fixture_sink.monitor channels=1 channel_map=mono
"$package/fastdpdfnet-mic" "$backend" fixture_input >"$scratch/launcher.log" 2>&1 & launcher=$!
pids+=("$launcher")
for ((i=0;i<100;i++)); do
    if pactl list short sources | grep -qw fastdpdfnet_mic; then break; fi
    sleep .1
done
cat "$scratch/launcher.log"
pactl list short sources | grep -w fastdpdfnet_mic
parec --device=fastdpdfnet_mic --format=s16le --rate=16000 --channels=1 --raw >"$scratch/recorded.pcm" & recorder=$!
pids+=("$recorder")
sleep 1
paplay --device=fixture_sink "$fixtures/scenario1_voices_1_noisy.wav"
sleep .6
kill "$recorder"; wait "$recorder" || true
kill "$launcher"; wait "$launcher" || true
if pactl list short sources | grep -qw fastdpdfnet_mic; then echo "Virtual source leaked" >&2; exit 1; fi
if [[ -n ${CAPTURE_COPY:-} ]]; then cp "$scratch/recorded.pcm" "$CAPTURE_COPY"; fi
python3 "$(dirname "$0")/check_route.py" "$scratch/recorded.pcm" "$fixtures"

