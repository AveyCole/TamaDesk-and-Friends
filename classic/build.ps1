$ErrorActionPreference='Stop'
$env:TEMP=$env:TMP="G:\Codex\Temp\PocketV3"
Set-Location $PSScriptRoot
$b='G:\Codex\Builds\PocketV3'
& G:\Codex\Cache\PocketV3\tcc\tcc.exe -DV1_TS_EXACT -DV1_REGB -DV1_BZ_HW -DV1_K1_PULL -shared bridge.c cpu.c hw.c tamalib.c -o "$b\Classic.dll"
if($LASTEXITCODE){throw "core"}
$pics=0..9|ForEach-Object {"/resource:$_.img,skin$_"}
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /platform:x64 /target:winexe /out:"$b\TamaDesk-Classic.exe" /win32icon:..\app.ico /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll /resource:models.csv,models /resource:layout.csv,layout @pics /resource:..\3ds\art\mametchi.png,Mametchi ..\TamaMenu.cs Classic.cs ..\Buzzer.cs ..\DeskInfo.cs

