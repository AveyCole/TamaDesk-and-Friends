"""Run python3 tests/import3ds.py /path/to/import3ds /path/to/owned-ROMs.zip from the source tree.
The executable is tests/import3ds.c + 3ds/rom_import.c with minizip, zlib and Mbed TLS 3.
All fixtures are built inside a fresh temporary directory."""
import csv
import hashlib
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

exe=Path(sys.argv[1]).resolve()
roms=zipfile.ZipFile(sys.argv[2])
models=dict(csv.reader(Path('console-models.csv').read_text(encoding='utf-8-sig').splitlines()))
def sha(data):
    return hashlib.sha256(data).hexdigest().upper()
by_hash={sha(roms.read(f)):f for f in roms.namelist() if roms.getinfo(f).file_size<=8388608}
def image(name):
    return roms.read(by_hash[models[name]])
assert len(models)==72
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    home=root/'3ds/PocketV3'
    inbox=root/'TamaROMs'
    home.mkdir(parents=True)
    inbox.mkdir()
    shutil.copy('console-models.csv',root/'models.csv')
    def run(force=0,cancel=0):
        row=list(map(int,subprocess.check_output([str(exe),str(force),str(cancel)],cwd=root).split()))
        print(row,flush=True)
        return row
    assert run()[1:]==[0]*7
    (home/'my old save.sav').write_bytes(b'untouched')
    (home/'arbitrary name.BIN').write_bytes(image('ConnectionV3EN.bin'))
    (inbox/'random.dump').write_bytes(image('MeetsSanrioEN.bin'))
    (inbox/'different.bin').write_bytes(bytes(524288))
    with zipfile.ZipFile(inbox/'Mixed.ZIP','w',zipfile.ZIP_DEFLATED) as z:
        z.writestr('../../escape.bin',image('ONFairyEN.bin'))
        z.writestr('folder/also random',image('ONFairyEN.bin'))
        z.writestr('folder/readme',b'ignore')
    assert run(1,4)[-1]==1 and not list(home.glob('*.importing'))
    row=run()
    assert row[2:]==[3,1,2,0,0,0]
    assert not (root/'escape.bin').exists()
    assert run()[1:]==[0]*7
    assert run(1)[2]==0
    (home/'ONFairyEN.bin').unlink()
    assert run()[2]==1
    (home/'bad.zip').write_bytes(b'not a zip')
    (home/'P1.bin').write_bytes(bytes(12288))
    (inbox/'other.rom').write_bytes(image('P1.bin'))
    row=run()
    assert row[5]>0 and row[6]>0 and (home/'P1.bin').read_bytes()==bytes(12288)
    (home/'bad.zip').unlink()
    (home/'P1.bin').unlink()
    (inbox/'other.rom').unlink()
    shutil.copy(sys.argv[2],inbox/'all.zip')
    row=run()
    assert row[2]==len(set(models.values())&set(by_hash))-3 and row[5:]==[0,0,0]
    for name,digest in models.items():
        if digest not in by_hash:continue
        assert sha((home/name).read_bytes())==digest,name
    assert run()[1:]==[0]*7
    assert (home/'my old save.sav').read_bytes()==b'untouched'
    assert (home/'arbitrary name.BIN').read_bytes()==image('ConnectionV3EN.bin')
    print('PASS',len(set(models.values())&set(by_hash)), 'destinations, original files, cancellation, conflicts and cache')
