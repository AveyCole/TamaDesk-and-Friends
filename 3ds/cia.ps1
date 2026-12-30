$ErrorActionPreference='Stop'
$env:Path="G:\Codex\Cache\PocketV3\bt\bannertool-1.2.3-windows;G:\Codex\Cache\PocketV3\makerom;$env:Path"
& "$PSScriptRoot\build.ps1"
Set-Location G:\Codex\Builds\TamaDesk-and-Friends\Release140\3ds
python "$PSScriptRoot\banner.py" "$PSScriptRoot\icon-large.png"
bannertool makebanner -i banner.png -a tone.wav -o PocketV3.bnr
if($LASTEXITCODE){throw 'banner'}
makerom -f cia -ver 7188 -o PocketV3.cia -rsf "$PSScriptRoot\PocketV3.rsf" -target t -exefslogo -elf PocketV3.elf -icon PocketV3.smdh -banner PocketV3.bnr
if($LASTEXITCODE){throw 'cia'}







