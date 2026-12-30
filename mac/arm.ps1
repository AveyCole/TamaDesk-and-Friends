param([switch]$Intel)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
. "$PSScriptRoot/../zip-sources.ps1"
$env:TEMP=$env:TMP='G:\Codex\Temp\TamaDesk-and-Friends'
$env:ZIG_GLOBAL_CACHE_DIR='G:\Codex\Cache\PocketV3\zig-global'
$env:ZIG_LOCAL_CACHE_DIR='G:\Codex\Cache\PocketV3\zig-local'
$z='G:\Codex\Cache\PocketV3\arm64-sdk\zig-windows-x86_64-0.13.0\zig.exe'
$m='G:\Codex\Builds\TamaDesk-and-Friends\Release140\MacARM'
$target='aarch64-macos.11.0'
if($Intel){$target='x86_64-macos.11.0';$m='G:\Codex\Builds\TamaDesk-and-Friends\Release140\MacIntel'}
New-Item -ItemType Directory -Force -Path $m | Out-Null
$s1=(Get-ChildItem 3ds/s1/*.c).FullName
$more=@("extended/machine.c","extended/extra.c","extended/pix/pix_audio.c","extended/pix/pix_cpu.c","extended/pix/pix_hw.c","extended/pix/pix_ppu.c","extended/pix/pix_state.c","extended/pix/pix_machine.c","extended/pix/pix_pchost.c") | ForEach-Object {Join-Path $PSScriptRoot ("../"+$_)}
& $z cc @zipSources -fblocks -target $target -O2 -DV1_TS_EXACT -DV1_REGB -DV1_BZ_HW -DV1_K1_PULL -DTAMA_SMART -DT7_FASTRUN -DT7_VIDEO_CYCLES editions.c mini.c ura.c v7/bridge.c extended/smart_bridge.c extended/smart/unsp_core.c mac/main.c mac/core.c 3ds/s1port.c @s1 @more classic/bridge.c classic/cpu.c classic/hw.c classic/tamalib.c wii/t18/t18cpu.c wii/t18/t18soc.c -o "$m\TamaDesk"
if($LASTEXITCODE){throw "$target build failed"}

