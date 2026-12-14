"""Bei Ming, 60 seconds at 48 kHz. Score and effects made from oscillators,
filtered pressure noise, resonant cavities and impulses. No sample libraries."""
from pathlib import Path
import numpy as np
from scipy import signal
from scipy.io import wavfile

sr = 48000
N = sr * 60
rng = np.random.default_rng(82437)
work = Path(__file__).resolve().parent.parent / "work"
work.mkdir(exist_ok=True)
music = np.zeros((N, 2))
air = music.copy()
time = np.arange(N) / sr
tau = 2 * np.pi


def ramp(x, lo, hi):
    u = np.clip((x - lo) / (hi - lo), 0, 1)
    return u*u*(3-2*u)


def line(t, pairs):
    x, y = np.array(pairs).T
    return np.interp(t, x, y)


def timer(length):
    return np.arange(round(length * sr)) / sr


def filt(x, low, high, order=2):
    return signal.sosfilt(signal.butter(order, [low, high], btype='bandpass',
                                      fs=sr, output='sos'), x, axis=0)


def haze(n, low, high):
    y = filt(rng.standard_normal(n), low, high)
    return y / (1.e-9 + y.std())


def smooth(n, hz):
    a = rng.standard_normal(3+round(hz*n/sr))
    return np.interp(np.arange(n)*hz/sr, np.arange(len(a)), a)


def add(bus, pos, x, pan=0):
    k = int(pos * sr + .5)
    n = min(len(x), N-k)
    if n <= 0:
        return
    angle = (np.asarray(pan) + 1) * np.pi / 4
    bus[k:k+n, 0] += (x * np.cos(angle))[:n]
    bus[k:k+n, 1] += (x * np.sin(angle))[:n]


def phase(f):
    return tau/sr*np.cumsum(f)


def sea(pos, length, gain, low, high, onset, release, left=0, right=0, flutter=2):
    t = timer(length)
    shape = ramp(t, 0, onset)*ramp(t, length, length-release)
    field = gain*shape*(.89+.18*smooth(len(t), flutter))
    pan = left + (right-left) * ramp(t, 0, length)
    for d in (-1, 1):
        y = haze(len(t), low, high)
        gust = .8+.12*smooth(len(t), 2*flutter)
        add(air, pos, field*gust*y, np.clip(pan+.57*d, -.98, .98))


def pressure(pos, f, length, power, pan=0):
    t = timer(length)
    p = phase(f * (1+.94*np.exp(-t*7)-.17*t/length))
    ring = .86*np.sin(p)+.36*np.sin(p*2.01)+.12*np.sin(3.02*p)
    front = haze(len(t), 44, 287)*.3*np.exp(-t*4.7)
    y = (ring+front)*power*ramp(t, 0, .06)*np.exp(-t*3.6/length)
    add(air, pos, y*ramp(t, length, .78*length), pan)


def call(pos, f, length, power, pan):
    t = timer(length)
    p = t/length
    freq = line(p, [(0,.82),(.12,.94),(.44,1.09),(.59,1.067),(.67,.99),(1,.77)])
    w = phase(f*freq*(1+.011*np.sin(17*t)+.004*smooth(len(t), 11)))
    y = np.sin(w)+.51*np.sin(2.007*w)+.21*np.sin(3*w+np.sin(t*7))+.14*np.sin(w*4.01)
    y += .13*haze(len(t), f*.95, f*4)
    envelope = ramp(p, 0, .29)*ramp(p, 1, .55)
    add(music, pos, y*power*envelope, pan*(1-1.6*p))


def bow(pos, f, length, power, attack, tail, pan, bend=0):
    t = timer(length)
    size = len(t)
    shape = ramp(t, 0, attack)*ramp(t, length, length-tail)
    for k in (-1, 1):
        tremor = np.sin(tau*4.83*t+.55*smooth(size, 3))
        d = 1+.0024*k+.0018*smooth(size, 7)+.0029*tremor
        p = phase(f*d*(1+bend*ramp(t, .67*length, length)))
        hair = haze(size, 211, 2690)
        y = .043*hair
        for h in range(1, 11):
            formant = 1+.44*np.exp(-((f*h-472)/87)**2)
            amp = (.78+.27*shape+.07*smooth(size, 4))**(.78*h)
            y += formant*np.sin(h*p+rng.random()*tau+.02*h*hair)*amp/(h**1.52)
        add(music, pos, power*shape*y*.64, np.clip(pan+k*.37, -.98, .98))


def bronze(pos, f, power, pan):
    t = timer(6.2)
    y = np.zeros(len(t))
    for h, a, d in [(1,1,2.2),(2.003,.64,1.52),(2.99,.22,.67),(4.19,.13,.47),
                    (5.328,.118,.64),(8.47,.25,.19),(10.1,.091,.12)]:
        y += np.sin(tau*f*h*t+.19)*a*np.exp(-t/d)
    y += .084*haze(len(t), 600, 4290)*np.exp(-t*58)
    add(music, pos, power*y*ramp(t, 0, .006)*ramp(t, 6.2, 4.11), pan)


