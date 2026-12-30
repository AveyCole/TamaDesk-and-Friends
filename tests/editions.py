"""Run the same adapters used by the three desktop builds against a supplied archive."""
import sys,hashlib,ctypes as c,tempfile,zipfile,csv
from pathlib import Path
lib=c.CDLL(str(Path(sys.argv[1]).resolve()))
lib.edition_screen.restype=c.c_void_p
samples=(c.c_int16*2048)()
expected=list(csv.reader(Path('desktop-models.csv').read_text().splitlines()))[68:]
images={}
with zipfile.ZipFile(sys.argv[2]) as z:
 for ent in z.infolist():
  if ent.file_size not in (655360,786432,524288,98304,16777216):continue
  d=z.read(ent)
  h=hashlib.sha256(d).hexdigest().upper()
  if any(v==h for _,v in expected):images[h]=d
with tempfile.TemporaryDirectory() as tmp:
 for i,(name,h) in enumerate(expected,68):
  rom=images[h];dest=Path(tmp)/(name+'.sav')
  def boot():assert lib.edition_boot(i,rom,len(rom),str(dest).encode())
  def update(frame):
   keys=([1,2,4,2] if i<72 else [16,2,8,1])[(frame//75)%4] if frame%75<9 else 0
   assert lib.edition_tick(16,keys)
   n=lib.edition_pcm(samples,2048)
   return hashlib.sha256(c.string_at(lib.edition_screen(),32768)).digest(),bytes(samples)[:n*2]
  boot()
  result=[update(f) for f in range(750)]
  assert lib.edition_save()
  seq=[update(f) for f in range(750,800)]
  lib.edition_close();boot()
  again=[update(f) for f in range(750,800)]
  frames=len({x[0] for x in result})
  print(name,frames,'frames, tone',any(any(s) for _,s in result),'replay',seq==again,flush=True)
  assert frames>1 and seq==again
  lib.edition_close()
