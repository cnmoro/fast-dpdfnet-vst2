import ctypes as c
from pathlib import Path
import time, wave
import numpy as np

import argparse
parser = argparse.ArgumentParser()
parser.add_argument("fixtures", type=Path, help="Path to fast-dpdfnet/docs/audio")
fixtures = parser.parse_args().fixtures
root = Path(__file__).resolve().parents[1]
plugin = c.CDLL(str(root / "FastDPDFNet.dll"))
class Effect(c.Structure):
    pass
E = c.POINTER(Effect)
F = c.POINTER(c.c_float)
D = c.CFUNCTYPE(c.c_ssize_t,E,c.c_int,c.c_int,c.c_ssize_t,c.c_void_p,c.c_float)
P = c.CFUNCTYPE(None,E,c.POINTER(F),c.POINTER(F),c.c_int)
Effect._fields_ = [('magic',c.c_int),('dispatch',D),('process',P),('set',c.c_void_p),('get',c.c_void_p),
    ('programs',c.c_int),('params',c.c_int),('ins',c.c_int),('outs',c.c_int),('flags',c.c_int),
    ('res1',c.c_void_p),('res2',c.c_void_p),('delay',c.c_int),('rq',c.c_int),('oq',c.c_int),('ratio',c.c_float),
    ('obj',c.c_void_p),('user',c.c_void_p),('uid',c.c_int),('version',c.c_int),('replace',P)]
plugin.VSTPluginMain.restype=E
plugin.VSTPluginMain.argtypes=[D]
@D
def host(e,op,index,value,ptr,opt):
    return 2400 if op==1 else 0

def read(name):
    with wave.open(str(fixtures / name)) as f:
        return np.frombuffer(f.readframes(f.getnframes()),'<i2').astype(np.float32)/32768
x=read("scenario1_voices_1_noisy.wav")
ref=read("scenario1_voices_3_fast_fp32.wav")
def run(rate, block, source):
    e=plugin.VSTPluginMain(host)
    assert e and e.contents.magic==0x56737450
    d=e.contents.dispatch
    for op,val,opt in [(0,0,0),(10,0,rate),(11,block,0),(12,1,0),(71,0,0)]:
        d(e,op,0,val,None,opt)
    delay=e.contents.delay
    y=np.empty_like(source)
    t0=time.perf_counter()
    for i in range(0,len(source),block):
        a=source[i:].ctypes.data_as(F); b=y[i:].ctypes.data_as(F)
        e.contents.replace(e,c.byref(a),c.byref(b),min(block,len(y)-i))
    rtf=(time.perf_counter()-t0)/(len(y)/rate)
    d(e,72,0,0,None,0); d(e,12,0,0,None,0); d(e,1,0,0,None,0)
    return delay,y,rtf

for rate in (16000,22050,44100,48000,96000):
    t=np.arange(round(len(x)*rate/16000))*16000/rate
    source=np.interp(t,np.arange(len(x)),x).astype(np.float32)
    ref_host=np.interp(t,np.arange(len(ref)),ref)
    lag,y,rtf=run(rate,128,source)
    corr=np.corrcoef(y[lag+rate//2:],ref_host[rate//2:-lag])[0,1]
    lag2,y2,_=run(rate,479,source)
    print(f"{rate} Hz delay={lag} samples ({lag*1000/rate:.2f} ms), corr={corr:.8f}, RTF={rtf:.5f}, callback diff={np.max(abs(y-y2))}",flush=True)
    assert lag==lag2 and np.array_equal(y,y2) and np.isfinite(y).all()
    assert corr > (.9999 if rate==16000 else .95)
