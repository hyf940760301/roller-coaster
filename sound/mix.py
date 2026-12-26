from pathlib import Path
import numpy as np
import wave
from math import log10
rate=48000
def read(pat):
    with wave.open(str(next(Path('.').glob(pat))),'rb') as f:
        assert f.getframerate()==rate and f.getnchannels()==2 and f.getsampwidth()==2
        return np.frombuffer(f.readframes(f.getnframes()),'<i2').reshape(-1,2).astype(float)/32768.
a=read('original/music-15*.wav')
b=read('original/*-8s-*.wav')
c=read('original/*-4.5s-*.wav')
mix=np.zeros((rate*20,2))
def apply(clip,t0,gain,ins,outs,stretch=1.,channels=False):
    start=int(t0*rate)
    sec=min(round(stretch*len(clip)),len(mix)-start)
    t=np.arange(sec)/rate
    if stretch!=1.:
        cp=np.arange(sec)/stretch
        clip=np.stack([np.interp(cp,np.arange(len(clip)),ch) for ch in clip.T],axis=1)
    clip=clip[:sec]
    if channels:clip=clip[:,::-1]
    vol=10**(np.interp(t,*zip(*gain))/20.)
    fade=np.sin(.5*np.pi*np.clip((np.arange(sec)/(rate*ins)),0,1))**2
    fade*=np.sin(.5*np.pi*np.clip((np.arange(sec)[::-1]/(rate*outs)),0,1))**2
    mix[start:start+sec]+=clip*(vol*fade)[:,None]
apply(a,0,[(0,2.5)],.08,.54)
apply(b,11.32,[(0,4),(1.7,9),(2.85,10),(4,8),(5.1,4.4),(6.7,3.8)],1.19,.63,1.052)
apply(c,15.5,[(0,3),(1.5,3.8),(1.78,0),(2.3,-.8),(2.75,1.8),(3.75,5)],.59,.49)
apply(a[round(11.99*rate):round(13.66*rate)],16.36,[(0,-5),(.6,-4),(1.35,-6)],.69,.48,1.09,True)
apply(a[round(12.3*rate):round(13.58*rate)],18.25,[(0,-6),(1.23,-2)],.66,.49,1.38,True)
print('peak dBFS',20*log10(np.max(abs(mix))))
assert abs(mix).max()<.87
with wave.open('ride20.wav','wb') as f:
    f.setparams((2,2,rate,len(mix),'NONE',''))
    f.writeframes(np.round(mix*32767).astype('<i2').tobytes())
