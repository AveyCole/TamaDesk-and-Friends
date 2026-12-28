using System;
using System.Runtime.InteropServices;
// Monophonic buzzer. Six reusable 16 ms PCM buffers. Each emulated millisecond
// supplies its own frequency so a short tone survives a slower Windows repaint.
sealed class Buzzer : IDisposable {
 [StructLayout(LayoutKind.Sequential,Pack=2)] struct Format {
 public ushort tag,channels; public uint rate,bytes; public ushort align,bits,extra;
 }
 [StructLayout(LayoutKind.Sequential)] struct Header {
 public IntPtr data;public uint length,recorded;public IntPtr user;public uint flags,loops;public IntPtr next,reserved;
 }
 [DllImport("winmm.dll")] static extern int waveOutOpen(out IntPtr h,uint device,ref Format fmt,IntPtr callback,IntPtr state,uint flags);
 [DllImport("winmm.dll")] static extern int waveOutPrepareHeader(IntPtr h,IntPtr header,int size);
 [DllImport("winmm.dll")] static extern int waveOutUnprepareHeader(IntPtr h,IntPtr header,int size);
 [DllImport("winmm.dll")] static extern int waveOutWrite(IntPtr h,IntPtr header,int size);
 [DllImport("winmm.dll")] static extern int waveOutReset(IntPtr h);
 [DllImport("winmm.dll")] static extern int waveOutClose(IntPtr h);
 IntPtr handle; IntPtr[] headers=new IntPtr[6];int index,offset,phase;
 const int Rate=32000;
 static readonly int Size=Marshal.SizeOf(typeof(Header));
 short[] samples=new short[512];bool audible;
 public void Push(int hz){
 if(hz<1||hz>=Rate/2)hz=0;
 if(hz==0&&!audible&&offset==0)return;
 if(hz>0)audible=true;
 for(int i=0;i<32;i++){phase=(phase+hz)%Rate;samples[offset++]=(short)(hz==0?0:phase<Rate/2?2300:-2300);}
 FlushBlock();
 }
 public void Play(short[] pcm,int count,bool muted){
 for(int i=0;i<count;i++){
 short value=muted?(short)0:pcm[i];
 if(value!=0)audible=true;
 samples[offset++]=value;
 if(offset==samples.Length)FlushBlock();
 }
 }
 void FlushBlock(){
 if(offset<samples.Length)return;
 offset=0;if(!audible)return;audible=false;
 if(handle==IntPtr.Zero){
 var f=new Format{tag=1,channels=1,rate=Rate,bytes=Rate*2,align=2,bits=16};
 if(waveOutOpen(out handle,uint.MaxValue,ref f,IntPtr.Zero,IntPtr.Zero,0)!=0){handle=IntPtr.Zero;return;}}
 if(headers[index]==IntPtr.Zero){
 IntPtr mem=Marshal.AllocHGlobal(Size+1024);
 Marshal.StructureToPtr(new Header{data=IntPtr.Add(mem,Size),length=1024},mem,false);
 if(waveOutPrepareHeader(handle,mem,Size)!=0){Marshal.FreeHGlobal(mem);return;}
 headers[index]=mem;}
 IntPtr hdr=headers[index];
 if((Marshal.ReadInt32(hdr,24)&16)!=0)return;
 Marshal.Copy(samples,0,IntPtr.Add(hdr,Size),samples.Length);
 waveOutWrite(handle,hdr,Size);index=(index+1)%headers.Length;
 }
 public void Dispose(){
 if(handle==IntPtr.Zero)return;
 waveOutReset(handle);
 foreach(IntPtr h in headers)if(h!=IntPtr.Zero&&waveOutUnprepareHeader(handle,h,Size)==0)Marshal.FreeHGlobal(h);
 waveOutClose(handle);handle=IntPtr.Zero;}
}
