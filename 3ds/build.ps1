$ErrorActionPreference="Stop"
$p=Split-Path $PSScriptRoot
$b="G:\Codex\Builds\TamaDesk-and-Friends\Release140\3ds"
$env:TEMP=$env:TMP="G:\Codex\Temp\TamaDesk-and-Friends"
$dk="C:\devkitPro"
$env:Path="$dk\devkitARM\bin;$dk\tools\bin;$env:Path"
New-Item -ItemType Directory -Force "$b\romfs"|Out-Null
Set-Location $b
Copy-Item "$p/console-models.csv" "$b/romfs/models.csv" -Force
if(!(Test-Path romfs\38.bin)){
$pics=1..32|ForEach-Object {"/resource:$p\photos\$_.img,Photo$_"}
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /platform:x64 "/resource:$p\mobile\res\raw\typingdots.wav,typingdots.wav" "/resource:$p\mobile\res\raw\received.wav,received.wav" /main:Export3DS /out:Pack.exe /win32icon:"$p\app.ico" "$p\Pocket.cs" "$p\Skin.cs" "$p\TamaMenu.cs" "$p\Link.cs" "$p\Buzzer.cs" "$PSScriptRoot\Pack.cs" /r:"$env:windir\Microsoft.NET\Framework64\v4.0.30319\Microsoft.VisualBasic.dll" "/resource:$p\Shells1.png,Shells1.png" "/resource:$p\Shells2.png,Shells2.png" @pics /r:System.Net.Http.dll /r:System.Security.dll /r:System.Web.Extensions.dll "$p\Friends.cs" "$p\Handoff.cs" "$p\PiSync.cs" "$p\PetWire.cs"
if($LASTEXITCODE){throw "assets"}
.\Pack.exe
if($LASTEXITCODE){throw "visuals"}
}
& "$PSScriptRoot\bezel.ps1" $b
python "$PSScriptRoot\shells.py"
if($LASTEXITCODE){throw "shells"}
python "$PSScriptRoot\picker.py"
if($LASTEXITCODE){throw "picker"}
smdhtool --create "TamaDS" "TamaDS" "TamaDS" "$PSScriptRoot\icon.png" PocketV3.smdh
if($LASTEXITCODE){throw "smdh"}
$extra=@('s1port.c','p1port.c','s1\cpu.c','s1\device.c','s1\mem.c','s1\lcd.c','s1\disasm.c','s1\periph.c','s1\pn512.c','s1\nfcpeer.c','s1\link.c','s1\state.c','..\classic\cpu.c','..\classic\tamalib.c','..\classic\hw.c','..\classic\bridge.c') | ForEach-Object {Join-Path $PSScriptRoot $_}
$more=@("extended/machine.c","extended/extra.c","extended/pix/pix_audio.c","extended/pix/pix_cpu.c","extended/pix/pix_hw.c","extended/pix/pix_ppu.c","extended/pix/pix_state.c","extended/pix/pix_machine.c","extended/pix/pix_pchost.c") | ForEach-Object {Join-Path $PSScriptRoot ("../"+$_)}
arm-none-eabi-gcc -DT7_FASTRUN -DT7_VIDEO_CYCLES "$p/editions.c" "$p/ura.c" "$p/mini.c" "$p/v7/bridge.c" -O3 -I"G:\Codex\Cache\PocketV3\mbedtls-3.6.8\include" -I"$PSScriptRoot\.." '-DMBEDTLS_USER_CONFIG_FILE="tls_config.h"' "$PSScriptRoot\..\cJSON.c" -DV1_TS_EXACT -DV1_REGB -DV1_BZ_HW -DV1_K1_PULL @extra @more -Wall -mword-relocations -ffunction-sections -fdata-sections "-march=armv6k" "-mtune=mpcore" "-mfloat-abi=hard" "-mtp=soft" -D__3DS__ -I"$dk\libctru\include" -I"$dk\portlibs\3ds\include" "-specs=3dsx.specs" "$PSScriptRoot\main.c" "$PSScriptRoot\rom_import.c" "$PSScriptRoot\colorport.c" "$p\wii\t18\t18cpu.c" "$p\wii\t18\t18soc.c" -L"$dk\libctru\lib" -L"$dk\portlibs\3ds\lib" "$b\tls\libfriends.a"  -lminizip -lz -lctru -lm -o PocketV3.elf
if($LASTEXITCODE){throw "compile"}
3dsxtool PocketV3.elf PocketV3.3dsx "--smdh=PocketV3.smdh" "--romfs=romfs"
if($LASTEXITCODE){throw "3dsx"}







