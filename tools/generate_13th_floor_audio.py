#!/usr/bin/env python3
"""Create an original 30-second stereo horror soundscape using only the Python standard library."""
import math, random, struct, wave, argparse
from pathlib import Path

SR=48000
DURATION=30.0
N=int(SR*DURATION)
L=[0.0]*N
R=[0.0]*N
rng=random.Random(43913)

def add_tone(start,duration,f0,gain=0.1,pan=0.0,f1=None,attack=.03,release=.2,partials=()):
    a=max(0,int(start*SR)); b=min(N,int((start+duration)*SR))
    if b<=a:return
    for i in range(a,b):
        t=(i-a)/SR; q=(i-a)/(b-a)
        env=min(1,t/max(attack,1e-4), (duration-t)/max(release,1e-4))
        env=max(0,env)
        freq=f0 if f1 is None else f0+(f1-f0)*q
        phase=2*math.pi*freq*t
        sample=math.sin(phase)
        for mul,amp in partials:
            sample+=amp*math.sin(phase*mul+.13*mul)
        sample*=gain*env
        L[i]+=sample*(1-pan)*.5
        R[i]+=sample*(1+pan)*.5

def add_noise(start,duration,gain=.05,pan=0.0,lowpass=.18,attack=.02,release=.18):
    a=max(0,int(start*SR));b=min(N,int((start+duration)*SR))
    state=0.0
    for i in range(a,b):
        q=(i-a)/(b-a)
        env=min(1,(i-a)/max(1,int(attack*SR)),(b-i)/max(1,int(release*SR)))
        raw=rng.uniform(-1,1)
        state+=(raw-state)*lowpass
        sample=state*gain*max(0,env)
        L[i]+=sample*(1-pan)*.5
        R[i]+=sample*(1+pan)*.5

# Constant electrical room tone and a low, slowly beating floor drone.
for f,g in [(43,.09),(46.4,.055),(86.7,.018),(129.5,.009)]:
    add_tone(0,DURATION,f,g,pan=-.08,f1=f*1.006,attack=1.8,release=1.0)
# Elevator motor descends, changes pitch, then dies as the doors open.
add_tone(3.6,7.1,68,.10,pan=.12,f1=39,attack=.7,release=1.3,partials=((2,.24),(3,.08)))
add_noise(4.0,6.7,.045,pan=-.12,lowpass=.11,attack=.5,release=.9)
# Button tone and floor relay clicks.
add_tone(1.0,.34,880,.19,pan=-.1,f1=660,attack=.004,release=.19,partials=((2,.22),))
for st in (7.82,8.28,9.12):
    add_tone(st,.085,1190,.11,pan=.2,attack=.001,release=.06)
    add_tone(st+.11,.07,740,.085,pan=.2,attack=.001,release=.05)
# Door motor is a strained pair of steel rollers.
add_noise(10.0,2.8,.075,pan=.0,lowpass=.22,attack=.25,release=.35)
add_tone(10.1,2.7,54,.09,pan=-.15,f1=71,attack=.2,release=.5,partials=((2,.32),(3,.13),(5,.05)))
# The corridor takes the room tone; two distant footsteps, then closer ones.
for st,pan in ((14.0,-.25),(15.35,.22),(17.05,-.14),(18.55,.18),(20.25,-.15)):
    add_tone(st,.29,61,.11,pan=pan,f1=39,attack=.006,release=.2,partials=((2,.26),(3,.1)))
    add_noise(st,.21,.05,pan=pan,lowpass=.33,attack=.002,release=.15)
# A backwards-feeling pulse before the shadow moves.
for st in (21.0,22.25,23.5,24.75):
    add_tone(st,.42,48,.10,pan=.0,f1=36,attack=.01,release=.3,partials=((2,.30),(4,.08)))
# A sharp metal latch when the figure turns; the upper partials decay quickly.
add_noise(25.95,.55,.16,pan=.15,lowpass=.42,attack=.001,release=.5)
add_tone(25.97,.72,930,.075,pan=-.2,f1=180,attack=.001,release=.66,partials=((2,.25),(3,.09),(5,.035)))
# Doors slam. A low impact is followed by a long metallic tail.
add_noise(27.05,.95,.22,pan=0,lowpass=.48,attack=.001,release=.82)
add_tone(27.06,1.25,39,.22,pan=0,f1=26,attack=.001,release=1.18,partials=((2,.5),(3,.2),(6,.07)))
add_tone(27.12,1.05,412,.065,pan=.12,f1=71,attack=.001,release=1.0)
# Close, irregular breathing in the last seconds, partly swallowed by the drone.
for st in (28.05,28.82,29.48):
    add_noise(st,.42,.045,pan=.1,lowpass=.06,attack=.06,release=.3)
    add_tone(st,.27,115,.018,pan=.08,f1=82,attack=.05,release=.23)
# Fade the entire mix with the visual cut.
for i in range(N):
    t=i/SR
    fade=max(0,min(1,(30-t)/.8))
    fade=min(1,t/1.2)*fade
    L[i]*=fade
    R[i]*=fade
peak=max(max(abs(v) for v in L),max(abs(v) for v in R),1e-6)
scale=min(.93,.9/peak)
out=argparse.ArgumentParser()
out.add_argument("output")
args=out.parse_args()
p=Path(args.output);p.parent.mkdir(parents=True,exist_ok=True)
with wave.open(str(p),"wb") as w:
    w.setnchannels(2);w.setsampwidth(2);w.setframerate(SR)
    buf=bytearray()
    for l,r in zip(L,R):
        buf.extend(struct.pack("<hh",int(max(-1,min(1,l*scale))*32767),int(max(-1,min(1,r*scale))*32767)))
    w.writeframes(buf)
print(f"WROTE {p} duration={DURATION:.1f}s peak={peak:.3f} samples={N}")
