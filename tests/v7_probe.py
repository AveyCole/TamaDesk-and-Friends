"""Run with path/to/V7.dll and the folder containing your two matching BINs."""
import csv,hashlib,sys,ctypes as c,time
from pathlib import Path
lib=c.CDLL(str(Path(sys.argv[1]).resolve()))
video=(c.c_ubyte*1498)()
pcm=(c.c_int16*2048)()
previous=None
for name,digest in csv.reader(open('android/assets/v7.csv')):
    data=(Path(sys.argv[2])/name).read_bytes()
    assert hashlib.sha256(data).hexdigest().upper()==digest
    size=lib.v7_open(data,len(data))
    assert size>0
    state=(c.c_ubyte*size)()
    if previous is not None:assert not lib.v7_state(previous,len(previous),1)
    peak=0
    times=[]
    images=set()
    sound_count=0
    def frame(i):
        mask=[2,2,2,2,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,2,4,2,1,2][(i//60)%30] if i%60<12 else 0
        if i<180:mask=0
        t=time.perf_counter()
        ms=(i+1)*1000//60-i*1000//60
        assert lib.v7_frame(ms,mask,video,pcm)
        times.append((time.perf_counter()-t)*1000)
        return bytes(video),bytes(pcm)[:ms*64]
    fails=audio=0
    for i in range(7200):
        v,a=frame(i)
        images.add(hash(v))
        peak=max(peak,max(pcm)-min(pcm))
        sound_count+=int(any(a))
        if i%479==478:
            assert lib.v7_state(state,size,0)
            seq=[frame(i+j) for j in range(1,61)]
            assert lib.v7_open(data,len(data))==size
            assert lib.v7_state(state,size,1)
            again=[frame(i+j) for j in range(1,61)]
            fails+=int([x[0] for x in seq]!=[x[0] for x in again])
            audio+=int([x[1] for x in seq]!=[x[1] for x in again])
            assert lib.v7_state(state,size,1)
    print(name,'images',len(images),'nonzero sound',sound_count,'replay mismatches',fails,audio,'p99 ms',round(sorted(times)[int(.99*len(times))],3),flush=True)
    assert fails==audio==0 and len(images)>10 and peak>256
    previous=state[:]
    previous=(c.c_ubyte*size)(*previous)
    assert not lib.v7_state(state,size-1,1)
    assert not lib.v7_frame(65,0,video,pcm)
    for _ in range(120):assert lib.v7_frame(17,0,video,None)
    assert lib.v7_state(state,size,0)
    state[123]^=1
    assert not lib.v7_state(state,size,1)
