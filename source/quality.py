"""Check master timing, edited exposure changes and channel alignment."""
from pathlib import Path
import json
import subprocess as sp
import sys
import numpy as np
from scipy.io import wavfile
from scipy import signal

movie = Path(sys.argv[1]).resolve(strict=True)
work = Path(__file__).resolve().parent.parent / 'work'
ff = ['ffmpeg', '-v', 'error', '-xerror', '-i', str(movie)]
probe = json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-of','json',str(movie)]))
video, audio = probe['streams']
assert video['avg_frame_rate']=='24/1' and int(video['nb_frames'])==1440
assert int(audio['sample_rate'])==48000 and audio['channels']==2
samples = sp.check_output(ff+['-map','0:a:0','-f','f32le','-'])
decoded = np.frombuffer(samples,dtype='<f4').reshape(-1,2)
rate, ref = wavfile.read(work/'mix.wav')
assert rate == 48000 and ref.shape == (60*rate,2)
assert 0 <= len(decoded)-len(ref) < 1024 and np.isfinite(decoded).all()
assert abs(decoded).max() < .995
for t in [.36,10,20.25,29.45,34.88,37.45,37.77,38.18,43,53,57.36]:
    offset = int(t*rate)
    for ch in [0,1]:
        a,b = [x[offset:offset+rate,ch].astype(float) for x in [decoded,ref]]
        delay = signal.correlate(a,b).argmax()-len(a)+1
        corr = np.corrcoef(a,b)[0,1]
        print(f"{t:5.2f} s ch{ch+1} audio lag {delay:3d} samples  correlation {corr:.5f}")
        assert abs(delay)<12 and corr>.96
pix = sp.check_output(ff+['-map','0:v:0','-vf','scale=160:90,crop=160:66',
                         '-pix_fmt','gray','-f','rawvideo','-'])
a = np.frombuffer(pix,np.uint8).reshape(1440,66,160)
lum = a.mean(axis=(1,2))
change = abs(np.diff(a.astype(np.int16),axis=0)).mean(axis=(1,2))
print('Largest adjacent changes, entering frames',np.argsort(-change)[:8]+1)
print('Frames with identical small luma images',np.flatnonzero(change==0))
print('Peak change in mean brightness at 54 to 58.5 s',abs(np.diff(lum[1296:1404])).max())
print('First and last frame brightness',lum[0],lum[-1])
print('Max decoded sample level',20*np.log10(abs(decoded).max()),'dBFS')
assert np.all(change[19:-5]>.001) and max(lum[0],lum[-1])<1
