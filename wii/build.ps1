$ErrorActionPreference="Stop"
$dk='C:\devkitPro'
. "$PSScriptRoot/../zip-sources.ps1"
$env:TEMP=$env:TMP='G:\Codex\Temp\TamaDesk-and-Friends'
$env:Path="$dk\devkitPPC\bin;$dk\tools\bin;$env:Path"
Set-Location $PSScriptRoot
$b="G:\Codex\Builds\TamaDesk-and-Friends\Release140\wii"
$dir="$b\apps\PocketTama"
New-Item -ItemType Directory -Force $dir |Out-Null
python menu.py  $b
if($LASTEXITCODE){throw "menu"}
$shared=@('s1wii.c','p1wii.c','..\3ds\s1\cpu.c','..\3ds\s1\device.c','..\3ds\s1\mem.c','..\3ds\s1\lcd.c','..\3ds\s1\disasm.c','..\3ds\s1\periph.c','..\3ds\s1\pn512.c','..\3ds\s1\nfcpeer.c','linkwii.c','..\3ds\s1\state.c','..\classic\cpu.c','..\classic\tamalib.c','..\classic\hw.c','..\classic\bridge.c')
# Redirect only TLS library time reads, leaving the pet and system clock untouched.
powerpc-eabi-objcopy --redefine-sym time=wiitama_tls_time "$b\tls\libfriends.a" "$b\tls\libutc.a"
if($LASTEXITCODE){throw 'TLS clock'}
$more=@("extended/machine.c","extended/extra.c","extended/pix/pix_audio.c","extended/pix/pix_cpu.c","extended/pix/pix_hw.c","extended/pix/pix_ppu.c","extended/pix/pix_state.c","extended/pix/pix_machine.c","extended/pix/pix_pchost.c") | ForEach-Object {Join-Path $PSScriptRoot ("../"+$_)}
powerpc-eabi-gcc -DT7_FASTRUN -DT7_VIDEO_CYCLES ../editions.c ../ura.c ../mini.c ../v7/bridge.c @zipSources ../3ds/rom_import.c @shared @more -DV1_TS_EXACT -DV1_REGB -DV1_BZ_HW -DV1_K1_PULL -I"$b" -O3 -I"G:\Codex\Cache\PocketV3\mbedtls-3.6.8\include" -I"$PSScriptRoot\.." '-DMBEDTLS_USER_CONFIG_FILE="tls_config.h"' "$PSScriptRoot\..\cJSON.c" -DGEKKO -mrvl "-mcpu=750" -meabi -mhard-float -DV3_IRQ_CLD -ffunction-sections -fdata-sections "-Wl,--gc-sections" -I"$dk\libogc\include" main.c ..\v3cpu.c t18\t18cpu.c t18\t18soc.c -L"$dk\libogc\lib\wii" "$b\tls\libutc.a" -lasnd -lwiikeyboard -lfat -lwiiuse -lbte -logc -lm -o "$b\PocketTama.elf"
if($LASTEXITCODE){throw 'PowerPC compile'}
elf2dol "$b\PocketTama.elf" "$dir\boot.dol"
if($LASTEXITCODE){throw 'Wii DOL'}
Copy-Item "$PSScriptRoot\..\console-models.csv" "$dir/models.csv" -Force
Copy-Item "$PSScriptRoot\icon.png","$PSScriptRoot\meta.xml" -Destination $dir -Force



