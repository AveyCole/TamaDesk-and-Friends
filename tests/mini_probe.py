"""python tests/mini_probe.py <mini.dll> <Mini2017.bin>
Compile with MINI_DIAGNOSTICS to check timekeeping and progress in the ROM itself.
"""
import csv, ctypes as c, hashlib, sys
from pathlib import Path
data=Path(sys.argv[2]).read_bytes()
assert hashlib.sha256(data).hexdigest().upper()==next(csv.reader(Path('android/assets/mini.csv').read_text().splitlines()))[1]
lib=c.CDLL(str(Path(sys.argv[1]).resolve()))
lib.mini_ram.restype=c.POINTER(c.c_uint8)
n=lib.mini_open(data,len(data))
assert n>0
ram=lib.mini_ram()
state=(c.c_uint8*n)()
pixels=(c.c_uint8*256)()
samples=(c.c_int16*2048)()
def step(i):
    k=2 if i//50 in (3,6,9) and i%50<10 else 0
    lib.mini_step(20,k,pixels,samples)
    return bytes(pixels),bytes(samples)[:1280]
frames=set()
sounds=0
for i in range(6000):
    image,pcm=step(i)
    if any(pcm):sounds+=1
    if i>4000:frames.add(image)
    if i%400==399:
        assert lib.mini_state(state,n,0)
        seq=[step(i+k) for k in range(1,51)]
        assert lib.mini_open(data,len(data))==n
        state[46]^=1
        assert not lib.mini_state(state,n,1)
        state[46]^=1
        assert lib.mini_state(state,n,1)
        assert [step(i+k) for k in range(1,51)]==seq
        assert lib.mini_state(state,n,1)
print('Post-hatch frames',len(frames),'sound frames',sounds,'15 replay checks','mode',ram[0xba],flush=True)
assert len(frames)>=3 and sounds and ram[0xba]==4
def clock():
    return (ram[0x99]*60+ram[0x98])*120+ram[0x97]
start=clock()
modes=set()
# 62.5 ms is exactly 1/16 second. Alternate 62 and 63 ms.
for i in range(3600*16):
    lib.mini_step(62+(i&1),0,pixels,None)
    modes.add(ram[0xba])
print('One hour, half-second ticks', (clock()-start)%(24*60*120),'modes',sorted(modes))
assert (clock()-start)%(24*60*120)==7200
