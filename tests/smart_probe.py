"""python tests/smart_probe.py <watch.dll> <firmware dir>"""
import csv, ctypes as c, hashlib, sys, time
from pathlib import Path

lib=c.CDLL(str(Path(sys.argv[1]).resolve()))
screen=(c.c_uint16*16384)()
audio=(c.c_int16*2048)()
def tick(i):
    ms=(i+1)*1000//60-i*1000//60
    mask=[16,16,1,2,4,8,16,4][(i//85)%8] if i>=180 and i%85<14 else 0
    start=time.perf_counter()
    n=lib.watch_step(ms,mask,screen,audio)
    times.append((time.perf_counter()-start)*1000)
    assert 0<=n<=2048
    return hashlib.sha256(bytes(screen)).digest(),bytes(audio)[:n*2]

prev=None
for model,(name,digest) in enumerate(csv.reader(Path("android/assets/smart.csv").read_text().splitlines()),53):
    data=(Path(sys.argv[2])/name).read_bytes()
    assert hashlib.sha256(data).hexdigest().upper()==digest
    def boot():
        assert lib.watch_open(data,len(data),model)
    boot()
    if prev is not None:assert not lib.watch_state(prev,len(prev),1)
    times=[]
    frames=set()
    tones=0
    for frame in range(1800):
        v,a=tick(frame)
        frames.add(v)
        if any(a):tones+=1
        if frame%300==299:
            n=lib.watch_size()
            buf=(c.c_uint8*n)()
            assert lib.watch_state(buf,n,0)
            seq=[tick(i) for i in range(frame+1,frame+61)]
            boot()
            buf[10]^=1
            assert not lib.watch_state(buf,n,1)
            buf[10]^=1
            assert lib.watch_state(buf,n,1)
            again=[tick(i) for i in range(frame+1,frame+61)]
            assert [x[0] for x in seq]==[x[0] for x in again],(name,frame,'screen')
            assert [x[1] for x in seq]==[x[1] for x in again],(name,frame,'audio')
            boot()
            assert lib.watch_state(buf,n,1)
            prev=buf
    print(name,'distinct frames',len(frames),'sound frames',tones,'last save size',n,'p99 ms',round(sorted(times)[int(len(times)*.99)],2),flush=True)
    assert len(frames)>20 and tones>10