def beads(pos, length, count, power, high):
    for _ in range(count):
        start = rng.random()
        f = rng.uniform(high*.17, high)
        t = timer(rng.uniform(.028, .23))
        v = np.sin(tau*f*t*(1+.097*t/t[-1]))*np.exp(-t*6.8/t[-1])*ramp(t,0,.0018)
        add(air,pos+start*length,v*power*rng.random()**2*np.sin(np.pi*start)**.5,
            rng.uniform(-1,1))


# Enter as if listening through bone.
sea(0, 29.9, .021, 38, 242, 1.55, 2.72)
sea(0, 9, .0087, 311, 1171, .42, 6.1, -.6, .4)
beads(.24, 5.5, 111, .029, 1846)
call(.41, 113, 4.37, .047, -.4)
pressure(1.05, 37, 1.95, .123)
pressure(2.38, 33, 2.24, .087)
sea(2.51, 4.27, .023, 66, 490, 1.36, 2.69, -.52, .81)
sea(6.52, 3.4, .021, 65, 507, 1, 2, .51, -.21)
beads(6.62, 3.1, 68, .015, 2114)
call(7.31, 60.8, 6.33, .052, .6)
pressure(10.12, 39.5, 4.19, .12, .23)
sea(11.04, 8.53, .036, 28, 130, 3.92, 4.52)
sea(12.74, 6.61, .013, 300, 1353, 3.48, 2.71, -.77, .67)
bronze(3.9, 293.66, .041, -.43)
bronze(9.91, 220.0, .043, .38)
bow(5, 73.416, 12.83, .033, 4.1, 4.22, -.17)
bow(11.6, 110, 7.3, .042, 4, 2.55, .32)
bow(13.63, 164.81, 6.28, .029, 2.67, 2.56, -.32)
bronze(17.85, 329.628, .044, .47)
call(18.15, 51.4, 5.89, .073, -.19)
# Distant compression before the body crosses the sea surface.
pressure(20.83, 37.2, 5.17, .18)
sea(20.88, 8.86, .047, 32, 217, 3.68, 1.39, .7, -.45)
sea(21, 8.64, .022, 242, 1061, 6.69, 1.2)
sea(24.7, 5.38, .026, 640, 2974, 4.08, .53)
beads(23, 6.67, 1973, .018, 2018)
bow(20.5, 73.416, 11, .038, 4.71, 3.9, -.37)
bow(22.7, 110, 10, .037, 4.8, 3.4, .23)
bow(24.2, 146.83, 8, .041, 4.35, 3.2, -.28)
bow(26.03, 220, 7, .021, 3, 2.4, .37)
pressure(26.65, 40, 4.88, .21)
sea(26.72, 5.61, .039, 113, 670, .2, 4.55)
# Passing the port. Two separate washes clear the left and right ear.
for i, side in enumerate([-.66, .71]):
    a = 29.45+.29*i
    pressure(a, 48.4, 2.22, .096, side)
    sea(a-.28, 4.22, .042, 180, 1520, .31, 3.4, side, -.23*side, 11)
    sea(a-.19, 3.83, .026, 880, 7910, .29, 3.5, side, .44*side, 16)
    beads(a-.24, 3.72, 1107, .032, 5623)
sea(29.48, 23.68, .012, 136, 1470, 1.5, .31)
sea(29.49, 7.77, .024, 61, 281, .64, 3.1)
sea(31.63, 5.13, .027, 351, 3085, 2.5, 1.9, -.83, .83, 6)
beads(32.9, 4.15, 1385, .023, 3764)
bronze(31.94, 440, .037, -.38)
bow(30.47, 196, 6.7, .037, 4.4, 1.13, -.32)
bow(32.02, 246.94, 5.2, .031, 3.7, 1.26, .3)
bow(32.68, 369.99, 4.73, .022, 2.62, 1.61, .16)
sea(33.38, 3.53, .032, 36, 203, 1.66, 1.55)
# Primary feathers accelerate late, in staggered groups.
for i in range(7):
    sea(36.98+i*.069, 1.21, .017, 158+42*i, 748+371*i, .63, .54, -.9, .83, 12)
sea(37.12, 3.08, .052, 48, 222, .78, 2.2, -.46, .52)
pressure(37.839, 38.92, 4.66, .256)
sea(37.67, 5.62, .039, 191, 1456, .36, 4.68, -.57, .91)
sea(38, 15.18, .018, 24, 153, 5.3, .28)
sea(39, 14.06, .0091, 1104, 8338, 4.21, .24, -.22, .52)
sea(40.3, 4.6, .022, 72, 930, 2.05, 2.11, .62, -.42)
sea(43, 9.97, .016, 130, 1211, 3.4, .36, -.77, .48)
sea(46.74, 5.6, .023, 38, 361, 3.43, 2.17, .63, -.7)
# An open fifth and a high answering line, carried across the cut.
for a,f,length,p,pan in [(37.88,49,9,.079,-.04),(38.27,98,10,.064,.13),
                          (38.69,146.83,9.4,.049,-.44),(39.45,220,8.1,.044,.44),
                          (40.41,293.66,6.3,.036,-.35),(41.73,440,5,.021,.54),
                          (43.1,329.63,6.4,.032,.12),(46.2,246.94,5.7,.037,.31),
                          (45.68,73.416,9.5,.062,.03),(47.1,110,8.6,.044,-.21),
                          (48.2,146.83,5.2,.042,.25),(49.5,220,4.7,.026,-.48)]:
    bow(a,f,length,p,min(2.57,length*.39),min(3.71,length*.59),pan)
