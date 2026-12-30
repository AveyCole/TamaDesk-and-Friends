using System;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.ComponentModel;

partial class Library {
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
 static extern IntPtr LoadLibraryEx(string path,IntPtr file,uint flags);

 // Load the packaged native libraries by absolute path. Versions can coexist.
 static void PrepareCores(){
  var assembly=Assembly.GetExecutingAssembly();
  string baseDir=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"TamaDeskLocal","Cores",assembly.ManifestModule.ModuleVersionId.ToString("N"));
  Directory.CreateDirectory(baseDir);
  foreach(string file in new[]{"editions.dll","S1.dll","Classic.dll","PocketCore.dll","Portable.dll","pocket_on.dll"}){
   string target=Path.Combine(baseDir,file);
   using(var source=assembly.GetManifestResourceStream("core."+file)){
    if(source==null)throw new IOException("Missing packaged core "+file);
    if(!File.Exists(target)){
     string tmp=target+"."+Guid.NewGuid().ToString("N");
     try{
      using(var output=new FileStream(tmp,FileMode.CreateNew,FileAccess.Write,FileShare.None))source.CopyTo(output);
      try{File.Move(tmp,target);}catch(IOException){if(!File.Exists(target))throw;}
     }finally{if(File.Exists(tmp))File.Delete(tmp);}
     source.Position=0;
    }
    using(var disk=File.OpenRead(target)){
     if(source.Length!=disk.Length||Hash(source)!=Hash(disk))throw new IOException("Damaged core. Close TamaDesk and remove "+target+" to restore it.");
     if(LoadLibraryEx(target,IntPtr.Zero,0x900)==IntPtr.Zero)throw new Win32Exception();
    }
   }
  }
 }
}
