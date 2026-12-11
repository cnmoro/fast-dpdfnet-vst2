"""Align two independent sections of a real-time virtual-mic capture with reference speech."""
import sys
import wave
from pathlib import Path

import numpy as np

def reference(suffix):
    path = Path(sys.argv[2]) / ("scenario1_voices_" + suffix + ".wav")
    with wave.open(str(path)) as wav:
        return np.frombuffer(wav.readframes(wav.getnframes()), "<i2").astype(float)

out = np.fromfile(sys.argv[1], "<i2").astype(float)
clean = reference("3_fast_fp32")
dry = reference("1_noisy")
# Choose voiced regions: normalized waveform similarity is unstable in near-silence.
offsets = []
for start in (16000, 48000, 112000):
    target = clean[start:start + 1600]
    correlation = np.correlate(out, target, "valid")
    energy = np.cumsum(np.r_[0., out*out])
    scores = correlation / np.sqrt(np.maximum(1., (energy[len(target):]-energy[:-len(target)]) * (target@target)))
    lag = int(np.argmax(scores))
    score = scores[lag]
    dry_score = np.corrcoef(out[lag:lag + len(target)], dry[start:start + len(target)])[0,1]
    print(f"Reference similarity {score:.4f}, dry similarity {dry_score:.4f}, offset {lag-start} samples")
    assert score > .95 and score > dry_score
    offsets.append(lag - start)
assert max(offsets) - min(offsets) < 240
# In a speech pause the noisy input still contains background voices.
offset = offsets[1]
pause = slice(80000, 84000)
def rms(samples):
    return np.sqrt(np.mean(samples * samples))
attenuation = 20 * np.log10(max(1, rms(out[80000+offset:84000+offset])) / rms(dry[pause]))
print(f"Pause attenuation versus microphone input: {attenuation:.1f} dB")
assert attenuation < -15


