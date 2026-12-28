"""Check for output from firmware in the supported classic and color cores.
Run from the repository root with the Windows core directory and a directory of matching BINs.
"""
import csv, ctypes as c, sys, hashlib
from pathlib import Path
silent=[]
base,roms=map(Path,sys.argv[1:3])
core=c.CDLL(str(base.resolve()/'S1.dll'))
classic=c.CDLL(str(base.resolve()/'Classic.dll'))
screen=(c.c_ubyte*520)()
pcm=(c.c_short*1024)()
for color,path in [(False,'models'),(True,'s1')]:
    for i,(name,digest) in enumerate(csv.reader(open('android/assets/'+path+'.csv',encoding='utf-8-sig'))):
        data=(roms/(name if color else name+'.bin')).read_bytes()
        assert hashlib.sha256(data).hexdigest().upper()==digest
        if color:
            import tempfile
            with tempfile.TemporaryDirectory() as tmp:
                assert core.s1_open(i,data,len(data),str(Path(tmp)/'silent.s1').encode())
        else:
            assert classic.classic_boot(data,len(data),i)
        sounds,peak=0,0
        for j in range(1600):
            keys=(0,2,1,2,4,2,1,2,2,1,5,2,2,4,1,2)[j//50%16] if j%50<9 else 0
            if not color and i==8:keys=[2,4,1,2,8,4,5,1,8,2][j//60%10] if j%60<28 else 0
            if not color:
                value=classic.classic_tick(16,keys,screen)
            else:
                value=core.s1_frame(16,keys,None)
                if i>=23:
                    n=core.s1_pcm(pcm,512)
                    value=max(map(abs,pcm[:n]),default=0)
            if value:
                sounds+=1
                peak=max(peak,value)
            if sounds>=8: break
        if not sounds:silent.append(name)
        print(name, 'nonzero',sounds,'peak' if color and i>=23 else 'Hz',peak, flush=True)
v3=c.CDLL(str(base.resolve()/'PocketCore.dll'))
portable=c.CDLL(str(base.resolve()/'Portable.dll'))
out=(c.c_uint32*16384)()
for p in ['v3','color','meets-en']:
    rows=list(csv.reader(open('models.csv' if p=='v3' else 'android/assets/'+p+'.csv',encoding='utf-8-sig')))
    for name,digest in rows[:1 if p=='v3' else 9 if p=='color' else 6]:
        data=(roms/name).read_bytes()
        assert hashlib.sha256(data).hexdigest().upper()==digest
        if p=='v3':
            assert v3.boot(data,len(data))>0
            tick=v3.advance
        else:
            assert len(data)==8388608 and portable.initPet(data)
            tick=portable.tickPet
        sounds=peak=0
        for j in range(1600):
            keys=[0,2,1,2,4,2,1,2][j//50%8] if j%50<10 else 0
            hz=tick(16,keys,out)
            if hz>0:
                sounds+=1
                peak=max(hz,peak)
            if sounds>=8:break
        if not sounds:silent.append(name)
        print(name,'nonzero',sounds,'Hz',peak,flush=True)
if silent:raise SystemExit('No sound during probe: '+', '.join(silent))
