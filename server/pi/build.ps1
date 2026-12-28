$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\..\.."
$b='G:\Codex\Builds\TamaDesk-and-Friends\Pi'
New-Item -ItemType Directory -Force $b|Out-Null
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /platform:x64 /codepage:65001 /win32icon:app.ico /resource:docs\art\mametchi.png,Mascot /r:System.Web.Extensions.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$b\TamaLink-Setup.exe" server\pi\Setup.cs
if($LASTEXITCODE){throw "TamaLink setup build failed"}
