$ErrorActionPreference="Stop"
$env:TEMP=$env:TMP="G:\Codex\Temp\PocketV3"
Set-Location $PSScriptRoot
$b='G:\Codex\Builds\TamaDesk-and-Friends\TamaDesk'
New-Item -ItemType Directory -Force $b|Out-Null
$tcc='G:\Codex\Cache\PocketV3\tcc\tcc.exe'
& $tcc -shared pocket.c -o "$b\PocketCore.dll"
if($LASTEXITCODE){throw "V3"}
& $tcc -DV1_TS_EXACT -DV1_REGB -DV1_BZ_HW -DV1_K1_PULL -shared classic\bridge.c classic\cpu.c classic\hw.c classic\tamalib.c -o "$b\Classic.dll"
if($LASTEXITCODE){throw "classic"}
$pics=0..9|ForEach-Object {"/resource:classic\$_.img,skin$_"}
$photos=1..32|ForEach-Object {"/resource:photos\$_.img,Photo$_"}
python -c "from PIL import Image; import sys; [Image.open('3ds/shells/'+str(n)+'.img').convert('RGB').resize((112,112),Image.Resampling.LANCZOS).save(sys.argv[1]+'/Toy'+str(i)+'.png') for i,n in enumerate([4,2,0,12,10,8,3,6,1])]" $b
if($LASTEXITCODE){throw 'Shell thumbnails'}
$art=0..8|ForEach-Object {"/resource:$b\Toy$_.png,Toy$_"}
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /main:Library /platform:x64 "/resource:$PSScriptRoot\mobile\res\raw\typingdots.wav,typingdots.wav" "/resource:$PSScriptRoot\mobile\res\raw\received.wav,received.wav" /target:winexe "/resource:$PSScriptRoot\v3symbols.h,LcdSymbols" /out:"$b\TamaDesk.exe" /win32icon:app.ico /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll /r:"$env:windir\Microsoft.NET\Framework64\v4.0.30319\Microsoft.VisualBasic.dll" /resource:classic\models.csv,models /resource:classic\layout.csv,layout /resource:color.csv,color /resource:Shells1.png,Shells1.png /resource:Shells2.png,Shells2.png @pics @photos @art /resource:3ds\art\mametchi.png,Mametchi Pocket.cs Buzzer.cs Skin.cs TamaMenu.cs Link.cs classic\Classic.cs Library.cs DeskInfo.cs /r:System.Net.Http.dll /r:System.Security.dll /r:System.Web.Extensions.dll "$PSScriptRoot\Handoff.cs" "$PSScriptRoot\Friends.cs"
if($LASTEXITCODE){throw 'TamaDesk'}
Copy-Item 'G:\Codex\Builds\PocketV3\TamaDeskRust\release\pocket_on.dll' $b -Force
