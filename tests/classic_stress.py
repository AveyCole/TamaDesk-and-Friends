"""Run: python tests/classic_stress.py path/to/Classic.dll firmware_directory"""
import ctypes as c
import csv
import hashlib
import sys
import time
from pathlib import Path

core = c.CDLL(str(Path(sys.argv[1]).resolve()))
screen = (c.c_ubyte * 520)()
roms = Path(sys.argv[2])

def tick(i):
    key = (1,2,4,0,2,1,2,4,1,2,2,0,16,32,64,128)[(i//90)%16] if i%90<9 else 0
    tone = core.classic_tick((i+1)*1000//60 - i*1000//60,key,screen)
    return bytes(screen),tone

def exercise(slot,name,digest):
    rom = (roms/(name+'.bin')).read_bytes()
    assert hashlib.sha256(rom).hexdigest().upper()==digest
    size = core.classic_boot(rom,len(rom),slot)
    assert size>0
    buf = (c.c_ubyte * size)()
    changed = mismatches = 0
    prev = None
    times = []
    for i in range(60*180):
        t = time.perf_counter()
        image,tone = tick(i)
        times.append((time.perf_counter()-t)*1000)
        changed += prev!=image
        prev = image
        if i%607==606:
            assert core.classic_state(buf,size,0)
            expected = [tick(j) for j in range(i+1,i+61)]
            assert core.classic_boot(rom,len(rom),slot)==size
            assert core.classic_state(buf,size,1)
            mismatches += expected!=[tick(j) for j in range(i+1,i+61)]
            assert core.classic_state(buf,size,1)
    print(name,'changes',changed,'mismatches',mismatches,'max_ms',round(max(times),3))
    return mismatches or changed<2

if '--variants' in sys.argv:
    with open('android/assets/vintage.csv',encoding='utf-8-sig') as f:
        failures = [exercise(int(slot),name,h) for name,h,slot in csv.reader(f)]
else:
    with open('android/assets/models.csv',encoding='utf-8-sig') as f:
        failures = [exercise(i,*row) for i,row in enumerate(csv.reader(f)) if row]
sys.exit(int(any(failures)))
