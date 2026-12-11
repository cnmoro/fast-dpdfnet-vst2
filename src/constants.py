import base64
import onnx
import numpy as np
from pathlib import Path
root = Path(__file__).resolve().parent
model = onnx.load(root.parent / "dpdfnet_baseline_bt_fp32.onnx")
meta = {item.key:item.value for item in model.metadata_props}
with (root / "constants.h").open("w") as out:
    for name, values in [
        ("filterBank", np.frombuffer(base64.b64decode(meta["erb_fb_f32_b64"]), "<f4")),
        ("initialErb", meta["erb_norm_init"].split(",")),
        ("initialSpec", meta["spec_norm_init"].split(","))]:
        print("constexpr float", name+"[] = {", file=out)
        for start in range(0, len(values), 16):
            print(", ".join(f"{float(v):.9e}f" for v in values[start:start+16])+",", file=out)
        print("};", file=out)