for a,f,p,pan in [(38.25,293.66,.062,.15),(41.24,440,.031,.28),(43,659.25,.041,-.28),
                  (45.91,493.88,.038,.4),(48.61,329.63,.039,.17),(51.37,220,.045,-.44)]:
    bronze(a,f,p,pan)
sea(52.94, 7.04, .018, 42, 269, .13, 1.99)
call(53.35, 113, 5.65, .038, .33)
sea(54.97, 3.6, .024, 38, 201, 1.53, 1.86, -.72, .74)
pressure(56.21, 37, 3.33, .112)
beads(56.9, 2.71, 32, .021, 1296)
bronze(57.36, 293.66, .032, -.43)
# A pressure wave precedes the first pitch. A soft near-field hiss at
# the right edge trails the large stroke by the time it takes to contact.
sea(17.9, 3.91, .026, 43, 177, 2.74, 1.16, -.61, .33, 1.7)
sea(38.19, 2.71, .018, 458, 4960, .48, 2.15, .84, .2, 10)
beads(38.33, 1.82, 444, .018, 3738)
# Sparse early reflections and a diffuse stereo tail with high frequency loss.
for channel in [0,1]:
    t = timer(4.5)
    ir = filt(rng.normal(size=len(t)), 86, 4496)*np.exp(-1.56*t)*ramp(t,.029,.121)
    ir = ir / np.sqrt(ir@ir)
    for delay in [.037,.083,.118,.163,.247]:
        ir[int((delay+rng.uniform(-.011,.011))*sr)] += rng.uniform(.11,.27)
    music[:,channel] += .29*signal.oaconvolve(music[:,channel],ir)[:N]
# Keep the same performance up to the breach. The mic stays at the
# surface. A low front from both shoulders arrives first, followed by
# a descending resonance as the breastbone and tail clear the listener.
for side in (-1,1):
    sea(33.01+.29*side,4.22,.018,78,636,1.91,1.18,.61*side,.91*side,4)
    sea(34.2+.22*side,2.66,.009,674,5113,.79,1.72,.72*side,.28*side,11)
    sea(37.31,3.21,.019,82,1044,.67,2.38,.12*side,.88*side,5)
    sea(39.09+.1*side,3.29,.025,51,474,1.2,2.01,.9*side,.34*side,4)
    for i in range(5):
        sea(39.8+i*.136+.06*side,.89,.009,392+126*i,2810+419*i,.42,.47,.33*side,.95*side,11)
t=timer(4.1)
shape=ramp(t,.06,1.57)*ramp(t,4.04,1.88)
w=phase(71.22-32.6*ramp(t,.93,2.64)+.93*smooth(len(t),3))
f=shape*(np.sin(w)+.36*np.sin(w*2.027)+.21*np.sin(w*4.1))
add(air,38.65,.099*f,.19*np.sin(1.5*t))
pressure(40.19,34,2.93,.11,-.07)
sea(40.42,2.21,.011,886,7194,.68,1.4,.48,-.71,13)
beads(41.39,1.83,196,.016,4792)
# Sweep out along the waterline on the first loading stroke. The wide
# transient leads the lower resonance by the time it takes to break.
for side in (-1,1):
    at=34.89+.026*side
    sea(at,1.48,.043,66,465,.143,1.16,.51*side,.95*side,6)
    sea(at+.108,1.55,.017,483,3974,.205,1.29,.39*side,.82*side,9)
pressure(35.047,44.2,1.77,.164,.015)
beads(35.37,1.29,163,.011,2852)
# The hinge loads quietly. The left and right water hits stay apart
# from the existing chest resonance, with a small interval before lift.
for s in (-1, 1):
    hit=37.457+.026*s
    sea(hit,1.17,.059,94,577,.136,.82,.58*s,.93*s,5)
    sea(hit+.151,1.84,.018,508,4720,.237,1.37,.72*s,.85*s,13)
    sea(hit+.645,1.4,.022,120,1131,.279,1.04,.63*s,.21*s,8)
beads(38.07,1.29,267,.011,4673)
pressure(37.592,56.6,.93,.127,-.033)
mix = music+air
mix *= (.17+.83*np.maximum(ramp(time,37.12,36.28),ramp(time,37.106,37.674)))[:,None]
mix *= (ramp(time,0,.37)*ramp(time,59.96,58.41))[:,None]
mix = signal.sosfilt(signal.butter(2, 24, 'highpass',fs=sr,output='sos'),mix,axis=0)
mix = .854*np.tanh(2.48*mix)
wavfile.write(work/'mix.wav',sr,mix.astype('float32'))
print('Peak',abs(mix).max(),'RMS',np.sqrt((mix*mix).mean()))
