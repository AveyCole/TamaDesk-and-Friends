"""python tests/ura_probe.py <ura.dll> <UratamaJP.bin>"""
import csv, ctypes as c, hashlib, sys
from pathlib import Path
raw=Path(sys.argv[2]).read_bytes()
assert hashlib.sha256(raw).hexdigest().upper()==next(csv.reader(Path('android/assets/ura.csv').read_text().splitlines()))[1]
lib=c.CDLL(str(Path(sys.argv[1]).resolve()))
size=lib.ura_open(raw,len(raw))
assert size>12
state=(c.c_uint8*size)()
lcd=(c.c_uint8*970)()
pcm=(c.c_int16*2048)()
def frame(i):
    sec=i//60
    key=(2 if 3<=sec<=11 or 110<=sec<=116 else 1 if 118<=sec<=140 else 0) if i%60<12 else 0
    ms=(i+1)*1000//60-i*1000//60
    lib.ura_step(ms,key,lcd,pcm)
    return bytes(lcd),bytes(pcm)[:ms*64]
seen=set()
selected=set()
sound=0
for i in range(150*60):
    pixels,a=frame(i)
    if any(a):sound+=1
    if i>117*60:
        selected.update(j for j,v in enumerate(pixels[960:]) if v)
    seen.add(hash(pixels))
    if i%600==599:
        assert lib.ura_state(state,size,0)
        seq=[frame(i+k) for k in range(1,61)]
        assert lib.ura_open(raw,len(raw))==size
        state[20]^=1
        assert not lib.ura_state(state,size,1)
        state[20]^=1
        assert lib.ura_state(state,size,1)
        assert seq==[frame(i+k) for k in range(1,61)]
        assert lib.ura_state(state,size,1)
print('frames',len(seen),'active segments',sorted(selected),'sound frames',sound,'15 replay checks')
assert len(seen)>30 and selected==set(range(10)) and sound>30
