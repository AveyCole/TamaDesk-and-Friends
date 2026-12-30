"""Check platform catalogs and, optionally, a private ZIP without extracting firmware."""
from pathlib import Path
from hashlib import sha256
import ast
import csv
import json
import re
import sys
import zipfile

root = Path(__file__).resolve().parent.parent

def read(name):
    return (root / name).read_text(encoding="utf-8-sig")

def records(name):
    return [(n, d) for n, d, *_ in csv.reader(read(name).splitlines()) if n]

def array(path, key):
    match = re.search(key + r'\s*=\s*\{([^}]+)\}', read(path))
    return json.loads('[' + match[1] + ']')

catalog = records("models.csv")
assert len(catalog) == len(set(n for n, _ in catalog)) == len(set(d for _, d in catalog)) == 51
assert all(re.fullmatch("[a-fA-F0-9]{64}", d) for _, d in catalog)
classics = [(n + '.bin', d) for n, d in records("classic/models.csv")]
assert classics == [catalog[16]] + catalog[33:42]
assert records("android/assets/meets-en.csv") == catalog[10:16]
assert records("android/assets/s1.csv") == catalog[17:33] + catalog[42:]
assert records("android/assets/color.csv") == catalog[1:10]
assert records("android/assets/models.csv") == records("classic/models.csv")
assert records("color.csv") == catalog[1:10]
desktop = records("desktop-models.csv")
portable = records("console-models.csv")
assert desktop[:72]==portable and portable[:51]==catalog
assert len(desktop)==len(set(d for _,d in desktop))==74
android = catalog + sum((records("android/assets/"+name+".csv") for name in ("vintage","v7","ura","mini","smart","wave1")),[])
assert len(set(d for _,d in android))==75 and set(d for _,d in desktop).issubset(d for _,d in android)
mac = list(zip(array("mac/models.h", r'names\[\]'), array("mac/models.h", r'hashes\[\]')))
assert mac == catalog[:10] + classics + catalog[10:16] + catalog[17:33] + desktop[42:]
for src in ["wii/models.inc", "3ds/colorport.c"]:
    console = array(src, r'names\[\]')
    assert console == [Path(n).stem for n, _ in [catalog[i] for i in (0,3,2,1,9,7,8,6,5,4)] + portable[10:]]
assert len(array("3ds/shells.inc",r'modelPhoto\[\]')) == len(catalog)
assert "current>=51?0" in read("3ds/shells.inc")
# Console menu order is a permutation of the permanent model identifiers.
order = [i + 6 if 4 <= i < 10 else i - 6 if 10 <= i < 16 else i for i in range(72)]
assert [order[i] for i in order] == list(range(72))
for src, key in [("3ds/picker.py","titles"),("wii/menu.py","items")]:
    labels = ast.literal_eval(next(line.split("=",1)[1] for line in read(src).splitlines() if line.startswith(key+"=")))
    labels += ast.literal_eval(next(line.split("+=",1)[1].strip() for line in read(src).splitlines() if line.startswith(key+" +=")))
    assert len(labels) == 72
    if key == "titles":
        assert all(labels[order[i]].endswith(" EN") for i in range(4,10))
        assert all(labels[order[i]].endswith(" JP") for i in range(10,16))
if len(sys.argv) > 1:
    with zipfile.ZipFile(sys.argv[1]) as z:
        sizes = {sha256(z.read(f)).hexdigest().upper(): f.file_size for f in z.infolist()
                 if not f.is_dir() and f.file_size <= 16777216}
    missing = [n for n, d in android if d not in sizes]
    if missing:
        sys.exit('Missing revisions: ' + ', '.join(missing))
    assert [sizes[d] for _, d in mac] == array("mac/models.h", r'sizes\[\]')
    assert [sizes[d] for _, d in catalog[17:33]] == array("3ds/s1port.c",r'lengths\[\]')
print("75 Android, 74 Windows and Mac, 72 Wii and 3DS, 51 iOS IPA")
