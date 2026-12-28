"""Run python tests/color_stress.py path/to/S1.dll rom_folder 45 16 25 [legacy.dll].

Uses private firmware in catalog order. Slots are zero-based, end exclusive.
The timings measure host core calls including a frame copy, not display refresh.
"""
import csv,hashlib,sys,time,ctypes as c,tempfile
from pathlib import Path
def run(core,id,rom,save,seconds):
 data=rom.read_bytes()
 def launch():
  assert core.s1_open(id,data,len(data),str(save).encode()), (id,'open')
 def frame(ms,buttons):
  core.s1_frame(ms,buttons,screen)
  return bytes(screen)
 screen=(c.c_uint32*16384)()
 launch()
 dt=[];writes=[];changes=0;last=None;bad=0;stale=0;longest=0
 start=time.perf_counter()
 for n in range(seconds*60):
  t=time.perf_counter()
  # A mix of short and long presses, including Pix shutter.
  mask=[0,2,1,2,2,4,2,1,5,2,2,4,1,2,1,2][(n//90)%16] if n%90<9 else 0
  img=frame(((n+1)*1000)//60-(n*1000)//60,mask)
  dt.append((time.perf_counter()-t)*1000)
  if img!=last:changes+=1;stale=0
  else:stale+=1
  longest=max(longest,stale)
  last=img
  if (n+1)%607==0 or n+1==seconds*60:
   t=time.perf_counter()
   assert core.s1_autosave(), (id,n,'save')
   writes.append((time.perf_counter()-t)*1000)
   more=[hashlib.sha256(frame(17,j%4)).digest() for j in range(12)]
   assert core.s1_wait(),"async save failed"
   launch()
   restored=frame(0,0)
   if restored!=img:print("immediate",id,n);bad+=1
   if more!=[hashlib.sha256(frame(17,j%4)).digest() for j in range(12)]:print("continued",id,n);bad+=1
   launch()
 print('%2d %-22s changes=%d staticMax=%.1fs p99=%.2fms max=%.2fms late=%d saveMax=%.1fms restoreMismatch=%d wall=%.2fs'%(id,rom.stem,changes,longest/60,sorted(dt)[int(len(dt)*.99)],max(dt),sum(v>1000/60 for v in dt),max(writes),bad,time.perf_counter()-start),flush=True)
 # Replace a broken primary without overwriting the readable backup.
 assert core.s1_save()
 backup = Path(str(save)+'.bak')
 assert backup.is_file()
 for retry in range(2):
  good = backup.read_bytes()
  save.write_bytes(b'broken')
  launch()
  assert core.s1_save()
  assert backup.read_bytes()==good
  launch()
 return bad

def upgrade(legacy,core,i,data,save):
 screen=(c.c_uint32*16384)()
 path=str(save).encode()
 assert legacy.s1_open(i,data,len(data),path)
 for _ in range(125):
  legacy.s1_frame(16,0,screen)
 original=bytes(screen)
 assert legacy.s1_save()
 assert core.s1_open(i,data,len(data),path)
 core.s1_frame(0,0,screen)
 assert bytes(screen)==original,(i,'legacy save')
 assert core.s1_autosave()
 # Switching carts also has to wait for the previous write.
 assert core.s1_open(i,data,len(data),path)
 core.s1_frame(0,0,screen)
 assert bytes(screen)==original,(i,'upgrade')
if __name__=='__main__':
 core=c.CDLL(str(Path(sys.argv[1]).resolve()))
 legacy=c.CDLL(str(Path(sys.argv[6]).resolve())) if len(sys.argv)>6 else None
 path=Path(sys.argv[2])
 rows=list(csv.reader(Path('android/assets/s1.csv').read_text(encoding='utf-8-sig').splitlines()))
 with tempfile.TemporaryDirectory() as folder:
  bad=0
  for i in range(int(sys.argv[4]),int(sys.argv[5])):
   f=path/rows[i][0]
   assert hashlib.sha256(f.read_bytes()).hexdigest().upper()==rows[i][1].upper()
   if legacy:upgrade(legacy,core,i,f.read_bytes(),Path(folder)/("old%d.s1"%i))
   bad+=run(core,i,f,Path(folder)/('test%d.s1'%i),int(sys.argv[3]))
  if bad:sys.exit(1)
