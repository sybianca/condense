"""Generate deterministic diagnostic stimuli and level-matched WAV comparisons."""
import array, math, random, subprocess, sys, wave
from pathlib import Path
out=Path(sys.argv[1])
out.mkdir(exist_ok=True,parents=True)
rate=48000
rng=random.Random(310)
signal=array.array('f')
for i in range(6*rate):
    t=i/rate
    # Short noise bursts and sustained vowel-like harmonic excitation over a quiet probe.
    v=.024*math.sin(math.tau*305*t)
    for start,level in ((.1,.85),(.53,.43),(1.2,.72),(1.43,.34)):
        if t>=start: v+=level*math.exp(-28*(t-start))*rng.uniform(-1,1)
    for start,duration in ((2,.10),(3.1,1.55)):
        if start<=t<start+duration:
            gain=min(1,(t-start)*200,(start+duration-t)*200)
            v+=gain*sum(a*math.sin(math.tau*f*t) for f,a in [(135,.35),(675,.18),(1080,.15),(2430,.07)])
    signal.append(v*min(1,t*100,(6-t)*50))
def render(exe,style):
    result=subprocess.run([exe,str(style)],input=signal.tobytes(),capture_output=True,check=True)
    return array.array('f',result.stdout)
def rms(x):
    return math.sqrt(sum(v*v for v in x)/len(x))
tracks={'direct':signal}
for i,name in enumerate(['VCA','FET','Optical','Vari-Mu']):
    old,new=[render(exe,i) for exe in sys.argv[2:4]]
    if i in (0,3):
        assert old==new,name+' changed'
        tracks[name]=new
    else:
        tracks[name+'-020']=old
        tracks[name+'-030']=new
target=min(.8*rms(x)/max(map(abs,x)) for x in tracks.values())
for name,x in tracks.items():
    gain=target/rms(x)
    samples=array.array('h',(round(v*gain*32767) for v in x))
    with wave.open(str(out/(name+'.wav')),'wb') as f:
        f.setparams((1,2,rate,0,'NONE','NONE'))
        f.writeframes(samples.tobytes())
    print(name,round(20*math.log10(rms(samples)/32767),3),'dBFS RMS')
