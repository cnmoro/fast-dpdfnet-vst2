"""Run a float32 mono stdin/stdout test host against upstream 16 kHz WAVs."""
import array
import math
from pathlib import Path
import subprocess
import sys
import wave

def read(name):
    with wave.open(str(Path(sys.argv[1]) / name)) as f:
        assert (f.getnchannels(), f.getframerate(), f.getsampwidth()) == (1, 16000, 2)
        pcm = array.array("h", f.readframes(f.getnframes()))
        return array.array("f", (v / 32768 for v in pcm))

source = read("scenario1_voices_1_noisy.wav")
reference = read("scenario1_voices_3_fast_fp32.wav")
result = subprocess.run(sys.argv[2:], input=source.tobytes(), stdout=subprocess.PIPE, check=True)
output = array.array("f", result.stdout)
assert len(output) == len(source)
a, b = output[8480:], reference[8000:-480]
corr = sum(x*y for x,y in zip(a,b)) / math.sqrt(sum(x*x for x in a)*sum(y*y for y in b))
print(f"Aligned reference similarity: {corr:.7f}")
assert corr > 0.9999
